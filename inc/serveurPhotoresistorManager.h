/// @file serveurPhotoresistorManager.h
/// @brief Déclaration de la classe PhotoresistorManager pour la gestion du
/// photorésistor
/// @authors Reagan Li et Gabriel Suarez Muniz
/// @date 2025/11/26

#include <optional>

constexpr const char *PHOTORESISTOR_PATH{
    "/sys/bus/iio/devices/iio:device0/in_voltage0_raw"};
constexpr int LIGHT_THRESHOLD{950};
constexpr int FIBONACCI_MAX_ITERATIONS{9};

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