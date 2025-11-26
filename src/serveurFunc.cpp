#include "serveur.h"
#include <arpa/inet.h>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <gpiod.h>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>

ProtocolHandler::ProtocolHandler(NetworkManager &network, CameraManager &camera,
                                 ImageManager &imageManager, GpioManager &gpio,
                                 PhotoresistorManager &photoresistor)
    : _network{network}, _camera{camera}, _imageManager{imageManager},
      _gpio{gpio}, _photoresistor{photoresistor}, _cyclesRestants{0} {}

bool ProtocolHandler::RepondreAuMessage(const MessageClient &message,
                                        cv::Mat &derniereImage,
                                        std::mutex &imageMutex) {
  switch (message.intention) {
  case IntentionClient::VeutUneImage:
    return EnvoyerUneImage(derniereImage, imageMutex);
  case IntentionClient::VeutArreter:
    return PreparerArret();
  case IntentionClient::VeutChangerResolution:
    return ChangerLaResolution();
  case IntentionClient::DefinitResolution:
    return DefinirResolution();
  case IntentionClient::DemandeEtatBouton:
    return RenseignerSurBouton();
  case IntentionClient::Inconnue:
    std::cerr << "Commande inconnue reçue: " << message.caractere << std::endl;
    return true;
  }
  return true;
}

bool ProtocolHandler::EnvoyerUneImage(cv::Mat &derniereImage,
                                      std::mutex &imageMutex) {

  if (_cyclesRestants > 0) {
    _cyclesRestants--;

    if (_cyclesRestants == 0 && _photoresistor.MaxIterationsAtteint()) {
      std::cout << "Mise à l'arrêt d'urgence" << std::endl;
      _network.SignalerProblemeEquipement();
      std::cout << "Fin urgence" << std::endl;
      _photoresistor.ReinitialiserIterations();
      return false;
    }

    if (!_network.SignalerLumiereInsuffisante()) {
      std::cerr << "Échec d'envoi du signal de lumière insuffisante"
                << std::endl;
      return false;
    }
    return true;
  }

  if (!_photoresistor.LumiereEstSuffisante()) {

    int delai = _photoresistor.ObtenirDelaiActuel();
    std::cout << "Lumiere insuffisante : delai " << delai << " s" << std::endl;
    _cyclesRestants = delai * 33;

    _photoresistor.IterationSuivante();

    if (!_network.SignalerLumiereInsuffisante()) {
      std::cerr << "Échec d'envoi du signal de lumière insuffisante"
                << std::endl;
      return false;
    }
    return true;
  }

  _photoresistor.ReinitialiserIterations();
  _cyclesRestants = 0;

  auto photoOpt = _camera.PrendrePhoto();
  if (!photoOpt.has_value()) {
    std::cerr << "Échec de capture d'image" << std::endl;
    return false;
  }

  cv::Mat photo = photoOpt.value();

  {
    std::lock_guard<std::mutex> lock(imageMutex);
    derniereImage = photo.clone();
  }

  if (!_network.ConfirmerReception()) {
    std::cerr << "Échec d'envoi du caractère 'o'" << std::endl;
    return false;
  }

  return _network.EnvoyerImage(photo);
}

bool ProtocolHandler::PreparerArret() {
  if (!_photoresistor.LumiereEstSuffisante()) {
    std::cout << "Arrêt refusé : lumière insuffisante" << std::endl;
    return _network.SignalerLumiereInsuffisante();
  }

  _network.EnvoyerCaractere('k');
  std::cout << "Arrêt demandé" << std::endl;
  return false;
}

bool ProtocolHandler::ChangerLaResolution() {
  if (!_photoresistor.LumiereEstSuffisante()) {
    std::cout << "Changement de résolution refusé : lumière insuffisante"
              << std::endl;
    return _network.SignalerLumiereInsuffisante();
  }

  std::cout << "Changement de résolution autorisé" << std::endl;
  return _network.ConfirmerReception();
}

bool ProtocolHandler::DefinirResolution() {
  int width{0};
  int height{0};

  if (!_network.RecevoirEntier(width) || !_network.RecevoirEntier(height)) {
    std::cerr << "Échec de réception des dimensions" << std::endl;
    return false;
  }

  std::cout << "Changement de résolution demandé: " << width << "x" << height
            << std::endl;
  _camera.ConfigurerResolution(width, height);
  return _network.ConfirmerReception();
}

