#include <iostream>
#include "Grille.hpp"

//==============================================================
//    Grille
//==============================================================


Grille::Grille() {
    for (int x = 0; x < LARGEUR; x++) {
        for (int y = 0; y < LONGUEUR; y++) {
            cases[x][y].setX(x);
            cases[x][y].setY(y);
        }
    }
}


int Grille::getLargeur() const {
    return LARGEUR;
}

int Grille::getLongueur() const {
    return LONGUEUR;
}

bool Grille::estDansGrille(int x, int y) const {
    return x >= 0 && x < LARGEUR && y >= 0 && y < LONGUEUR;
}


Case& Grille::getCase(int x, int y) {
    return cases[x][y];
}

const Case& Grille::getCase(int x, int y) const {
    return cases[x][y];
}

void Grille::setCase(Case& c, int x, int y) {
    cases[x][y] = c;
}

// ---- Ancien affichage console -----

void Grille::print() const {
    for (int y = 0; y < LONGUEUR; y++) {          // une ligne de l'écran = un y
        for (int x = 0; x < LARGEUR; x++) {
            cases[x][y].print();
        }
        std::cout << std::endl;
    }
}
