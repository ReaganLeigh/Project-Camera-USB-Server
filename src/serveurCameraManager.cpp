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

CameraManager::CameraManager() {}
CameraManager::~CameraManager() { _camera.release(); }
bool CameraManager::Initialiser() {
  _camera.open(CAMERA_ID);
  if (!_camera.isOpened()) {
    std::cerr << "Impossible d'ouvrir la caméra" << std::endl;
    return false;
  }
  std::cout << "Caméra ouverte avec succès" << std::endl;

  ConfigurerResolution(IMAGE_WIDTH_DEFAULT, IMAGE_HEIGHT_DEFAULT);
  return true;
}

void CameraManager::ConfigurerResolution(int width, int height) {
  _camera.set(cv::CAP_PROP_FRAME_WIDTH, width);
  _camera.set(cv::CAP_PROP_FRAME_HEIGHT, height);
  std::cout << "Résolution configurée: " << width << "x" << height << std::endl;
}

bool CameraManager::CapturerImage(cv::Mat &frame) {
  _camera >> frame;
  if (frame.empty()) {
    std::cerr << "Échec de capture d'image" << std::endl;
    return false;
  }
  return true;
}

std::optional<cv::Mat> CameraManager::PrendrePhoto() {
  cv::Mat photo;
  if (CapturerImage(photo)) {
    return photo;
  }
  return std::nullopt;
}