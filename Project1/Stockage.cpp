#include "Stockage.hpp"

//==============================================================
//    Stockage
//==============================================================


Stockage::Stockage(Case* pos, Ressource type, int capaciteMax)
    : pos(pos), typeRessource(type), taille(capaciteMax > 0 ? capaciteMax : 1),
      stockage(0) {

    if (pos != nullptr) {
        pos->setOccupant(this);   // se pose sur sa case (peut lever CaseOccupeeException)
    }
}

Stockage::~Stockage() {
    if (pos != nullptr && pos->getOccupant() == this) {
        pos->liberer();
    }
}


// ---------- Informations ----------

Elem Stockage::getTypeElem() const {
    return Elem::CONTENEUR;
}

Case* Stockage::getPos() const {
    return pos;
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


// ---------- Échanges ----------

bool Stockage::peutAccepter(Ressource res, int quantite) const {
    if (quantite <= 0 || res == Ressource::aucun) return false;

    // Mauvais type (un conteneur ne mélange pas les ressources)
    if (typeRessource != Ressource::aucun && res != typeRessource) return false;

    return stockage + quantite <= taille;   // assez de place ?
}

bool Stockage::ajouter(Ressource res, int quantite) {
    if (!peutAccepter(res, quantite)) return false;

    if (typeRessource == Ressource::aucun) {
        typeRessource = res;   // 1re ressource reçue : le conteneur prend ce type
    }

    stockage += quantite;
    return true;
}

bool Stockage::retirer(Ressource res, int quantite) {
    if (quantite <= 0 || res != typeRessource || stockage < quantite) return false;

    stockage -= quantite;
    return true;
}
