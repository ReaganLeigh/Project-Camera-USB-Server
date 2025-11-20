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

ImageManager::ImageManager() : _compteurImages{0} {}

bool ImageManager::CreerRepertoire() const {
  if (mkdir(IMAGE_DIRECTORY, 0755) == 0) {
    std::cout << "Répertoire 'images' créé" << std::endl;
    return true;
  } else if (errno == EEXIST) {
    std::cout << "Répertoire 'images' existe déjà" << std::endl;
    return true;
  } else {
    std::cerr << "Échec de création du répertoire 'images'" << std::endl;
    return false;
  }
}

bool ImageManager::ViderRepertoire() const {
  try {
    int count{0};
    for (const auto &entry :
         std::filesystem::directory_iterator(IMAGE_DIRECTORY)) {
      std::filesystem::remove(entry.path());
      count++;
    }
    if (count > 0) {
      std::cout << "Répertoire 'images' vidé (" << count
                << " fichiers supprimés)" << std::endl;
    }
    return true;
  } catch (const std::exception &e) {
    std::cerr << "Échec de vidage du répertoire: " << e.what() << std::endl;
    return false;
  }
}

void ImageManager::SauvegarderImage(const cv::Mat &image) {
  if (image.empty()) {
    std::cerr << "Impossible de sauvegarder une image vide" << std::endl;
    return;
  }

  std::string filename = std::string(IMAGE_DIRECTORY) + "/image-" +
                         std::to_string(_compteurImages) + ".png";
  if (cv::imwrite(filename, image)) {
    std::cout << "Image sauvegardée: " << filename << std::endl;
    _compteurImages++;
  } else {
    std::cerr << "Échec de sauvegarde de l'image: " << filename << std::endl;
  }
}

void ImageManager::ReinitialiserCompteur() { _compteurImages = 0; }

void ImageManager::RecommencerAZero() {
  ViderRepertoire();
  ReinitialiserCompteur();
}
