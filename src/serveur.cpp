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

bool envoyerImage(int clientSocket, const cv::Mat &image) {
  // Envoyer les metadonnees de l'image (rows, cols, type)
  int imageSize{static_cast<int>(image.total() * image.elemSize())};
  int rows{image.rows};
  int cols{image.cols};
  int type{image.type()};

  // Envoyer rows
  if (send(clientSocket, &rows, sizeof(rows), 0) != sizeof(rows)) {
    return false;
  }

  // Envoyer cols
  if (send(clientSocket, &cols, sizeof(cols), 0) != sizeof(cols)) {
    return false;
  }

  // Envoyer type
  if (send(clientSocket, &type, sizeof(type), 0) != sizeof(type)) {
    return false;
  }

  // Envoyer la taille de l'image
  if (send(clientSocket, &imageSize, sizeof(imageSize), 0) !=
      sizeof(imageSize)) {
    return false;
  }

  // Envoyer les donnees de l'image
  int bytesSent{0};
  const char *imageData = reinterpret_cast<const char *>(image.data);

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

int main() {
  // Creation du socket
  int serverFd = socket(AF_INET, SOCK_STREAM, 0);
  if (serverFd == -1) {
    std::cerr << "Socket creation failed" << std::endl;
    return 1;
  }

  // Instancie SO_REUSEADDR pour eviter des erreurs bind
  int opt{1};
  if (setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
    std::cerr << "setsockopt failed" << std::endl;
    close(serverFd);
    return 1;
  }

  // Configurer les adresses
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = INADDR_ANY;
  address.sin_port = htons(SERVER_PORT);

  // Bind socket to port
  if (bind(serverFd, (sockaddr *)&address, sizeof(address)) < 0) {
    std::cerr << "Bind failed" << std::endl;
    close(serverFd);
    return 1;
  }

  // Connection du port
  if (listen(serverFd, BACKLOG) < 0) {
    std::cerr << "Listen failed" << std::endl;
    close(serverFd);
    return 1;
  }

  std::cout << "Server listening on port " << SERVER_PORT << "..." << std::endl;

  // Connection du client
  int clientSocket = accept(serverFd, nullptr, nullptr);
  if (clientSocket < 0) {
    std::cerr << "Accept failed" << std::endl;
    close(serverFd);
    return 1;
  }

  std::cout << "Client connected" << std::endl;

  // Ouvrir la camera
  cv::VideoCapture camera(CAMERA_ID);
  if (!camera.isOpened()) {
    std::cerr << "Cannot open camera" << std::endl;
    close(clientSocket);
    close(serverFd);
    return 1;
  }

  // Configurer la resolution de la camera
  camera.set(cv::CAP_PROP_FRAME_WIDTH, IMAGE_WIDTH);
  camera.set(cv::CAP_PROP_FRAME_HEIGHT, IMAGE_HEIGHT);

  std::cout << "Camera opened successfully" << std::endl;

  // Main communication loop
  char buffer[BUFFER_SIZE] = {0};
  cv::Mat frame{};

  while (true) {
    std::cout << "Waiting for client message..." << std::endl;

    // Message recu par le client
    int bytesReceived = recv(clientSocket, buffer, 1, 0);
    if (bytesReceived <= 0) {
      std::cout << "Client disconnected" << std::endl;
      break;
    }

    if (buffer[0] == 'c') {
      std::cout << "Received 'c' - Capturing and sending image" << std::endl;

      // Capturer une image
      camera >> frame;

      if (frame.empty()) {
        std::cerr << "Failed to capture image" << std::endl;
        break;
      }

      // Envoyer 'o' pour indiquer qu'on va envoyer une image
      const char response = 'o';
      if (send(clientSocket, &response, 1, 0) != 1) {
        std::cerr << "Failed to send response" << std::endl;
        break;
      }

      // Envoyer l'image
      if (!envoyerImage(clientSocket, frame)) {
        std::cerr << "Failed to send image" << std::endl;
        break;
      }

      std::cout << "Image sent successfully" << std::endl;

    } else if (buffer[0] == 'k') {
      // Envoie de k pour arreter
      const char response = 'k';
      send(clientSocket, &response, 1, 0);
      std::cout << "Arrêt demandé" << std::endl;
      break;
    }
  }

  // Nettoyer
  camera.release();
  close(clientSocket);
  close(serverFd);
  return 0;
}