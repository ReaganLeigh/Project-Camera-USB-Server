#include "serveur.h"
#include <iostream>
#include <thread>

int main() {
  ImageManager imageManager{};
  if (!imageManager.CreerRepertoire()) {
    std::cerr << "Erreur fatale: Impossible de créer le répertoire images"
              << std::endl;
    return 1;
  }
  imageManager.ViderRepertoire();

  NetworkManager networkManager{};
  if (!networkManager.InitialiserServeur()) {
    std::cerr << "Erreur fatale: Impossible d'initialiser le serveur"
              << std::endl;
    return 1;
  }

  if (!networkManager.AccepterClient()) {
    std::cerr << "Erreur fatale: Impossible d'accepter la connexion client"
              << std::endl;
    return 1;
  }

  CameraManager cameraManager{};
  if (!cameraManager.Initialiser()) {
    std::cerr << "Erreur fatale: Impossible d'ouvrir la caméra" << std::endl;
    return 1;
  }

  GpioManager gpioManager{};
  cv::Mat derniereImage{};
  std::mutex imageMutex{};
  gpioManager.DemarrerSurveillance(imageManager, derniereImage, imageMutex);
  std::this_thread::sleep_for(std::chrono::milliseconds(100));

  ProtocolHandler protocolHandler{networkManager, cameraManager, imageManager,
                                  gpioManager};

  bool leServeurTourne{true};
  while (leServeurTourne) {
    auto messageOpt = networkManager.EcouterLeClient();

    if (!messageOpt.has_value()) {
      std::cout << "Client déconnecté" << std::endl;
      break;
    }

    leServeurTourne = protocolHandler.RepondreAuMessage(
        messageOpt.value(), derniereImage, imageMutex);
  }

  std::cout << "Arrêt du serveur..." << std::endl;
  gpioManager.ArreterSurveillance();
  std::cout << "Serveur arrêté proprement" << std::endl;
  return 0;
}