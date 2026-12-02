#include "Recette.hpp"

//========================================
//    Recette
//========================================

Recette::Recette(std::string id, std::string nom,
    std::map<Ressource, int> entrees,
    Ressource sortie, int quantiteSortie,
    float energieRequise)
    : id(id), nom(nom), entrees(entrees),
    sortie(sortie), quantiteSortie(quantiteSortie),
    energieRequise(energieRequise) {}

const std::string& Recette::getId() const {
    return id;
}
const std::string& Recette::getNom() const {
    return nom;
}
const std::map<Ressource, int>& Recette::getEntrees() const {
    return entrees;
}
Ressource Recette::getSortie() const {
    return sortie;
}
int Recette::getQuantiteSortie() const {
    return quantiteSortie;
}
float Recette::getEnergieRequise() const {
    return energieRequise;
}
