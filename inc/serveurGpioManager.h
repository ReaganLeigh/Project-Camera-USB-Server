/// @file serveurGpioManager.h
/// @brief Déclaration de la classe GpioManager pour la gestion du bouton GPIO
/// @authors Reagan Li et Gabriel Suarez Muniz
/// @date 2025/11/26

#include <gpiod.h>
#include <mutex>
#include <opencv2/opencv.hpp>
#include <optional>
#include <thread>

class NetworkManager;
class BuzzerManager;
class PhotoresistorManager;
class ImageManager;

constexpr const char *GPIO_CHIP{"gpiochip1"};
constexpr unsigned int BUTTON_LINE{92};

/// @class GpioManager
/// @brief Gère la surveillance du bouton-poussoir via GPIO avec debouncing.
/// Lance un thread secondaire qui surveille continuellement l'état du GPIO et
/// détecte les pressions. Thread-safe via mutex.
class GpioManager {
public:
  /// @brief Constructeur par défaut
  GpioManager();

  /// @brief Destructeur - arrête la surveillance
  ~GpioManager();

  /// @brief Constructeur de copie supprimé
  /// @param other Référence vers l'objet à copier
  GpioManager(const GpioManager &) = delete;

  /// @brief Opérateur d'assignation supprimé
  /// @param other Référence vers l'objet à assigner
  /// @return Référence vers GpioManager
  GpioManager &operator=(const GpioManager &) = delete;

  /// @brief Démarre la surveillance du bouton dans un thread séparé.
  /// @param imageManager Référence vers le gestionnaire d'images
  /// poursauvegarder
  /// @param derniereImage Référence vers le mutex protégeant l'image courante
  /// @param imageMutex Référence vers le mutex de l'image
  void DemarrerSurveillance(ImageManager &imageManager, cv::Mat &derniereImage,
                            std::mutex &imageMutex);

  /// @brief Arrête la surveillance du bouton.Attend la fin du thread avant de
  /// retourner.
  void ArreterSurveillance();

  /// @brief Vérifie si le bouton a été pressé (thread-safe).Réinitialise
  /// automatiquement le flag après lecture.
  /// @return true si le bouton a été pressé, false sinon
  bool BoutonPresse();

  /// @brief Vérifie si le GPIO est disponible.
  /// @return true si disponible, false sinon
  bool EstDisponible() const;

  /// @brief Vérifie l'état du bouton
  /// @return true si pressé, false sinon
  bool QuelquunAPresse();

  /// @brief Définit le PID du processus enfant actif
  /// @param pid Le PID du processus enfant
  void DefinirProcessusEnfant(pid_t pid);

  /// @brief Vérifie si un processus enfant est actif
  /// @return true si un enfant est actif, false sinon
  bool ProcessusEnfantActif() const;

  /// @brief Efface le PID du processus enfant
  void EffacerProcessusEnfant();

private:
  /// @brief Indique si le bouton est pressé
  bool _boutonEnfonce;

  /// @brief Mutex pour protéger l'accès au flag
  std::mutex _boutonMutex;

  /// @brief Indique si le thread est actif
  bool _threadActif;

  /// @brief Indique si le GPIO est disponible
  bool _gpioDisponible;

  /// @brief Thread de surveillance du bouton
  std::thread _threadBouton;

  /// @brief PID du processus enfant actif (0 si aucun)
  pid_t _processusEnfantPid;

  /// @brief Mutex pour protéger l'accès au PID enfant (mutable pour const)
  mutable std::mutex _enfantMutex;

  /// @brief Fonction exécutée par le thread de surveillance. Boucle infinie qui
  /// litl'état du GPIO avec debouncing.
  /// @param imageManager Référence vers le gestionnaire d'images
  /// @param derniereImage Référence vers l'image à sauvegarder
  /// @param imageMutex Référence vers le mutex de l'image
  void ThreadSurveillance(ImageManager &imageManager, cv::Mat &derniereImage,
                          std::mutex &imageMutex);
};