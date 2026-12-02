#include "Convoyeur.hpp"
#include "Stokage.hpp"
#include "Machine.hpp"

//========================================
//    Convoyeur
//========================================
// Un convoyeur transporte UNE ressource à la fois :
//  - s'il est vide, il prend 1 ressource sur sa case d'entrée ;
//  - s'il est chargé, il essaie de la déposer sur sa case de sortie.
// L'entrée et la sortie peuvent être un Stockage, une Machine ou un autre Convoyeur.

Convoyeur::Convoyeur(Case* pos, Case* e, Case* s, Direction d)
    : pos(pos), entree(e), sortie(s), direction(d),
      ressourceEnTransit(Ressource::aucun), occupe(false) {
    if (pos != nullptr) {
        pos->setOccupant(this);   // le convoyeur se pose sur sa case
    }
}

Convoyeur::~Convoyeur() {
    if (pos != nullptr && pos->getOccupant() == this) {
        pos->liberer();
    }
}

Elem Convoyeur::getTypeElem() const {
    return Elem::CONVOYEUR;
}
Case* Convoyeur::getPos() const {
    return pos;
}
Case* Convoyeur::getEntree() const {
    return entree;
}
Case* Convoyeur::getSortie() const {
    return sortie;
}
Direction Convoyeur::getDirection() const {
    return direction;
}
bool Convoyeur::estOccupe() const {
    return occupe;
}
Ressource Convoyeur::getRessourceEnTransit() const {
    return ressourceEnTransit;
}

void Convoyeur::setEntree(Case* c) {
    entree = c;
}
void Convoyeur::setSortie(Case* c) {
    sortie = c;
}
void Convoyeur::setDirection(Direction d) {
    direction = d;
}


// Prend 1 ressource sur la case c (stockage, machine ou convoyeur)
bool Convoyeur::prendreDepuis(Case* c) {
    if (c == nullptr || c->getOccupant() == nullptr) return false;
    ElementGrille* occ = c->getOccupant();

    if (auto* stock = dynamic_cast<Stockage*>(occ)) {
        Ressource res = stock->getTypeRessource();
        if (stock->retirer(res, 1)) {
            ressourceEnTransit = res;
            return true;
        }
    }
    else if (auto* machine = dynamic_cast<Machine*>(occ)) {
        Ressource res;
        if (machine->prelever(res)) {
            ressourceEnTransit = res;
            return true;
        }
    }
    else if (auto* precedent = dynamic_cast<Convoyeur*>(occ)) {
        if (precedent->occupe) {
            ressourceEnTransit = precedent->ressourceEnTransit;
            precedent->ressourceEnTransit = Ressource::aucun;
            precedent->occupe = false;
            return true;
        }
    }
    return false;
}

// Dépose la ressource transportée sur la case c
bool Convoyeur::deposerVers(Case* c) {
    if (c == nullptr || c->getOccupant() == nullptr) return false;
    ElementGrille* occ = c->getOccupant();

    if (auto* stock = dynamic_cast<Stockage*>(occ)) {
        return stock->ajouter(ressourceEnTransit, 1);
    }
    else if (auto* machine = dynamic_cast<Machine*>(occ)) {
        return machine->recevoir(ressourceEnTransit, 1);
    }
    else if (auto* suivant = dynamic_cast<Convoyeur*>(occ)) {
        if (!suivant->occupe) {
            suivant->ressourceEnTransit = ressourceEnTransit;
            suivant->occupe = true;
            return true;
        }
    }
    return false;
}

// Une étape de transport ; renvoie true si quelque chose a bougé
bool Convoyeur::transferer() {
    if (!occupe) {
        if (prendreDepuis(entree)) {
            occupe = true;
            return true;
        }
        return false;
    }

    if (deposerVers(sortie)) {
        ressourceEnTransit = Ressource::aucun;
        occupe = false;
        return true;
    }
    return false;   // sortie pleine ou absente : on garde la ressource
}
