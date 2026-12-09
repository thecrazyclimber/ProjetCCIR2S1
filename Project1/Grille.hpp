#pragma once
#include "Case.hpp"

//==============================================================
//    Grille.hpp
//    Le monde du simulateur : un tableau 2D de cases.
//==============================================================

constexpr int LARGEUR = 50;    // nombre de colonnes (x)
constexpr int LONGUEUR = 30;   // nombre de lignes (y)


class Grille {
private:
    Case cases[LARGEUR][LONGUEUR];   // accès : cases[x][y]

public:
    Grille();

    int getLargeur() const;
    int getLongueur() const;
    bool estDansGrille(int x, int y) const;

    Case& getCase(int x, int y);
    const Case& getCase(int x, int y) const;
    void setCase(Case& c, int x, int y);

    void print() const;   // affichage console
};
