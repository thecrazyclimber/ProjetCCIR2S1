#pragma once
#include "Case.hpp"

//==============================================================
//    Stockage.hpp
//    Conteneur : zone de stockage d'un seul type de ressource.
//    Créé avec Ressource::aucun, il prend DÉFINITIVEMENT le type
//    de la première ressource reçue (pour changer, on le reconstruit).
//
//    À chaque cycle (géré par Usine), un conteneur :
//      - récupère la production des machines voisines ;
//      - dépose son contenu dans les machines, boutiques et
//        convoyeurs voisins qui en veulent.
//==============================================================

class Stockage : public ElementGrille {
private:
    Case* pos;
    Ressource typeRessource;
    int taille;
    int stockage;

public:
    Stockage(Case* pos, Ressource type = Ressource::aucun, int capaciteMax = 50);
    ~Stockage() override;

    // --- Informations ---
    Elem getTypeElem() const override;
    Case* getPos() const;
    Ressource getTypeRessource() const;
    int getTaille() const;
    int getStockage() const;

    // --- Échanges ---
    bool peutAccepter(Ressource res, int quantite) const;   // ajouter() réussirait-il ?
    bool ajouter(Ressource res, int quantite);
    bool retirer(Ressource res, int quantite);
};
