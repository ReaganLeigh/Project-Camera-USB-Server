#include <mutex>
#include <opencv2/opencv.hpp>
#include <optional>
#include <string>
#include <thread>

constexpr int SERVER_PORT{4099};
constexpr int BUFFER_SIZE{2};
constexpr int BACKLOG{1};
constexpr int IMAGE_WIDTH_DEFAULT{800};
constexpr int IMAGE_HEIGHT_DEFAULT{600};
constexpr int CAMERA_ID{0};
constexpr const char *IMAGE_DIRECTORY{"images"};
constexpr const char *GPIO_CHIP{"gpiochip1"};
constexpr unsigned int BUTTON_LINE{92};
constexpr const char *PHOTORESISTOR_PATH{
    "/sys/bus/iio/devices/iio:device0/in_voltage0_raw"};
constexpr int LIGHT_THRESHOLD{950};
constexpr int FIBONACCI_MAX_ITERATIONS{9};

/// @enum IntentionClient
/// @brief Énumération des intentions possibles du client
enum class IntentionClient {
  ///@brief Demande une nouvelle image
  VeutUneImage,

  /// @brief Demande un changement de résolution
  VeutChangerResolution,

  /// @brief Demande l'arrêt du serveur
  VeutArreter,

  /// @brief Demande l'état du bouton GPIO
  DemandeEtatBouton,

  /// @brief Message non reconnu
  Inconnue
};

/// @struct MessageClient
/// @brief Représente un message reçu du client avec son intention
struct MessageClient {
  /// @brief L'intention interprétée
  IntentionClient intention;

  /// @brief Le caractère reçu
  char caractere;

  /// @brief Indique si le message est valide
  bool estValide;

  /// @brief Interprète un caractère en message client
  /// @param c Le caractère à interpréter
  /// @return Structure MessageClient avec l'intention et la validité
  static MessageClient Interpreter(char c) {
    switch (c) {
    case 'c':
      return {IntentionClient::VeutUneImage, c, true};
    case 'k':
      return {IntentionClient::VeutArreter, c, true};
    case 'r':
      return {IntentionClient::VeutChangerResolution, c, true};
    case 'b':
      return {IntentionClient::DemandeEtatBouton, c, true};
    default:
      return {IntentionClient::Inconnue, c, false};
    }
  }
};

/// @class NetworkManager
/// @brief Gère toutes les opérations réseau TCP/IP du serveur.
class NetworkManager {
public:
  /// @brief Default Constructor
  NetworkManager();

  /// @brief Default Destructor
  ~NetworkManager();

  /// @brief Constructeur de copie supprimé
  /// @param
  NetworkManager(const NetworkManager &) = delete;

  /// @brief
  /// @param
  /// @return
  NetworkManager &operator=(const NetworkManager &) = delete;

  /// @brief Crée et configure le socket serveur. Configure SO_REUSEADDR, bind
  /// et listen.
  /// @return true si succès, false sinon
  bool InitialiserServeur();

  /// @brief Accepte une connexion client (bloquant).
  /// @return true si un client est connecté, false sinon
  bool AccepterClient();

  /// @brief Envoie un caractère unique au client.
  /// @param caractere Le caractère à envoyer
  /// @return true si succès, false sinon
  bool EnvoyerCaractere(char caractere) const;

  /// @brief Reçoit un caractère unique du client (bloquant).
  /// @return Le caractère reçu, ou std::nullopt si erreur
  std::optional<char> RecevoirCaractere() const;

  /// @brief Envoie un entier (4 bytes) au client.
  /// @param valeur L'entier à envoyer
  /// @return true si succès, false sinon
  bool EnvoyerEntier(int valeur) const;

  /// @brief Reçoit un entier (4 bytes) du client avec MSG_WAITALL.
  /// @param valeur Référence où stocker l'entier reçu
  /// @return true si succès, false sinon
  bool RecevoirEntier(int &valeur) const;

  /// @brief Envoie une image complète (métadonnées + données).
  /// @param image L'image à envoyer
  /// @return true si succès, false sinon
  bool EnvoyerImage(const cv::Mat &image) const;

