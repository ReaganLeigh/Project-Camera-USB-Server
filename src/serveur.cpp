#include <arpa/inet.h>
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <opencv2/opencv.hpp>

constexpr int SERVER_PORT{4099};
constexpr int BUFFER_SIZE{2};
constexpr int BACKLOG{1};

int main() {
  // Create socket
  int serverFd = socket(AF_INET, SOCK_STREAM, 0);
  if (serverFd == -1) {
    std::cerr << "Socket creation failed" << std::endl;
    return 1;
  }

  // Set SO_REUSEADDR to avoid bind errors
  int opt{1};
  if (setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
    std::cerr << "setsockopt failed" << std::endl;
    close(serverFd);
    return 1;
  }

  // Configure address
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

  // Listen for connections
  if (listen(serverFd, BACKLOG) < 0) {
    std::cerr << "Listen failed" << std::endl;
    close(serverFd);
    return 1;
  }

  std::cout << "Server listening on port " << SERVER_PORT << "..." << std::endl;

  // Accept client connection
  int clientSocket = accept(serverFd, nullptr, nullptr);
  if (clientSocket < 0) {
    std::cerr << "Accept failed" << std::endl;
    close(serverFd);
    return 1;
  }

  std::cout << "Client connected" << std::endl;

  // Main communication loop
  char buffer[BUFFER_SIZE] = {0};
  while (true) {
    // Receive message from client
    int bytesReceived = recv(clientSocket, buffer, 1, 0);
    if (bytesReceived <= 0) {
      break;
    }

    // Process message
    if (buffer[0] == 'c') {
      // Send 'o' for continue
      const char response = 'o';
      send(clientSocket, &response, 1, 0);
    } else if (buffer[0] == 'k') {
      // Send 'k' and terminate
      const char response = 'k';
      send(clientSocket, &response, 1, 0);
      std::cout << "Arrêt demandé" << std::endl;
      break;
    }
  }

  // Clean up
  close(clientSocket);
  close(serverFd);
  return 0;
}