#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>

int main() {
    // Create socket
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        std::cerr << "Socket creation failed" << std::endl;
        return 1;
    }

    // Set SO_REUSEADDR to avoid bind errors
    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        std::cerr << "setsockopt failed" << std::endl;
        close(server_fd);
        return 1;
    }

    // Configure address
    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(4099);

    // Bind socket to port 4099
    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        std::cerr << "Bind failed" << std::endl;
        close(server_fd);
        return 1;
    }

    // Listen for connections
    if (listen(server_fd, 1) < 0) {
        std::cerr << "Listen failed" << std::endl;
        close(server_fd);
        return 1;
    }

    std::cout << "Server listening on port 4099..." << std::endl;

    // Accept client connection
    int client_socket = accept(server_fd, nullptr, nullptr);
    if (client_socket < 0) {
        std::cerr << "Accept failed" << std::endl;
        close(server_fd);
        return 1;
    }

    std::cout << "Client connected" << std::endl;

    // Main communication loop
    char buffer[2] = {0};
    while (true) {
        // Receive message from client
        int bytes_received = recv(client_socket, buffer, 1, 0);
        if (bytes_received <= 0) {
            break;
        }

        // Process message
        if (buffer[0] == 'c') {
            // Send 'o' for continue
            char response = 'o';
            send(client_socket, &response, 1, 0);
        } else if (buffer[0] == 'k') {
            // Send 'k' and terminate
            char response = 'k';
            send(client_socket, &response, 1, 0);
            std::cout << "Arrêt demandé" << std::endl;
            break;
        }
    }

    // Clean up
    close(client_socket);
    close(server_fd);
    return 0;
}