/// @file serveurCameraManager.h
/// @brief Déclaration de la classe CameraManager pour la gestion de la caméra
/// @authors Reagan Li et Gabriel Suarez Muniz
/// @date 2025/11/26

#include <opencv2/opencv.hpp>
#include <optional>

constexpr int CAMERA_ID{0};
constexpr int IMAGE_WIDTH_DEFAULT{800};
constexpr int IMAGE_HEIGHT_DEFAULT{600};

/// @class CameraManager
/// @brief Gère l'ouverture, configuration et capture d'images depuis la caméra
class CameraManager {
public:
  /// @brief Constructeur par défaut
  CameraManager();

  /// @brief Destructeur - ferme la caméra
  ~CameraManager();

  /// @brief Constructeur de copie supprimé
  /// @param other Référence vers l'objet à copier
  CameraManager(const CameraManager &) = delete;

  /// @brief Opérateur d'assignation supprimé
  /// @param other Référence vers l'objet à assigner
  /// @return Référence vers CameraManager
  CameraManager &operator=(const CameraManager &) = delete;

  /// @brief Ouvre la caméra et configure la résolution par défaut.
  /// @return true si succès, false sinon
  bool Initialiser();

  /// @brief Configure la résolution de capture.
  /// @param width Largeur en pixels
  /// @param height Hauteur en pixels
  void ConfigurerResolution(int width, int height);

  /// @brief Capture une image depuis la caméra.
  /// @param frame Référence où stocker l'image capturée
  /// @return true si succès, false sinon
  bool CapturerImage(cv::Mat &frame);

  /// @brief Prend une photo et la retourne
  /// @return L'image capturée, ou std::nullopt si erreur
  std::optional<cv::Mat> PrendrePhoto();

private:
  /// @brief Objet de capture vidéo OpenCV
  cv::VideoCapture _camera;
};