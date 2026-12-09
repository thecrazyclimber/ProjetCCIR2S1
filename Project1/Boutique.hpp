#pragma once
#include <map>
#include <string>
#include "Case.hpp"

//==============================================================
//    Boutique.hpp
//    Usage des produits : la boutique vend tout ce qu'on lui
//    apporte (par convoyeur ou depuis un conteneur voisin).
//    L'argent gagné sert à construire de nouvelles machines.
//==============================================================

class Boutique : public ElementGrille {
private:
    std::string id;
    Case* pos;
    int caisse;                          // argent pas encore encaissé par l'usine
    std::map<Ressource, int> ventes;     // ventes pas encore comptées par l'usine

public:
    Boutique(std::string id, Case* pos);
    ~Boutique() override;

    Elem getTypeElem() const override;   // Elem::BOUTIQUE
    const std::string& getId() const;
    Case* getPos() const;

    static int prixDeVente(Ressource r);

    bool vendre(Ressource r, int quantite);

    // Transmet l'argent et les ventes à l'usine, puis remet la caisse à zéro
    int encaisser(std::map<Ressource, int>& totalVentes);
};
