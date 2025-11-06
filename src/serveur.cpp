#include <arpa/inet.h>
#include <chrono>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <netinet/in.h>
#include <opencv2/opencv.hpp>
#include <sys/socket.h>
#include <unistd.h>

constexpr int SERVER_PORT{4099};
constexpr int BUFFER_SIZE{2};
constexpr int BACKLOG{1};
constexpr int IMAGE_WIDTH{800};
constexpr int IMAGE_HEIGHT{600};
constexpr int CAMERA_ID{0};

int CreerSocket() {
  const int serverFd = socket(AF_INET, SOCK_STREAM, 0);
  if (serverFd == -1) {
    std::cerr << "Socket creation failed" << std::endl;
  }
  return serverFd;
}

bool ConfigurerSocketReuseAddr(int serverFd) {
  int opt{1};
  if (setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
    std::cerr << "setsockopt failed" << std::endl;
    return false;
  }
  return true;
}

bool BinderSocket(int serverFd) {
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = INADDR_ANY;
  address.sin_port = htons(SERVER_PORT);

  if (bind(serverFd, (sockaddr*)&address, sizeof(address)) < 0) {
    std::cerr << "Bind failed" << std::endl;
    return false;
  }
  return true;
}

//Fonctions qui sont utiles pour le camera
bool EcouterConnexions(int serverFd) {
  if (listen(serverFd, BACKLOG) < 0) {
    std::cerr << "Listen failed" << std::endl;
    return false;
  }
  std::cout << "Server listening on port " << SERVER_PORT << "..." << std::endl;
  return true;
}

int AccepterClient(int serverFd) {
  const int clientSocket = accept(serverFd, nullptr, nullptr);
  if (clientSocket < 0) {
    std::cerr << "Accept failed" << std::endl;
  } else {
    std::cout << "Client connected" << std::endl;
  }
  return clientSocket;
}

bool OuvrirCamera(cv::VideoCapture& camera) {
  camera.open(CAMERA_ID);
  if (!camera.isOpened()) {
    std::cerr << "Cannot open camera" << std::endl;
    return false;
  }
  std::cout << "Camera opened successfully" << std::endl;
  return true;
}

void ConfigurerResolutionCamera(cv::VideoCapture& camera) {
  camera.set(cv::CAP_PROP_FRAME_WIDTH, IMAGE_WIDTH);
  camera.set(cv::CAP_PROP_FRAME_HEIGHT, IMAGE_HEIGHT);
}

bool CapturerImage(cv::VideoCapture& camera, cv::Mat& frame) {
  camera >> frame;
  if (frame.empty()) {
    std::cerr << "Failed to capture image" << std::endl;
    return false;
  }
  return true;
}

//Fonctions de transmission de l<age
bool EnvoyerEntier(int socket, int valeur) {
  return send(socket, &valeur, sizeof(valeur), 0) == sizeof(valeur);
}

bool EnvoyerMetadonnees(int clientSocket, const cv::Mat& image) {
  if (!EnvoyerEntier(clientSocket, image.rows)) {
    return false;
  }
  if (!EnvoyerEntier(clientSocket, image.cols)) {
    return false;
  }
  if (!EnvoyerEntier(clientSocket, image.type())) {
    return false;
  }

  const int imageSize = static_cast<int>(image.total() * image.elemSize());
  if (!EnvoyerEntier(clientSocket, imageSize)) {
    return false;
  }

  return true;
}

bool EnvoyerDonneesImage(int clientSocket, const cv::Mat& image) {
  const int imageSize = static_cast<int>(image.total() * image.elemSize());
  const char* imageData = reinterpret_cast<const char*>(image.data);
  int bytesSent{0};

  while (bytesSent < imageSize) {
    const int result =
        send(clientSocket, imageData + bytesSent, imageSize - bytesSent, 0);
    if (result <= 0) {
      return false;
    }
    bytesSent += result;
  }

  return true;
}

bool EnvoyerImage(int clientSocket, const cv::Mat& image) {
  if (!EnvoyerMetadonnees(clientSocket, image)) {
    std::cerr << "Failed to send image metadata" << std::endl;
    return false;
  }

  if (!EnvoyerDonneesImage(clientSocket, image)) {
    std::cerr << "Failed to send image data" << std::endl;
    return false;
  }

  return true;
}


//FOnctions de communications entre slicent et serveur
bool EnvoyerCaractere(int socket, char caractere) {
  return send(socket, &caractere, 1, 0) == 1;
}

char RecevoirCaractere(int socket) {
  char buffer[BUFFER_SIZE] = {0};
  const int bytesReceived = recv(socket, buffer, 1, 0);
  if (bytesReceived <= 0) {
    return '\0';
  }
  return buffer[0];
}

//fonctions de traitement de messages

bool TraiterMessageContinue(int clientSocket, cv::VideoCapture& camera) {
  cv::Mat frame{};
  if (!CapturerImage(camera, frame)) {
    return false;
  }

  if (!EnvoyerCaractere(clientSocket, 'o')) {
    std::cerr << "Failed to send response 'o'" << std::endl;
    return false;
  }

  if (!EnvoyerImage(clientSocket, frame)) {
    return false;
  }

  return true;
}

bool TraiterMessageKill(int clientSocket) {
  EnvoyerCaractere(clientSocket, 'k');
  std::cout << "Arrêt demandé" << std::endl;
  return false;
}



int main() {
  // Creer et configurer le socket
  const int serverFd = CreerSocket();
  if (serverFd == -1) {
    return 1;
  }

  if (!ConfigurerSocketReuseAddr(serverFd)) {
    close(serverFd);
    return 1;
  }

  if (!BinderSocket(serverFd)) {
    close(serverFd);
    return 1;
  }

  if (!EcouterConnexions(serverFd)) {
    close(serverFd);
    return 1;
  }

  // Accepter le client
  const int clientSocket = AccepterClient(serverFd);
  if (clientSocket < 0) {
    close(serverFd);
    return 1;
  }

  // Ouvrir et configurer la caméra
  cv::VideoCapture camera{};
  if (!OuvrirCamera(camera)) {
    close(clientSocket);
    close(serverFd);
    return 1;
  }
  ConfigurerResolutionCamera(camera);

  // Boucle principale de communication
  bool continuer{true};
  while (continuer) {
    const char messageRecu = RecevoirCaractere(clientSocket);

    if (messageRecu == '\0') {
      std::cout << "Client disconnected" << std::endl;
      break;
    }

    if (messageRecu == 'c') {
      continuer = TraiterMessageContinue(clientSocket, camera);
    } else if (messageRecu == 'k') {
      continuer = TraiterMessageKill(clientSocket);
    }
  }

  // Nettoyage
  camera.release();
  close(clientSocket);
  close(serverFd);
  return 0;
}