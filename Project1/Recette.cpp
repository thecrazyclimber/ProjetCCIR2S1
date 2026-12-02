<<<<<<< Updated upstream
#include <iostream>
#include <string>
#include <map>
#include "Recette.hpp"

=======
#include "Recette.hpp"

//========================================
//    Recette
//========================================
>>>>>>> Stashed changes

Recette::Recette(std::string id, std::string nom,
    std::map<Ressource, int> entrees,
    Ressource sortie, int quantiteSortie,
    float energieRequise)
<<<<<<< Updated upstream
    : id(std::move(id)), nom(std::move(nom)), entrees(std::move(entrees)),
=======
    : id(id), nom(nom), entrees(entrees),
>>>>>>> Stashed changes
      sortie(sortie), quantiteSortie(quantiteSortie),
      energieRequise(energieRequise) {}

const std::string& Recette::getId() const {
<<<<<<< Updated upstream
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
=======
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
>>>>>>> Stashed changes
