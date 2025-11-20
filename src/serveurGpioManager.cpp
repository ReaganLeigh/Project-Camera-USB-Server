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

GpioManager::GpioManager()
    : _boutonEnfonce{false}, _threadActif{false}, _gpioDisponible{false},
      _processusEnfantPid{0} {}

GpioManager::~GpioManager() { ArreterSurveillance(); }

void GpioManager::DemarrerSurveillance(ImageManager &imageManager,
                                       cv::Mat &derniereImage,
                                       std::mutex &imageMutex) {
  if (_threadActif) {
    return;
  }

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

void GpioManager::DefinirProcessusEnfant(pid_t pid) {
  std::lock_guard<std::mutex> lock(_enfantMutex);
  _processusEnfantPid = pid;
  std::cout << "Processus enfant enregistré: PID = " << pid << std::endl;
}

bool GpioManager::ProcessusEnfantActif() const {
  std::lock_guard<std::mutex> lock(_enfantMutex);
  return (_processusEnfantPid > 0);
}

void GpioManager::EffacerProcessusEnfant() {
  std::lock_guard<std::mutex> lock(_enfantMutex);
  std::cout << "Processus enfant terminé: PID = " << _processusEnfantPid
            << std::endl;
  _processusEnfantPid = 0;
}