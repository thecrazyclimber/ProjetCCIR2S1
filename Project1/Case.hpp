#pragma once
#include "Types.hpp"
#include "ElementGrille.hpp"

//==============================================================
//    Case.hpp
//    Une case de la grille : sa position, un gisement éventuel
//    et l'élément posé dessus.
//==============================================================

class Case {
private:
    int x;
    int y;
    Ressource gisement;         // ressource naturelle sous la case, ou aucun
    Elem type;                  // ce qu'on voit sur la case (déduit, jamais saisi à la main)
    ElementGrille* occupant;    // nullptr si rien n'est posé

    Elem typeSansOccupant() const;   // RESS_NAT si gisement, sinon VIDE

public:
    Case();
    Case(int x, int y);                         // case vide
    Case(int x, int y, Ressource gisement);     // case avec gisement
    Case(int x, int y, ElementGrille* occ);     // case occupée

    // --- Lecture ---
    int getX() const;
    int getY() const;
    ElementGrille* getOccupant() const;
    Elem getTypeElem() const;
    Ressource getGisement() const;
    bool aGisement() const;

    // --- Modification ---
    void setX(int);
    void setY(int);
    void setGisement(Ressource);
    void setOccupant(ElementGrille* elem);   // lève CaseOccupeeException si la case est prise
    void liberer();                          // retire l'occupant, le gisement reste

    void print() const;                      // affichage console (1 caractère)
};
