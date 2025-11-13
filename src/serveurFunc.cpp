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

NetworkManager::NetworkManager() : _serverFd{-1}, _clientSocket{-1} {}

NetworkManager::~NetworkManager() {
  FermerClient();
  if (_serverFd != -1) {
    close(_serverFd);
  }
}

bool NetworkManager::InitialiserServeur() {
  _serverFd = CreerSocket();
  if (_serverFd == -1) {
    return false;
  }

  if (!ConfigurerSocketReuseAddr(_serverFd)) {
    close(_serverFd);
    _serverFd = -1;
    return false;
  }

  if (!BinderSocket(_serverFd)) {
    close(_serverFd);
    _serverFd = -1;
    return false;
  }

  if (!EcouterConnexions(_serverFd)) {
    close(_serverFd);
    _serverFd = -1;
    return false;
  }

  return true;
}

bool NetworkManager::AccepterClient() {
  _clientSocket = accept(_serverFd, nullptr, nullptr);
  if (_clientSocket < 0) {
    std::cerr << "Échec d'acceptation du client" << std::endl;
    return false;
  }
  std::cout << "Client connecté" << std::endl;
  return true;
}

bool NetworkManager::EnvoyerCaractere(char caractere) const {
  return send(_clientSocket, &caractere, 1, 0) == 1;
}

std::optional<char> NetworkManager::RecevoirCaractere() const {
  char buffer[BUFFER_SIZE] = {0};
  const int bytesReceived = recv(_clientSocket, buffer, 1, 0);
  if (bytesReceived > 0) {
    return buffer[0];
  }
  return std::nullopt;
}

bool NetworkManager::EnvoyerEntier(int valeur) const {
  return send(_clientSocket, &valeur, sizeof(valeur), 0) == sizeof(valeur);
}

bool NetworkManager::RecevoirEntier(int &valeur) const {
  return recv(_clientSocket, &valeur, sizeof(valeur), MSG_WAITALL) ==
         sizeof(valeur);
}

bool NetworkManager::EnvoyerImage(const cv::Mat &image) const {
  if (!EnvoyerMetadonnees(image)) {
    std::cerr << "Échec d'envoi des métadonnées de l'image" << std::endl;
    return false;
  }

  if (!EnvoyerDonneesImage(image)) {
    std::cerr << "Échec d'envoi des données de l'image" << std::endl;
    return false;
  }

  return true;
}

void NetworkManager::FermerClient() {
  if (_clientSocket != -1) {
    close(_clientSocket);
    _clientSocket = -1;
  }
}

std::optional<MessageClient> NetworkManager::EcouterLeClient() const {
  auto caractereOpt = RecevoirCaractere();
  if (!caractereOpt.has_value()) {
    return std::nullopt;
  }
  return MessageClient::Interpreter(caractereOpt.value());
}

bool NetworkManager::ConfirmerReception() const {
  return EnvoyerCaractere('o');
}

bool NetworkManager::SignalerBoutonPresse() const {
  return EnvoyerCaractere('b');
}

bool NetworkManager::SignalerLumiereInsuffisante() const {
  return EnvoyerCaractere('d');
}

bool NetworkManager::SignalerProblemeEquipement() const {
  return EnvoyerCaractere('p');
}

int NetworkManager::CreerSocket() const {
  const int serverFd = socket(AF_INET, SOCK_STREAM, 0);
  if (serverFd == -1) {
    std::cerr << " Échec de création du socket" << std::endl;
  }
  return serverFd;
}

bool NetworkManager::ConfigurerSocketReuseAddr(int serverFd) const {
  int opt{1};

  if (setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
    std::cerr << "Échec de configuration SO_REUSEADDR" << std::endl;
    perror("setsockopt SO_REUSEADDR");
    return false;
  }

  return true;
}

bool NetworkManager::BinderSocket(int serverFd) const {
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = INADDR_ANY;
  address.sin_port = htons(SERVER_PORT);

  if (bind(serverFd, (sockaddr *)&address, sizeof(address)) < 0) {
    std::cerr << "Échec du bind sur le port " << SERVER_PORT << std::endl;
    return false;
  }
  return true;
}