bool ProtocolHandler::RenseignerSurBouton() {
  if (!_gpio.EstDisponible()) {
    return _network.ConfirmerReception();
  }

  if (_gpio.ProcessusEnfantActif()) {
    std::cout << "Processus enfant actif - bouton ignoré" << std::endl;
    return _network.ConfirmerReception();
  }

  if (_gpio.QuelquunAPresse()) {
    std::cout << "Bouton relâché" << std::endl;

    if (!_network.SignalerBoutonPresse()) {
      std::cerr << "Échec d'envoi de l'état du bouton" << std::endl;
      return false;
    }
    std::cout << "Pression du bouton signalée au client" << std::endl;

    auto photoOpt = _camera.PrendrePhoto();
    if (!photoOpt.has_value()) {
      std::cerr << "Échec de capture d'image pour QR" << std::endl;
      return false;
    }

    if (!_network.ConfirmerReception()) {
      std::cerr << "Échec d'envoi 'o'" << std::endl;
      return false;
    }

    if (!_network.EnvoyerImage(photoOpt.value())) {
      std::cerr << "Échec d'envoi de l'image pour QR" << std::endl;
      return false;
    }

    std::cout << "Image envoyée au client pour analyse QR" << std::endl;

    pid_t pid = fork();

    if (pid < 0) {
      std::cerr << "Erreur lors du fork()" << std::endl;
      return false;
    }

    if (pid == 0) {
      exit(ProcessusEnfantAuthentification());
    }
    _gpio.DefinirProcessusEnfant(pid);
    std::cout << "Processus enfant créé (PID=" << pid
              << ") pour authentification" << std::endl;

    return true;
  }

  return _network.ConfirmerReception();
}

bool ProtocolHandler::TraiterContinue(cv::Mat &derniereImage,
                                      std::mutex &imageMutex) {
  return EnvoyerUneImage(derniereImage, imageMutex);
}

bool ProtocolHandler::TraiterKill() { return PreparerArret(); }
bool ProtocolHandler::TraiterResolution() { return ChangerLaResolution(); }
bool ProtocolHandler::TraiterBouton() { return RenseignerSurBouton(); }

int ProtocolHandler::ProcessusEnfantAuthentification() {
  std::cout << "Démarrage processus authentification" << std::endl;
  int authServerFd = socket(AF_INET, SOCK_STREAM, 0);
  if (authServerFd == -1) {
    std::cerr << "Échec création socket" << std::endl;
    return 1;
  }

  int opt = 1;
  if (setsockopt(authServerFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) <
      0) {
    std::cerr << "Échec setsockopt" << std::endl;
    close(authServerFd);
    return 1;
  }

  sockaddr_in authAddr{};
  authAddr.sin_family = AF_INET;
  authAddr.sin_addr.s_addr = INADDR_ANY;
  authAddr.sin_port = htons(AUTH_PORT);

  if (bind(authServerFd, (sockaddr *)&authAddr, sizeof(authAddr)) < 0) {
    std::cerr << "Échec bind sur port " << AUTH_PORT << std::endl;
    perror("bind");
    close(authServerFd);
    return 1;
  }

  std::cout << "Socket bind sur port " << AUTH_PORT << std::endl;

  if (listen(authServerFd, 1) < 0) {
    std::cerr << "Échec listen" << std::endl;
    close(authServerFd);
    return 1;
  }

  std::cout << "En attente de connexion sur port " << AUTH_PORT << "..."
            << std::endl;

  int authClientFd = accept(authServerFd, nullptr, nullptr);
  if (authClientFd < 0) {
    std::cerr << "Échec accept" << std::endl;
    close(authServerFd);
    return 1;
  }

  std::cout << "Client enfant connecté!" << std::endl;

  char resultat = '\0'; // Initialize to null
  int bytesReceived = recv(authClientFd, &resultat, 1, 0);

  std::cout << "DEBUGGING SERVEUR" << std::endl;
  std::cout << "Bytes reçus: " << bytesReceived << std::endl;
  std::cout << "Caractère reçu (char): '" << resultat << "'" << std::endl;
  std::cout << "Caractère reçu (int): " << static_cast<int>(resultat)
            << std::endl;

  close(authClientFd);
  close(authServerFd);

  if (bytesReceived != 1) {
    std::cerr << "Échec réception résultat" << std::endl;
    return 1;
  }

  std::cout << "Résultat reçu = '" << resultat << "'" << std::endl;

  BuzzerManager buzzer;
  if (!buzzer.Initialiser()) {
    std::cerr << "Impossible d'initialiser le buzzer" << std::endl;
    return 1;
  }
  std::cout << "Valeur du résultat: '" << resultat << "'" << std::endl;

  switch (resultat) {
  case 'v':
    std::cout << ">>> CASE 'v' - VALIDATION <<<" << std::endl;
    std::cout << "Authentification VALIDE - 3 bips courts" << std::endl;
    buzzer.JouerSequenceValidation();
    break;

  case 'b':
    std::cout << ">>> CASE 'b' - BLOCAGE <<<" << std::endl;
    std::cout << "Authentification INVALIDE - 1 bip long" << std::endl;
    buzzer.JouerSequenceBlocage();
    break;

  case 'n':
    std::cout << ">>> CASE 'n' - NO QR <<<" << std::endl;
    std::cout << "Aucun code QR détecté - pas de son" << std::endl;
    break;

  default:
    std::cerr << ">>> CASE DEFAULT - ERREUR <<<" << std::endl;
    std::cerr << "Résultat inconnu: '" << resultat << "'" << std::endl;
    return 1;
  }

  std::cout << "Processus terminé " << std::endl;
  return 0;
}