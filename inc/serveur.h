/// @file serveur.h
/// @brief Déclarations des classes et structures pour le serveur de
/// surveillance vidéo
/// @authors Reagan Li et Gabriel Suarez Munix
/// @date 2025/11/20
/// @note Système de surveillance vidéo serveur utilisant TCP/IP, OpenCV et
/// GPIO.Le serveur fonctionne sur Odroid-C2 et capture des images de la caméra
/// USB pour les transmettre au client. Gère également la détection de
/// luminosité via photorésistance et le contrôle GPIO des boutons.
#include <mutex>
#include <opencv2/opencv.hpp>
#include <optional>
#include <string>
#include <sys/types.h>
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
constexpr int AUTH_PORT{4098};
constexpr const char *PWM_CHIP_PATH{"/sys/class/pwm/pwmchip0"};
constexpr int PWM_CHANNEL{0};
constexpr int BUZZER_FREQUENCY{1000};

/// @enum IntentionClient
/// @brief Énumération des intentions possibles du client
enum class IntentionClient {
  ///@brief Demande une nouvelle image
  VeutUneImage,

  /// @brief Demande un changement de résolution
  VeutChangerResolution,

  /// @brief Définit les dimensions de résolution
  DefinitResolution,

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
    case 's':
      return {IntentionClient::DefinitResolution, c, true};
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
  /// @brief Constructeur par défaut
  NetworkManager();

  /// @brief Destructeur - ferme les sockets
  ~NetworkManager();

  /// @brief Constructeur de copie supprimé
  /// @param other Référence vers l'objet à copier
  NetworkManager(const NetworkManager &) = delete;

  /// @brief Opérateur d'assignation supprimé
  /// @param other Référence vers l'objet à assigner
  /// @return Référence vers NetworkManager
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

  /// @brief Écoute et interprète un message du client
  /// @return Le message interprété, ou std::nullopt si erreur
  std::optional<MessageClient> EcouterLeClient() const;

  /// @brief Envoie 'o' pour confirmer la réception
  /// @return true si succès, false sinon
  bool ConfirmerReception() const;

  /// @brief Envoie 'b' pour signaler une pression du bouton
  /// @return true si succès, false sinon
  bool SignalerBoutonPresse() const;

  /// @brief Envoie 'd' pour signaler une lumière insuffisante
  /// @return true si succès, false sinon
  bool SignalerLumiereInsuffisante() const;

  /// @brief Envoie 'p' pour signaler un problème d'équipement
  /// @return true si succès, false sinon
  bool SignalerProblemeEquipement() const;

private:
  /// @brief Descripteur du socket serveur
  int _serverFd;

  /// @brief Descripteur du socket client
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

  /// @brief Vide le répertoire et réinitialise le compteur
  void RecommencerAZero();

private:
  /// @brief Compteur pour nommer les images (image-N.png)
  int _compteurImages;
};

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
  /// @brief Itération courante dans la séquence
  int _iterationActuelle;

  /// @brief Séquence de Fibonacci pour les délais
  static const int _fibonacci[FIBONACCI_MAX_ITERATIONS];
};

/// @class BuzzerManager
/// @brief Gère le contrôle du buzzer via l'interface PWM
class BuzzerManager {
public:
  /// @brief Constructeur par défaut
  BuzzerManager();

  /// @brief Destructeur - désactive le PWM
  ~BuzzerManager();

  /// @brief Constructeur de copie supprimé
  /// @param other Référence vers l'objet à copier
  BuzzerManager(const BuzzerManager &) = delete;

  /// @brief Opérateur d'assignation supprimé
  /// @param other Référence vers l'objet à assigner
  /// @return Référence vers BuzzerManager
  BuzzerManager &operator=(const BuzzerManager &) = delete;

  /// @brief Initialise le PWM pour le buzzer
  /// @return true si succès, false sinon
  bool Initialiser();

  /// @brief Joue une séquence de validation (3 notes de 0.5s avec pause de
  /// 0.5s)
  void JouerSequenceValidation();

  /// @brief Joue une séquence de blocage (1 note de 3s)
  void JouerSequenceBlocage();

private:
  /// @brief Active le PWM
  /// @return true si succès, false sinon
  bool Activer();

  /// @brief Désactive le PWM
  void Desactiver();

  /// @brief Configure la fréquence et le duty cycle
  /// @param frequence Fréquence en Hz
  /// @param dutyCycle Duty cycle en pourcentage (0-100)
  /// @return true si succès, false sinon
  bool Configurer(int frequence, int dutyCycle);

  /// @brief Joue un son pendant une durée donnée
  /// @param dureeMs Durée en millisecondes
  void JouerSon(int dureeMs);

  /// @brief Indique si le PWM est initialisé
  bool _initialise;

  /// @brief Indique si le PWM est exporté
  bool _exporte;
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

  /// @brief Répond au message reçu du client
  /// @param message Le message interprété
  /// @param derniereImage Référence vers l'image courante
  /// @param imageMutex Mutex pour protéger l'image
  /// @return true pour continuer, false pour arrêter
  bool RepondreAuMessage(const MessageClient &message, cv::Mat &derniereImage,
                         std::mutex &imageMutex);

private:
  /// @brief Référence vers le gestionnaire réseau
  NetworkManager &_network;

  /// @brief Référence vers le gestionnaire caméra
  CameraManager &_camera;

  /// @brief Référence vers le gestionnaire d'images
  ImageManager &_imageManager;

  /// @brief Référence vers le gestionnaire GPIO
  GpioManager &_gpio;

  /// @brief Référence vers le gestionnaire photorésistance
  PhotoresistorManager &_photoresistor;

  /// @brief Nombre de cycles restants avant vérification
  int _cyclesRestants;

  /// @brief Envoie une image au client
  /// @param derniereImage Référence vers l'image à envoyer
  /// @param imageMutex Mutex pour protéger l'image
  /// @return true si succès, false sinon
  bool EnvoyerUneImage(cv::Mat &derniereImage, std::mutex &imageMutex);

  /// @brief Change la résolution de la caméra
  /// @return true si succès, false sinon
  bool ChangerLaResolution();

  /// @brief Définit les dimensions de résolution
  /// @return true si succès, false sinon
  bool DefinirResolution();

  /// @brief Prépare l'arrêt du serveur
  /// @return false (pour arrêter la boucle)
  bool PreparerArret();

  /// @brief Renseigne le client sur l'état du bouton
  /// @return true si succès, false sinon
  bool RenseignerSurBouton();

  /// @brief Fonction exécutée par le processus enfant pour l'authentification
  /// @return Code de sortie du processus enfant
  static int ProcessusEnfantAuthentification();
};

/// @struct ConfigurationServeur
/// @brief Regroupe les références vers les gestionnaires du serveur
struct ConfigurationServeur {
  /// @brief Référence vers le gestionnaire réseau
  NetworkManager &reseau;

  /// @brief Référence vers le gestionnaire caméra
  CameraManager &camera;

  /// @brief Référence vers le gestionnaire d'images
  ImageManager &images;

  /// @brief Référence vers le gestionnaire GPIO
  GpioManager &gpio;

  /// @brief Référence vers la dernière photo capturée
  cv::Mat &dernierePhoto;

  /// @brief Référence vers le mutex de protection
  std::mutex &verrou;
};