#include <iostream>
#include "Case.hpp"
#include "Convoyeur.hpp"

using namespace std;

    //Case* pos;
    //Case* entree;
    //Case* sortie;
    //Direction direction;
    //Ressource ressourceEnTransit;
    //bool occupe;

Convoyeur::Convoyeur(int X, int Y, Case* e, Case* s, Direction d) {
    pos->setX(X);
    pos->setY(Y);
    pos->setType(Elem::CONVOYEUR);

    entree = e;
    sortie = s;

    direction = d;
    ressourceEnTransit = Ressource::aucun;
    occupe = false;
}


Elem Convoyeur::getTypeElem() const {
    return pos->getTypeElem();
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

void Convoyeur::setEntree(Case* c) {
    entree = c;
}

void Convoyeur::setSortie(Case* c) {
    sortie = c;
}
void Convoyeur::setDirection(Direction d) {
    direction = d;
}


bool Convoyeur::transferer() {
    if (entree->getTypeElem() == Elem::CONTENEUR) {
        occupe = true;
    }
}