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

BuzzerManager::BuzzerManager() : _initialise{false}, _exporte{false} {}

BuzzerManager::~BuzzerManager() {
  if (_initialise) {
    Desactiver();
  }
}

bool BuzzerManager::Initialiser() {
  std::ofstream exportFile(std::string(PWM_CHIP_PATH) + "/export");
  if (!exportFile.is_open()) {
    std::cerr << "Impossible d'ouvrir " << PWM_CHIP_PATH << "/export"
              << std::endl;
    return false;
  }

  exportFile << PWM_CHANNEL;
  exportFile.close();
  _exporte = true;

  std::this_thread::sleep_for(std::chrono::milliseconds(100));

  std::cout << "Buzzer: PWM canal " << PWM_CHANNEL << " exporté" << std::endl;

  _initialise = true;
  return true;
}

bool BuzzerManager::Activer() {
  std::string pwmPath =
      std::string(PWM_CHIP_PATH) + "/pwm" + std::to_string(PWM_CHANNEL);

  std::ofstream enableFile(pwmPath + "/enable");
  if (!enableFile.is_open()) {
    std::cerr << "Impossible d'activer le PWM" << std::endl;
    return false;
  }

  enableFile << "1";
  enableFile.close();

  return true;
}

void BuzzerManager::Desactiver() {
  std::string pwmPath =
      std::string(PWM_CHIP_PATH) + "/pwm" + std::to_string(PWM_CHANNEL);

  std::ofstream enableFile(pwmPath + "/enable");
  if (enableFile.is_open()) {
    enableFile << "0";
    enableFile.close();
  }

  if (_exporte) {
    std::ofstream unexportFile(std::string(PWM_CHIP_PATH) + "/unexport");
    if (unexportFile.is_open()) {
      unexportFile << PWM_CHANNEL;
      unexportFile.close();
    }
  }

  std::cout << "PWM désactivé" << std::endl;
}

bool BuzzerManager::Configurer(int frequence, int dutyCycle) {
  std::string pwmPath =
      std::string(PWM_CHIP_PATH) + "/pwm" + std::to_string(PWM_CHANNEL);
  long periodNs = 1000000000L / frequence;
  long dutyNs = (periodNs * dutyCycle) / 100;

  std::ofstream periodFile(pwmPath + "/period");
  if (!periodFile.is_open()) {
    std::cerr << "Impossible de configurer la période" << std::endl;
    return false;
  }
  periodFile << periodNs;
  periodFile.close();

  std::ofstream dutyFile(pwmPath + "/duty_cycle");
  if (!dutyFile.is_open()) {
    std::cerr << "Impossible de configurer le duty cycle" << std::endl;
    return false;
  }
  dutyFile << dutyNs;
  dutyFile.close();

  return true;
}

void BuzzerManager::JouerSon(int dureeMs) {
  if (!Configurer(BUZZER_FREQUENCY, 50)) {
    std::cerr << "Échec de configuration" << std::endl;
    return;
  }

  if (!Activer()) {
    std::cerr << "Échec d'activation" << std::endl;
    return;
  }

  std::this_thread::sleep_for(std::chrono::milliseconds(dureeMs));

  std::string pwmPath =
      std::string(PWM_CHIP_PATH) + "/pwm" + std::to_string(PWM_CHANNEL);
  std::ofstream enableFile(pwmPath + "/enable");
  if (enableFile.is_open()) {
    enableFile << "0";
    enableFile.close();
  }
}

void BuzzerManager::JouerSequenceValidation() {
  std::cout << "Séquence de validation (3 notes)" << std::endl;

  for (int i = 0; i < 3; i++) {
    JouerSon(500);

    if (i < 2) {
      std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
  }

  std::cout << "Séquence de validation terminée" << std::endl;
}

void BuzzerManager::JouerSequenceBlocage() {
  std::cout << "Séquence de blocage (1 note longue)" << std::endl;
  JouerSon(3000);
  std::cout << "Séquence de blocage terminée" << std::endl;
}