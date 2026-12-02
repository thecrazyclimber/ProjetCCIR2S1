#include "Stokage.hpp"

//========================================
//    Stockage
//========================================

Stockage::Stockage(Ressource type, int capaciteMax, int initial)
    : pos(nullptr), typeRessource(type), taille(capaciteMax), stockage(0) {
    if (initial > 0) {
        stockage = (initial > taille) ? taille : initial;
    }
}

Elem Stockage::getTypeElem() const {
    return Elem::CONTENEUR;
}
Ressource Stockage::getTypeRessource() const {
    return typeRessource;
}
int Stockage::getTaille() const {
    return taille;
}
int Stockage::getStockage() const {
    return stockage;
}

// Refuse si ce n'est pas la bonne ressource ou s'il n'y a pas assez de place
bool Stockage::ajouter(Ressource res, int quantite) {
    if (res != typeRessource || quantite <= 0) {
        return false;
    }
    if (stockage + quantite > taille) {
        return false;
    }
    stockage += quantite;
    return true;
}

// Refuse si ce n'est pas la bonne ressource ou s'il n'y en a pas assez
bool Stockage::retirer(Ressource res, int quantite) {
    if (res != typeRessource || quantite <= 0) {
        return false;
    }
    if (stockage < quantite) {
        return false;
    }
    stockage -= quantite;
    return true;
}
