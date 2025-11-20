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
    return true;
  }
  return valeurOpt.value() <= LIGHT_THRESHOLD;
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
