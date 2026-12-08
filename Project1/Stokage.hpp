#pragma once
#include "Case.hpp"

// Conteneur : zone de stockage d'un seul type de ressource.
// Créé avec Ressource::aucun, il prend le type de la première ressource reçue
// et redevient libre quand il est vidé.
class Stockage : public ElementGrille {
private:
    Case* pos;
    Ressource typeRessource;
    int taille;
    int stockage;
    bool universel;   // true si créé avec Ressource::aucun

public:
    Stockage(Ressource type, int capaciteMax, int initial = 0);

    Elem getTypeElem() const override;
    Ressource getTypeRessource() const;
    int getTaille() const;
    int getStockage() const;
    Case* getPos() const;
    void setPos(Case* c);

    bool peutAccepter(Ressource res, int quantite) const;   // ajouter() réussirait-il ?
    bool ajouter(Ressource res, int quantite);
    bool retirer(Ressource res, int quantite);
};
