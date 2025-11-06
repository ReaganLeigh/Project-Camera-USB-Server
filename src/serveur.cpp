#include <arpa/inet.h>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <gpiod.h>
#include <iostream>
#include <mutex>
#include <netinet/in.h>
#include <opencv2/opencv.hpp>
#include <sys/socket.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>

constexpr int SERVER_PORT{4099};
constexpr int BUFFER_SIZE{2};
constexpr int BACKLOG{1};
constexpr int IMAGE_WIDTH_DEFAULT{800};
constexpr int IMAGE_HEIGHT_DEFAULT{600};
constexpr int CAMERA_ID{0};
constexpr const char* IMAGE_DIRECTORY{"images"};
constexpr const char* GPIO_CHIP{"gpiochip1"};
constexpr unsigned int BUTTON_LINE{92};

// VARIABLES (LIVRABLE 3 - THREAD GPIO)
bool boutonEnfonce{false};
std::mutex boutonMutex;
bool threadActif{true};
bool gpioDisponible{false};
cv::Mat derniereImage{};
std::mutex imageMutex;
int compteurImages{0};

// FONCTIONS RÉSEAU (LIVRABLES 1 & 2)
int CreerSocket() {
  return socket(AF_INET, SOCK_STREAM, 0);
}

bool ConfigurerSocketReuseAddr(int serverFd) {
  int opt{1};
  return setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) >= 0;
}

bool BinderSocket(int serverFd) {
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = INADDR_ANY;
  address.sin_port = htons(SERVER_PORT);
  return bind(serverFd, (sockaddr*)&address, sizeof(address)) >= 0;
}

bool EcouterConnexions(int serverFd) {
  return listen(serverFd, BACKLOG) >= 0;
}

int AccepterClient(int serverFd) {
  return accept(serverFd, nullptr, nullptr);
}

// FONCTIONS COMMUNICATION (LIVRABLE 2)
bool EnvoyerCaractere(int socket, char caractere) {
  return send(socket, &caractere, 1, 0) == 1;
}

char RecevoirCaractere(int socket) {
  char buffer[BUFFER_SIZE] = {0};
  const int bytesReceived = recv(socket, buffer, 1, 0);
  return (bytesReceived > 0) ? buffer[0] : '\0';
}

bool EnvoyerEntier(int socket, int valeur) {
  return send(socket, &valeur, sizeof(valeur), 0) == sizeof(valeur);
}

bool RecevoirEntier(int socket, int& valeur) {
  return recv(socket, &valeur, sizeof(valeur), MSG_WAITALL) == sizeof(valeur);
}

// FONCTIONS CAMÉRA (LIVRABLE 2)
bool OuvrirCamera(cv::VideoCapture& camera) {
  camera.open(CAMERA_ID);
  return camera.isOpened();
}

void ConfigurerResolutionCamera(cv::VideoCapture& camera, int width, int height) {
  camera.set(cv::CAP_PROP_FRAME_WIDTH, width);
  camera.set(cv::CAP_PROP_FRAME_HEIGHT, height);
}

bool CapturerImage(cv::VideoCapture& camera, cv::Mat& frame) {
  camera >> frame;
  return !frame.empty();
}

// FONCTIONS TRANSMISSION IMAGE (LIVRABLE 2)
bool EnvoyerMetadonnees(int clientSocket, const cv::Mat& image) {
  if (!EnvoyerEntier(clientSocket, image.rows)) return false;
  if (!EnvoyerEntier(clientSocket, image.cols)) return false;
  if (!EnvoyerEntier(clientSocket, image.type())) return false;
  
  const int imageSize = static_cast<int>(image.total() * image.elemSize());
  return EnvoyerEntier(clientSocket, imageSize);
}

bool EnvoyerDonneesImage(int clientSocket, const cv::Mat& image) {
  const int imageSize = static_cast<int>(image.total() * image.elemSize());
  const char* imageData = reinterpret_cast<const char*>(image.data);
  int bytesSent{0};

  while (bytesSent < imageSize) {
    const int result = send(clientSocket, imageData + bytesSent, 
                           imageSize - bytesSent, 0);
    if (result <= 0) return false;
    bytesSent += result;
  }
  return true;
}

bool EnvoyerImage(int clientSocket, const cv::Mat& image) {
  if (!EnvoyerMetadonnees(clientSocket, image)) return false;
  return EnvoyerDonneesImage(clientSocket, image);
}

// FONCTIONS GESTION IMAGES (LIVRABLE 3)
bool CreerRepertoireImages() {
  if (mkdir(IMAGE_DIRECTORY, 0755) == 0 || errno == EEXIST) {
    return true;
  }
  return false;
}

bool ViderRepertoire() {
  try {
    for (const auto& entry : std::filesystem::directory_iterator(IMAGE_DIRECTORY)) {
      std::filesystem::remove(entry.path());
    }
    return true;
  } catch (const std::exception& e) {
    return false;
  }
}

