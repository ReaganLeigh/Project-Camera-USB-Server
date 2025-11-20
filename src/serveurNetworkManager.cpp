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