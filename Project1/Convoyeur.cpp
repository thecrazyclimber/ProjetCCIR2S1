#include "Convoyeur.hpp"
#include "Stockage.hpp"
#include "Machine.hpp"
#include "Boutique.hpp"

//==============================================================
//    Convoyeur
//==============================================================
// - S'il est vide, il prend 1 ressource sur sa case d'entrée ;
// - s'il est chargé, il essaie de la déposer sur sa case de sortie.
// L'entrée peut être un Stockage, une Machine ou un autre Convoyeur.
// La sortie peut être un Stockage, une Machine, une Boutique ou un Convoyeur.
//
// Règle de synchronisation : un objet avance d'UNE case par cycle au maximum.
// Sans elle, les convoyeurs étant mis à jour l'un après l'autre, un objet
// pouvait traverser tout un tapis pendant un seul cycle, donc sans être dessiné.


Convoyeur::Convoyeur(Case* pos, Case* e, Case* s, Direction d)
    : pos(pos), entree(e), sortie(s), direction(d),
      ressourceEnTransit(Ressource::aucun), occupe(false), recuCeCycle(false) {

    if (pos != nullptr) {
        pos->setOccupant(this);   // se pose sur sa case (peut lever CaseOccupeeException)
    }
}

Convoyeur::~Convoyeur() {
    if (pos != nullptr && pos->getOccupant() == this) {
        pos->liberer();
    }
}


// ---------- Informations ----------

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


// ---------- Modification ----------

void Convoyeur::setEntree(Case* c) {
    entree = c;
}

void Convoyeur::setSortie(Case* c) {
    sortie = c;
}

void Convoyeur::setDirection(Direction d) {
    direction = d;
}

bool Convoyeur::charger(Ressource res) {
    if (occupe || res == Ressource::aucun) return false;

    ressourceEnTransit = res;
    occupe = true;
    recuCeCycle = true;   // il ne repartira qu'au prochain cycle
    return true;
}

void Convoyeur::nouveauCycle() {
    recuCeCycle = false;
}


// ---------- Transport ----------

// Prend 1 ressource sur la case c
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
        // On ne prend pas un objet que le convoyeur précédent vient de recevoir
        if (precedent->occupe && !precedent->recuCeCycle) {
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
    else if (auto* boutique = dynamic_cast<Boutique*>(occ)) {
        return boutique->vendre(ressourceEnTransit, 1);
    }
    else if (auto* suivant = dynamic_cast<Convoyeur*>(occ)) {
        return suivant->charger(ressourceEnTransit);
    }
    return false;
}

// Une étape de transport ; renvoie true si quelque chose a bougé
bool Convoyeur::transferer() {
    if (!occupe) {
        if (prendreDepuis(entree)) {
            occupe = true;
            recuCeCycle = true;   // pris ce cycle : il repartira au prochain
            return true;
        }
        return false;
    }

    if (recuCeCycle) {
        return false;             // arrivé ce cycle : on attend le suivant
    }

    if (deposerVers(sortie)) {
        ressourceEnTransit = Ressource::aucun;
        occupe = false;
        return true;
    }
    return false;   // sortie pleine ou absente : on garde la ressource
}
