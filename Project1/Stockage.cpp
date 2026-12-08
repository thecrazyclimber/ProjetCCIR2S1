#include "Stokage.hpp"

//========================================
//    Stockage
//========================================

Stockage::Stockage(Ressource type, int capaciteMax, int initial)
    : pos(nullptr), typeRessource(type), taille(capaciteMax > 0 ? capaciteMax : 1),
    stockage(0), universel(type == Ressource::aucun) {
    if (initial > 0 && type != Ressource::aucun) {
        stockage = (initial < taille) ? initial : taille;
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
Case* Stockage::getPos() const {
    return pos;
}
void Stockage::setPos(Case* c) {
    pos = c;
}

bool Stockage::peutAccepter(Ressource res, int quantite) const {
    if (quantite <= 0 || res == Ressource::aucun) return false;
    if (typeRessource != Ressource::aucun && res != typeRessource) return false;   // mauvais type
    return stockage + quantite <= taille;                                          // assez de place
}

bool Stockage::ajouter(Ressource res, int quantite) {
    if (!peutAccepter(res, quantite)) return false;
    if (typeRessource == Ressource::aucun) typeRessource = res;   // 1re ressource reçue
    stockage += quantite;
    return true;
}

bool Stockage::retirer(Ressource res, int quantite) {
    if (quantite <= 0 || res != typeRessource || stockage < quantite) return false;
    stockage -= quantite;
    if (stockage == 0 && universel) typeRessource = Ressource::aucun;   // redevient libre
    return true;
}
