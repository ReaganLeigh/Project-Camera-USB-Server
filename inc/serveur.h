/// @file serveur.h
/// @brief En-tête principal regroupant les composants du serveur de
/// surveillance
/// @authors Reagan Li et Gabriel Suarez Muniz
/// @date 2025/11/20
/// @note Contient la classe coordinatrice ProtocolHandler. Inclut les
/// gestionnaires modulaires: NetworkManager (serveur TCP/IP), CameraManager
/// (caméra USB), ImageManager (sauvegarde), GpioManager (bouton poussoir),
/// BuzzerManager (feedback PWM), PhotoresistorManager (détection luminosité).
/// Gère l'authentification QR code via processus enfants.

#include "serveurBuzzerManager.h"
#include "serveurCameraManager.h"
#include "serveurGpioManager.h"
#include "serveurImageManager.h"
#include "serveurNetworkManager.h"
#include "serveurPhotoresistorManager.h"
#include <mutex>
#include <opencv2/opencv.hpp>
#include <optional>
#include <string>
#include <sys/types.h>
#include <thread>

constexpr int AUTH_PORT{4098};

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

  /// @brief Permet de vérifier si dans un état ou la lumière est insuffisant
  /// pour le buffer
  bool _etaitLumiereInsuffisante;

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