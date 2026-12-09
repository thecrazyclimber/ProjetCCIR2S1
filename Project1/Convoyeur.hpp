#pragma once
#include "Case.hpp"

//==============================================================
//    Convoyeur.hpp
//    Transporte UNE ressource à la fois, de sa case d'entrée
//    vers sa case de sortie.
//==============================================================

class Convoyeur : public ElementGrille {
private:
    Case* pos;
    Case* entree;
    Case* sortie;
    Direction direction;
    Ressource ressourceEnTransit;
    bool occupe;
    bool recuCeCycle;    // l'objet est arrivé pendant ce cycle : il ne repart qu'au suivant

    bool prendreDepuis(Case* c);     // récupère 1 ressource sur la case d'entrée
    bool deposerVers(Case* c);       // dépose la ressource sur la case de sortie

public:
    Convoyeur(Case* pos, Case* e, Case* s, Direction d);
    ~Convoyeur() override;

    // --- Informations ---
    Elem getTypeElem() const override;
    Case* getPos() const;
    Case* getEntree() const;
    Case* getSortie() const;
    Direction getDirection() const;
    bool estOccupe() const;
    Ressource getRessourceEnTransit() const;

    // --- Modification ---
    void setEntree(Case*);
    void setSortie(Case*);
    void setDirection(Direction);

    bool charger(Ressource res);     // un voisin pose une ressource dessus
    void nouveauCycle();             // autorise de nouveau l'objet à avancer
    bool transferer();               // une étape de transport (1 case par cycle au maximum)
};
