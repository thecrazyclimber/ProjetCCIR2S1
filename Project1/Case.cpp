#include <iostream>
#include "Case.hpp"
#include "Exceptions.hpp"

//==============================================================
//    Case
//==============================================================


// ---------- Constructeurs ----------

Case::Case()
    : x(0), y(0), gisement(Ressource::aucun), type(Elem::VIDE), occupant(nullptr) {}

Case::Case(int x, int y)
    : x(x), y(y), gisement(Ressource::aucun), type(Elem::VIDE), occupant(nullptr) {}

Case::Case(int x, int y, Ressource gisement)
    : x(x), y(y), gisement(Ressource::aucun), type(Elem::VIDE), occupant(nullptr) {
    setGisement(gisement);
}

Case::Case(int x, int y, ElementGrille* occ)
    : x(x), y(y), gisement(Ressource::aucun), type(Elem::VIDE), occupant(nullptr) {
    setOccupant(occ);
}


// ---------- Lecture ----------

int Case::getX() const {
    return x;
}

int Case::getY() const {
    return y;
}

ElementGrille* Case::getOccupant() const {
    return occupant;
}

Elem Case::getTypeElem() const {
    return type;
}

Ressource Case::getGisement() const {
    return gisement;
}

bool Case::aGisement() const {
    return gisement != Ressource::aucun;
}

Elem Case::typeSansOccupant() const {
    if (aGisement()) {
        return Elem::RESS_NAT;
    }
    return Elem::VIDE;
}


// ---------- Modification ----------

void Case::setX(int X) {
    x = X;
}

void Case::setY(int Y) {
    y = Y;
}

void Case::setGisement(Ressource res) {
    gisement = res;

    // Une case libre avec un gisement devient une case RESS_NAT
    if (occupant == nullptr) {
        type = typeSansOccupant();
    }
}

void Case::setOccupant(ElementGrille* elem) {
    // On refuse de poser un élément sur une case déjà prise par un AUTRE élément
    if (elem != nullptr && occupant != nullptr && occupant != elem) {
        throw CaseOccupeeException(x, y);
    }

    occupant = elem;

    if (elem != nullptr) {
        type = elem->getTypeElem();
    }
    else {
        type = typeSansOccupant();
    }
}

void Case::liberer() {
    setOccupant(nullptr);
}


// ---------- Affichage console ----------

void Case::print() const {
    switch (type) {
    case Elem::RESS_NAT:   std::cout << "*"; break;
    case Elem::MACHINE:    std::cout << "M"; break;
    case Elem::GENERATEUR: std::cout << "G"; break;
    case Elem::CONVOYEUR:  std::cout << "="; break;
    case Elem::CONTENEUR:  std::cout << "#"; break;
    case Elem::BOUTIQUE:   std::cout << "$"; break;
    case Elem::VIDE:       std::cout << " "; break;
    }
}
