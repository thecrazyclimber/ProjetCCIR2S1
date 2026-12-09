#pragma once
#include <stdexcept>
#include <string>

//==============================================================
//    Exceptions.hpp
//    Toutes les erreurs du simulateur héritent de SimulateurException :
//    le jeu peut toutes les attraper d'un coup avec
//        catch (const SimulateurException& e)
//==============================================================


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


// Une production ne peut pas être réalisée (pas de gisement...)
class ProductionImpossibleException : public SimulateurException {
public:
    explicit ProductionImpossibleException(const std::string& raison)
        : SimulateurException("Production impossible : " + raison) {}
};


// Le joueur n'a pas assez d'argent pour construire
class FondsInsuffisantsException : public SimulateurException {
public:
    FondsInsuffisantsException(int cout, int argent)
        : SimulateurException("Fonds insuffisants : il faut " + std::to_string(cout)
                              + " $, vous avez " + std::to_string(argent) + " $") {}
};
