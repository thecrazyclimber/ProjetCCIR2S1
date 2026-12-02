#pragma once
#include "Case.hpp"

enum class Direction {
    DROITE,
    BAS,
    GAUCHE,
    HAUT
};

class Convoyeur : public ElementGrille {
private:
    Case* pos;
    Case* entree;
    Case* sortie;
    Direction direction;
    Ressource ressourceEnTransit;
    bool occupe;

    bool prendreDepuis(Case* c);     // récupère 1 ressource sur la case d'entrée
    bool deposerVers(Case* c);       // dépose la ressource sur la case de sortie

public:
    Convoyeur(Case* pos, Case* e, Case* s, Direction d);
    ~Convoyeur() override;

    Elem getTypeElem() const override;
    Case* getPos() const;
    Case* getEntree() const;
    Case* getSortie() const;
    Direction getDirection() const;
    bool estOccupe() const;
    Ressource getRessourceEnTransit() const;

    void setEntree(Case*);
    void setSortie(Case*);
    void setDirection(Direction);

    bool transferer();
};