  /// @brief Ferme la connexion client.
  void FermerClient();

  /// @brief
  /// @return
  std::optional<MessageClient> EcouterLeClient() const;

  /// @brief
  /// @return
  bool ConfirmerReception() const;

  /// @brief
  /// @return
  bool SignalerBoutonPresse() const;

  /// @brief
  /// @return
  bool SignalerLumiereInsuffisante() const;

  /// @brief
  /// @return
  bool SignalerProblemeEquipement() const;

private:
  /// @brief
  int _serverFd;

  /// @brief
  int _clientSocket;

  /// @brief Crée le socket TCP.
  /// @return Le descripteur du socket, ou -1 si erreur
  int CreerSocket() const;

  /// @brief Configure SO_REUSEADDR et SO_REUSEPORT.
  /// @param serverFd Le descripteur du socket à configurer
  /// @return true si succès, false sinon
  bool ConfigurerSocketReuseAddr(int serverFd) const;

  /// @brief Bind le socket au port SERVER_PORT.
  /// @param serverFd Le descripteur du socket à binder
  /// @return true si succès, false sinon
  bool BinderSocket(int serverFd) const;

  /// @brief Met le socket en mode écoute.
  /// @param serverFd Le descripteur du socket
  /// @return true si succès, false sinon
  bool EcouterConnexions(int serverFd) const;

  /// @brief Envoie les métadonnées d'une image.
  /// @param image L'image dont on envoie les métadonnées
  /// @return true si succès, false sinon
  bool EnvoyerMetadonnees(const cv::Mat &image) const;

  /// @brief Envoie les données brutes (pixels) d'une image.
  /// @param image L'image dont on envoie les données
  /// @return true si succès, false sinon
  bool EnvoyerDonneesImage(const cv::Mat &image) const;
};

/// @class CameraManager
/// @brief Gère l'ouverture, configuration et capture d'images depuis la caméra
class CameraManager {
public:
  /// @brief
  CameraManager();

  /// @brief
  ~CameraManager();

  /// @brief
  /// @param
  CameraManager(const CameraManager &) = delete;

  /// @brief
  /// @param
  /// @return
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

  /// @brief
  /// @return
  std::optional<cv::Mat> PrendrePhoto();

private:
  /// @brief
  cv::VideoCapture _camera;
};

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

  /// @brief Réinitialise le compteur d'images à 0.
  void ReinitialiserCompteur();

  /// @brief
  void RecommencerAZero();

private:
  /// @brief
  int _compteurImages;
};

/// @class GpioManager
/// @brief Gère la surveillance du bouton-poussoir via GPIO avec debouncing.
/// Lance un thread secondaire qui surveille continuellement l'état du GPIO et
/// détecte les pressions. Thread-safe via mutex.
class GpioManager {
public:
  /// @brief
  GpioManager();

  /// @brief
  ~GpioManager();

  /// @brief
  /// @param
  GpioManager(const GpioManager &) = delete;

  /// @brief
  /// @param
  /// @return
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

  /// @brief
  /// @return
  bool QuelquunAPresse();

private:
  /// @brief
  bool _boutonEnfonce;

  /// @brief
  std::mutex _boutonMutex;

  /// @brief
  bool _threadActif;

  /// @brief
  bool _gpioDisponible;

  /// @brief
  std::thread _threadBouton;

  /// @brief Fonction exécutée par le thread de surveillance. Boucle infinie qui
  /// litl'état du GPIO avec debouncing.
  /// @param imageManager Référence vers le gestionnaire d'images
  /// @param derniereImage Référence vers l'image à sauvegarder
  /// @param imageMutex Référence vers le mutex de l'image
  void ThreadSurveillance(ImageManager &imageManager, cv::Mat &derniereImage,
                          std::mutex &imageMutex);
};

/// @class PhotoresistorManager
/// @brief Gère la lecture de la résistance photosensible via l'interface IIO.
/// Implémente la logique de la suite de Fibonacci pour les délais.
class PhotoresistorManager {
public:
  /// @brief Constructeur par défaut.
  PhotoresistorManager();

