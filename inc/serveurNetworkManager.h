/// @file serveurNetworkManager.h
/// @brief Déclaration de la classe NetworkManager pour le serveur
/// @authors Reagan Li et Gabriel Suarez Muniz
/// @date 2025/11/26

#include <opencv2/opencv.hpp>
#include <optional>

constexpr int SERVER_PORT{4099};
constexpr int BUFFER_SIZE{2};
constexpr int BACKLOG{1};

enum class IntentionClient;
struct MessageClient;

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