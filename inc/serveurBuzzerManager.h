/// @file serveurBuzzerManager.h
/// @brief Déclaration de la classe BuzzerManager pour la gestion du buzzer PWM
/// @authors Reagan Li et Gabriel Suarez Muniz
/// @date 2025/11/26

#include <string>

constexpr const char *PWM_CHIP_PATH{"/sys/class/pwm/pwmchip0"};
constexpr int PWM_CHANNEL{0};
constexpr int BUZZER_FREQUENCY{1000};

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