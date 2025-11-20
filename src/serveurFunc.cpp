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
  _network.EnvoyerCaractere('k');
  std::cout << "Arrêt demandé" << std::endl;
  return false;
}

bool ProtocolHandler::ChangerLaResolution() {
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
    pid_t pid = fork();

    if (pid < 0) {
      std::cerr << "Erreur lors du fork()" << std::endl;
      return false;
    }

    if (pid == 0) {
      exit(ProcessusEnfantAuthentification());
    }

    _gpio.DefinirProcessusEnfant(pid);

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