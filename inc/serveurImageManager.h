/// @file serveurImageManager.h
/// @brief Déclaration de la classe ImageManager pour la gestion des images
/// @authors Reagan Li et Gabriel Suarez Muniz
/// @date 2025/11/26

#include <opencv2/opencv.hpp>
#include <string>

constexpr const char *IMAGE_DIRECTORY{"images"};

/// @class ImageManager
/// @brief Gère la création du répertoire images et la sauvegarde des captures.
/// Maintient un compteur d'images et assure la gestion du système de fichiers.
class ImageManager {
public:
  /// @brief Constructeur par défaut.
  ImageManager();

  /// @brief Crée le répertoire images s'il n'existe pas.
  /// @return true si succès ou si le répertoire existe déjà, false sinon
  bool CreerRepertoire() const;

  /// @brief Vide le contenu du répertoire images.
  /// @return true si succès, false sinon
  bool ViderRepertoire() const;

  /// @brief Sauvegarde une image au format PNG.Nomme le fichier "image-N.png"
  /// où N est le compteur actuel.Incrémente le compteur uniquement si la
  /// sauvegarde réussit.
  /// @param image L'image à sauvegarder
  void SauvegarderImage(const cv::Mat &image);

private:
  /// @brief Compteur pour nommer les images (image-N.png)
  int _compteurImages;
};