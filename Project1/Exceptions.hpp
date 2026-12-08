#pragma once
#include <stdexcept>
#include <string>

//========================================
//    Exceptions du simulateur
//========================================
// Toutes héritent de SimulateurException : le main peut toutes les
// attraper d'un coup avec catch (const SimulateurException& e).

class SimulateurException : public std::runtime_error {
public:
    explicit SimulateurException(const std::string& message)
        : std::runtime_error(message) {}
};

// Un élément est placé sur une case déjà occupée
class CaseOccupeeException : public SimulateurException {
public:
    CaseOccupeeException(int x, int y)
        : SimulateurException("Case (" + std::to_string(x) + ", " + std::to_string(y)
            + ") deja occupee") {}
};

// Une recette est incohérente ou inexploitable
class RecetteInvalideException : public SimulateurException {
public:
    explicit RecetteInvalideException(const std::string& raison)
        : SimulateurException("Recette invalide : " + raison) {}
};

// Une production ne peut pas être réalisée (pas de gisement, pas d'énergie...)
class ProductionImpossibleException : public SimulateurException {
public:
    explicit ProductionImpossibleException(const std::string& raison)
        : SimulateurException("Production impossible : " + raison) {}
};