  /// @brief Lit la valeur actuelle de la photorésistance.
  /// @return La valeur lue, ou std::nullopt si erreur
  std::optional<int> LireValeur() const;

  /// @brief Vérifie si la lumière est suffisante.
  /// @return true si lumière suffisante, false sinon
  bool LumiereEstSuffisante() const;

  /// @brief Obtient le délai actuel selon la suite de Fibonacci.
  /// @return Le délai en secondes
  int ObtenirDelaiActuel() const;

  /// @brief Passe à l'itération suivante de Fibonacci.
  void IterationSuivante();

  /// @brief Réinitialise les itérations à 0.
  void ReinitialiserIterations();

  /// @brief Vérifie si le nombre maximum d'itérations est atteint.
  /// @return true si maximum atteint, false sinon
  bool MaxIterationsAtteint() const;

private:
  /// @brief
  int _iterationActuelle;

  /// @brief
  static const int _fibonacci[FIBONACCI_MAX_ITERATIONS];
};

/// @class ProtocolHandler
/// @brief Gère la logique du protocole de communication client-serveur.Traite
/// les différents messages reçus ('c', 'k', 'r', 'b') et coordonne les actions
/// entre les différents gestionnaires.
class ProtocolHandler {
public:
  /// @brief Constructeur.
  /// @param network Référence vers le gestionnaire réseau
  /// @param camera Référence vers le gestionnaire caméra
  /// @param imageManager Référence vers le gestionnaire d'images
  /// @param gpio Référence vers le gestionnaire GPIO
  /// @param photoresistor Référence vers le gestionnaire photorésistance
  ProtocolHandler(NetworkManager &network, CameraManager &camera,
                  ImageManager &imageManager, GpioManager &gpio,
                  PhotoresistorManager &photoresistor);

  /// @brief Traite le message 'c' (continue).Capture une image, la stocke,
  /// envoie 'o' et transmet l'image.
  /// @param derniereImage Référence où stocker l'image capturée
  /// @param imageMutex Mutex pour protéger l'image
  /// @return true pour continuer la boucle, false pour arrêter
  bool TraiterContinue(cv::Mat &derniereImage, std::mutex &imageMutex);

  /// @brief Traite le message 'k' (kill). Envoie 'k' en confirmation.
  /// @return false (arrêt du serveur)
  bool TraiterKill();

  /// @brief Traite le message 'r' (resolution).Reçoit largeur et hauteur,
  /// reconfigure la caméra, vide le répertoire.
  /// @return true si succès, false sinon
  bool TraiterResolution();

  /// @brief Traite le message 'b'. Vérifie l'état du bouton et envoie 'b' ou
  /// 'o'.
  /// @return true si succès, false sinon
  bool TraiterBouton();

  /// @brief
  /// @param message
  /// @param derniereImage
  /// @param imageMutex
  /// @return
  bool RepondreAuMessage(const MessageClient &message, cv::Mat &derniereImage,
                         std::mutex &imageMutex);

private:
  /// @brief
  NetworkManager &_network;

  /// @brief
  CameraManager &_camera;

  /// @brief
  ImageManager &_imageManager;

  /// @brief
  GpioManager &_gpio;

  /// @brief
  PhotoresistorManager &_photoresistor;

  /// @brief
  int _cyclesRestants;

  /// @brief
  /// @param derniereImage
  /// @param imageMutex
  /// @return
  bool EnvoyerUneImage(cv::Mat &derniereImage, std::mutex &imageMutex);

  /// @brief
  /// @return
  bool ChangerLaResolution();

  /// @brief
  /// @return
  bool PreparerArret();

  /// @brief
  /// @return
  bool RenseignerSurBouton();
};

/// @struct
/// @brief
struct ConfigurationServeur {
  /// @brief
  NetworkManager &reseau;

  /// @brief
  CameraManager &camera;

  /// @brief
  ImageManager &images;

  /// @brief
  GpioManager &gpio;

  /// @brief
  cv::Mat &dernierePhoto;

  /// @brief
  std::mutex &verrou;
};