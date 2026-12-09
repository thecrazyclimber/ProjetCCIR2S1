#include "Recette.hpp"
#include "Exceptions.hpp"

//==============================================================
//    Recette
//==============================================================


Recette::Recette(std::string id, std::string nom,
                 std::map<Ressource, int> entrees,
                 Ressource sortie, int quantiteSortie,
                 float energieRequise)
    : id(id), nom(nom), entrees(entrees),
      sortie(sortie), quantiteSortie(quantiteSortie),
      energieRequise(energieRequise) {

    // ---------- Vérifications ----------

    if (sortie == Ressource::aucun) {
        throw RecetteInvalideException(nom + " ne produit rien");
    }

    if (quantiteSortie <= 0) {
        throw RecetteInvalideException(nom + " : quantite produite <= 0");
    }

    if (energieRequise < 0.0f) {
        throw RecetteInvalideException(nom + " : energie negative");
    }

    for (const auto& [ingredient, quantite] : this->entrees) {
        if (ingredient == Ressource::aucun || quantite <= 0) {
            throw RecetteInvalideException(nom + " : ingredient invalide");
        }
        if (ingredient == sortie) {
            throw RecetteInvalideException(nom + " : le produit est aussi un ingredient");
        }
    }
}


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
