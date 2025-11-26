#include "serveur.h"
#include <iostream>
#include <sys/wait.h>
#include <thread>

int main() {
  ImageManager imageManager{};
  if (!imageManager.CreerRepertoire()) {
    return 1;
  }
  imageManager.ViderRepertoire();

  NetworkManager networkManager{};
  if (!networkManager.InitialiserServeur()) {
    return 1;
  }

  if (!networkManager.AccepterClient()) {
    return 1;
  }

  CameraManager cameraManager{};
  if (!cameraManager.Initialiser()) {
    return 1;
  }

  PhotoresistorManager photoresistorManager{};

  GpioManager gpioManager{};
  cv::Mat derniereImage{};
  std::mutex imageMutex{};
  gpioManager.DemarrerSurveillance(imageManager, derniereImage, imageMutex);
  std::this_thread::sleep_for(std::chrono::milliseconds(100));

  ProtocolHandler protocolHandler{networkManager, cameraManager, imageManager,
                                  gpioManager, photoresistorManager};

  bool leServeurTourne{true};
  while (leServeurTourne) {
    int status;
    pid_t terminatedPid = waitpid(-1, &status, WNOHANG);
    if (terminatedPid > 0) {
      std::cout << "Processus enfant terminé (PID=" << terminatedPid << ")"
                << std::endl;
      gpioManager.EffacerProcessusEnfant();
    }

    auto messageOpt = networkManager.EcouterLeClient();

    if (!messageOpt.has_value()) {
      std::cout << "Client déconnecté" << std::endl;
      break;
    }

    leServeurTourne = protocolHandler.RepondreAuMessage(
        messageOpt.value(), derniereImage, imageMutex);
  }

  std::cout << "Arrêt demande." << std::endl;
  gpioManager.ArreterSurveillance();
  return 0;
}