bool NetworkManager::EcouterConnexions(int serverFd) const {
  if (listen(serverFd, BACKLOG) < 0) {
    std::cerr << "Échec de mise en écoute du socket" << std::endl;
    return false;
  }
  std::cout << "Serveur en écoute sur le port " << SERVER_PORT << std::endl;
  return true;
}

bool NetworkManager::EnvoyerMetadonnees(const cv::Mat &image) const {
  if (!EnvoyerEntier(image.rows))
    return false;
  if (!EnvoyerEntier(image.cols))
    return false;
  if (!EnvoyerEntier(image.type()))
    return false;

  const int imageSize = static_cast<int>(image.total() * image.elemSize());
  return EnvoyerEntier(imageSize);
}

bool NetworkManager::EnvoyerDonneesImage(const cv::Mat &image) const {
  const int imageSize = static_cast<int>(image.total() * image.elemSize());
  const char *imageData = reinterpret_cast<const char *>(image.data);
  int bytesSent{0};

  while (bytesSent < imageSize) {
    const int result =
        send(_clientSocket, imageData + bytesSent, imageSize - bytesSent, 0);
    if (result <= 0)
      return false;
    bytesSent += result;
  }
  return true;
}

CameraManager::CameraManager() {}
CameraManager::~CameraManager() { _camera.release(); }
bool CameraManager::Initialiser() {
  _camera.open(CAMERA_ID);
  if (!_camera.isOpened()) {
    std::cerr << "Impossible d'ouvrir la caméra" << std::endl;
    return false;
  }
  std::cout << "Caméra ouverte avec succès" << std::endl;

  ConfigurerResolution(IMAGE_WIDTH_DEFAULT, IMAGE_HEIGHT_DEFAULT);
  return true;
}

void CameraManager::ConfigurerResolution(int width, int height) {
  _camera.set(cv::CAP_PROP_FRAME_WIDTH, width);
  _camera.set(cv::CAP_PROP_FRAME_HEIGHT, height);
  std::cout << "Résolution configurée: " << width << "x" << height << std::endl;
}

bool CameraManager::CapturerImage(cv::Mat &frame) {
  _camera >> frame;
  if (frame.empty()) {
    std::cerr << "Échec de capture d'image" << std::endl;
    return false;
  }
  return true;
}

std::optional<cv::Mat> CameraManager::PrendrePhoto() {
  cv::Mat photo;
  if (CapturerImage(photo)) {
    return photo;
  }
  return std::nullopt;
}

ImageManager::ImageManager() : _compteurImages{0} {}

bool ImageManager::CreerRepertoire() const {
  if (mkdir(IMAGE_DIRECTORY, 0755) == 0) {
    std::cout << "Répertoire 'images' créé" << std::endl;
    return true;
  } else if (errno == EEXIST) {
    std::cout << "Répertoire 'images' existe déjà" << std::endl;
    return true;
  } else {
    std::cerr << "Échec de création du répertoire 'images'" << std::endl;
    return false;
  }
}

bool ImageManager::ViderRepertoire() const {
  try {
    int count{0};
    for (const auto &entry :
         std::filesystem::directory_iterator(IMAGE_DIRECTORY)) {
      std::filesystem::remove(entry.path());
      count++;
    }
    if (count > 0) {
      std::cout << "Répertoire 'images' vidé (" << count
                << " fichiers supprimés)" << std::endl;
    }
    return true;
  } catch (const std::exception &e) {
    std::cerr << "Échec de vidage du répertoire: " << e.what() << std::endl;
    return false;
  }
}

void ImageManager::SauvegarderImage(const cv::Mat &image) {
  if (image.empty()) {
    std::cerr << "Impossible de sauvegarder une image vide" << std::endl;
    return;
  }

  std::string filename = std::string(IMAGE_DIRECTORY) + "/image-" +
                         std::to_string(_compteurImages) + ".png";
  if (cv::imwrite(filename, image)) {
    std::cout << "Image sauvegardée: " << filename << std::endl;
    _compteurImages++;
  } else {
    std::cerr << "Échec de sauvegarde de l'image: " << filename << std::endl;
  }
}