void SauvegarderImage(const cv::Mat& image) {
  if (image.empty()) return;
  
  std::string filename = std::string(IMAGE_DIRECTORY) + "/image-" +
                         std::to_string(compteurImages) + ".png";
  if (cv::imwrite(filename, image)) {
    compteurImages++;
  }
}

// FONCTIONS TRAITEMENT MESSAGES (LIVRABLES 2 & 3)
bool TraiterMessageContinue(int clientSocket, cv::VideoCapture& camera) {
  cv::Mat frame{};
  if (!CapturerImage(camera, frame)) return false;

  {
    std::lock_guard<std::mutex> lock(imageMutex);
    derniereImage = frame.clone();
  }

  if (!EnvoyerCaractere(clientSocket, 'o')) return false;
  return EnvoyerImage(clientSocket, frame);
}

bool TraiterMessageKill(int clientSocket) {
  EnvoyerCaractere(clientSocket, 'k');
  return false;
}

bool TraiterMessageResolution(int clientSocket, cv::VideoCapture& camera) {
  int width{0};
  int height{0};

  if (!RecevoirEntier(clientSocket, width)) return false;
  if (!RecevoirEntier(clientSocket, height)) return false;

  ConfigurerResolutionCamera(camera, width, height);
  ViderRepertoire();
  compteurImages = 0;

  return EnvoyerCaractere(clientSocket, 'o');
}

bool TraiterMessageBouton(int clientSocket) {
  if (!gpioDisponible) {
    return EnvoyerCaractere(clientSocket, 'o');
  }

  std::lock_guard<std::mutex> lock(boutonMutex);

  if (boutonEnfonce) {
    if (!EnvoyerCaractere(clientSocket, 'b')) return false;
    boutonEnfonce = false;
  } else {
    if (!EnvoyerCaractere(clientSocket, 'o')) return false;
  }

  return true;
}


// THREAD BOUTON-POUSSOIR (LIVRABLEV 3)
void ThreadBoutonPoussoir() {
  gpiod_chip* chip = gpiod_chip_open_by_name(GPIO_CHIP);
  if (!chip) return;

  gpiod_line* line = gpiod_chip_get_line(chip, BUTTON_LINE);
  if (!line) {
    gpiod_chip_close(chip);
    return;
  }

  if (gpiod_line_request_input(line, "bouton-poussoir") < 0) {
    gpiod_chip_close(chip);
    return;
  }

  gpioDisponible = true;

  int dernierEtat = gpiod_line_get_value(line);
  const auto tempsDebounce = std::chrono::milliseconds(15);
  auto dernierChangement = std::chrono::steady_clock::now();

  while (threadActif) {
    const int etatActuel = gpiod_line_get_value(line);
    const auto maintenant = std::chrono::steady_clock::now();

    if (etatActuel != dernierEtat) {
      if (maintenant - dernierChangement > tempsDebounce) {
        if (etatActuel == 0) {
          std::lock_guard<std::mutex> lock(boutonMutex);
          boutonEnfonce = true;

          {
            std::lock_guard<std::mutex> imgLock(imageMutex);
            if (!derniereImage.empty()) {
              SauvegarderImage(derniereImage);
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
}

int main() {
  CreerRepertoireImages();
  ViderRepertoire();

  const int serverFd = CreerSocket();
  if (serverFd == -1) return 1;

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

  const int clientSocket = AccepterClient(serverFd);
  if (clientSocket < 0) {
    close(serverFd);
    return 1;
  }

  cv::VideoCapture camera{};
  if (!OuvrirCamera(camera)) {
    close(clientSocket);
    close(serverFd);
    return 1;
  }
  ConfigurerResolutionCamera(camera, IMAGE_WIDTH_DEFAULT, IMAGE_HEIGHT_DEFAULT);

  std::thread threadBouton(ThreadBoutonPoussoir);
  std::this_thread::sleep_for(std::chrono::milliseconds(100));

  bool continuer{true};
  while (continuer) {
    const char messageRecu = RecevoirCaractere(clientSocket);
    if (messageRecu == '\0') break;

    if (messageRecu == 'c') {
      continuer = TraiterMessageContinue(clientSocket, camera);
    } else if (messageRecu == 'k') {
      continuer = TraiterMessageKill(clientSocket);
    } else if (messageRecu == 'r') {
      continuer = TraiterMessageResolution(clientSocket, camera);
    } else if (messageRecu == 'b') {
      continuer = TraiterMessageBouton(clientSocket);
    }
  }

  threadActif = false;
  if (threadBouton.joinable()) {
    threadBouton.join();
  }
  camera.release();
  close(clientSocket);
  close(serverFd);
  return 0;
}