void ImageManager::ReinitialiserCompteur() { _compteurImages = 0; }

void ImageManager::RecommencerAZero() {
  ViderRepertoire();
  ReinitialiserCompteur();
}

GpioManager::GpioManager()
    : _boutonEnfonce{false}, _threadActif{false}, _gpioDisponible{false} {}

GpioManager::~GpioManager() { ArreterSurveillance(); }

void GpioManager::DemarrerSurveillance(ImageManager &imageManager,
                                       cv::Mat &derniereImage,
                                       std::mutex &imageMutex) {
  _threadActif = true;
  _threadBouton = std::thread(&GpioManager::ThreadSurveillance, this,
                              std::ref(imageManager), std::ref(derniereImage),
                              std::ref(imageMutex));
}

void GpioManager::ArreterSurveillance() {
  _threadActif = false;
  if (_threadBouton.joinable()) {
    _threadBouton.join();
  }
}

bool GpioManager::BoutonPresse() {
  std::lock_guard<std::mutex> lock(_boutonMutex);

  if (_boutonEnfonce) {
    _boutonEnfonce = false;
    return true;
  }
  return false;
}

bool GpioManager::QuelquunAPresse() { return BoutonPresse(); }
bool GpioManager::EstDisponible() const { return _gpioDisponible; }
void GpioManager::ThreadSurveillance(ImageManager &imageManager,
                                     cv::Mat &derniereImage,
                                     std::mutex &imageMutex) {
  gpiod_chip *chip = gpiod_chip_open_by_name(GPIO_CHIP);
  if (!chip) {
    std::cerr << "Erreur GPIO: Impossible d'ouvrir le chip " << GPIO_CHIP
              << std::endl;
    return;
  }

  gpiod_line *line = gpiod_chip_get_line(chip, BUTTON_LINE);
  if (!line) {
    std::cerr << "Erreur GPIO: Impossible d'obtenir la ligne " << BUTTON_LINE
              << std::endl;
    gpiod_chip_close(chip);
    return;
  }

  if (gpiod_line_request_input(line, "bouton-poussoir") < 0) {
    std::cerr << "Erreur GPIO: Impossible de configurer la ligne "
              << BUTTON_LINE << " en entrée" << std::endl;
    gpiod_chip_close(chip);
    return;
  }

  _gpioDisponible = true;
  std::cout << "Surveillance du bouton-poussoir démarrée (ligne " << BUTTON_LINE
            << ")" << std::endl;

  int dernierEtat = gpiod_line_get_value(line);
  const auto tempsDebounce = std::chrono::milliseconds(15);
  auto dernierChangement = std::chrono::steady_clock::now();

  while (_threadActif) {
    const int etatActuel = gpiod_line_get_value(line);
    const auto maintenant = std::chrono::steady_clock::now();

    if (etatActuel != dernierEtat) {
      if (maintenant - dernierChangement > tempsDebounce) {
        if (etatActuel == 1) {
          std::lock_guard<std::mutex> lock(_boutonMutex);
          _boutonEnfonce = true;
          std::cout << "Bouton pressé détecté" << std::endl;

          {
            std::lock_guard<std::mutex> imgLock(imageMutex);
            if (!derniereImage.empty()) {
              imageManager.SauvegarderImage(derniereImage);
            } else {
              std::cerr << "Aucune image disponible pour la sauvegarde"
                        << std::endl;
            }
          }
        }
        dernierEtat = etatActuel;
        dernierChangement = maintenant;
      }
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }

  gpiod_line_release(line);
  gpiod_chip_close(chip);
  std::cout << "Surveillance du bouton-poussoir arrêtée" << std::endl;
}

// Fibonacci sequence for delays
const int PhotoresistorManager::_fibonacci[FIBONACCI_MAX_ITERATIONS] = {
    1, 1, 2, 3, 5, 8, 13, 21, 34};

PhotoresistorManager::PhotoresistorManager() : _iterationActuelle{0} {}

std::optional<int> PhotoresistorManager::LireValeur() const {
  std::ifstream file(PHOTORESISTOR_PATH);
  if (!file.is_open()) {
    std::cerr << "Erreur: Impossible d'ouvrir " << PHOTORESISTOR_PATH
              << std::endl;
    return std::nullopt;
  }

  int valeur{0};
  file >> valeur;
  file.close();

  return valeur;
}

bool PhotoresistorManager::LumiereEstSuffisante() const {
  auto valeurOpt = LireValeur();
  if (!valeurOpt.has_value()) {
    return true; // En cas d'erreur, on assume que la lumière est OK
  }
  return valeurOpt.value() >= LIGHT_THRESHOLD;
}

int PhotoresistorManager::ObtenirDelaiActuel() const {
  if (_iterationActuelle >= FIBONACCI_MAX_ITERATIONS) {
    return _fibonacci[FIBONACCI_MAX_ITERATIONS - 1];
  }
  return _fibonacci[_iterationActuelle];
}

void PhotoresistorManager::IterationSuivante() {
  if (_iterationActuelle < FIBONACCI_MAX_ITERATIONS) {
    _iterationActuelle++;
  }
}

void PhotoresistorManager::ReinitialiserIterations() { _iterationActuelle = 0; }

bool PhotoresistorManager::MaxIterationsAtteint() const {
  return _iterationActuelle >= FIBONACCI_MAX_ITERATIONS;
}

ProtocolHandler::ProtocolHandler(NetworkManager &network, CameraManager &camera,
                                 ImageManager &imageManager, GpioManager &gpio,
                                 PhotoresistorManager &photoresistor)
    : _network{network}, _camera{camera}, _imageManager{imageManager},
      _gpio{gpio}, _photoresistor{photoresistor} {}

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
  // Vérifier la lumière avant de capturer l'image
  if (!VerifierLumiere()) {
    return false; // Arrêt d'urgence
  }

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
  std::cout << "Arrêt demandé par le client" << std::endl;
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

  if (_gpio.QuelquunAPresse()) {
    if (!_network.SignalerBoutonPresse()) {
      std::cerr << "Échec d'envoi de l'état du bouton" << std::endl;
      return false;
    }
    std::cout << "Pression du bouton signalée au client" << std::endl;
    return true;
  }

  return _network.ConfirmerReception();
}

bool ProtocolHandler::VerifierLumiere() {
  if (!_photoresistor.LumiereEstSuffisante()) {
    // Première détection de lumière insuffisante
    if (!_network.SignalerLumiereInsuffisante()) {
      std::cerr << "Échec d'envoi du signal de lumière insuffisante"
                << std::endl;
      return false;
    }

    _photoresistor.ReinitialiserIterations();

    // Boucle de Fibonacci
    while (!_photoresistor.LumiereEstSuffisante()) {
      int delai = _photoresistor.ObtenirDelaiActuel();
      std::cout << "Lumière insuffisante : délai " << delai << " s"
                << std::endl;

      std::this_thread::sleep_for(std::chrono::seconds(delai));

      if (_photoresistor.LumiereEstSuffisante()) {
        std::cout << "Lumière rétablie" << std::endl;
        _photoresistor.ReinitialiserIterations();
        return true;
      }

      _photoresistor.IterationSuivante();

      if (_photoresistor.MaxIterationsAtteint()) {
        std::cout << "Mise à l'arrêt d'urgence" << std::endl;
        _network.SignalerProblemeEquipement();
        return false;
      }

      // Envoyer 'd' à nouveau pour le prochain cycle
      if (!_network.SignalerLumiereInsuffisante()) {
        std::cerr << "Échec d'envoi du signal de lumière insuffisante"
                  << std::endl;
        return false;
      }
    }
  }
  return true;
}

bool ProtocolHandler::TraiterContinue(cv::Mat &derniereImage,
                                      std::mutex &imageMutex) {
  return EnvoyerUneImage(derniereImage, imageMutex);
}

bool ProtocolHandler::TraiterKill() { return PreparerArret(); }
bool ProtocolHandler::TraiterResolution() { return ChangerLaResolution(); }
bool ProtocolHandler::TraiterBouton() { return RenseignerSurBouton(); }