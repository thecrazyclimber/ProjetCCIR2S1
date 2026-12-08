#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Grille.hpp"
#include "ReseauEnergie.hpp"
#include "Recette.hpp"
#include "Machine.hpp"
#include "Generateur.hpp"
#include "Convoyeur.hpp"
#include "Stokage.hpp"

//========================================
//    Usine
//========================================
// Possède tous les éléments posés par le joueur (unique_ptr) et sait :
//  - les placer sur la grille (lève une exception si c'est impossible) ;
//  - les supprimer ;
//  - faire avancer un cycle (générateurs + convoyeurs).
// Les machines, elles, tournent toutes seules dans leur propre thread.

class Usine {
private:
    Grille& grille;
    ReseauEnergie& reseau;

    std::vector<std::unique_ptr<ElementGrille>> elements;   // propriétaire de tout
    std::vector<Machine*> machines;                          // accès rapides par catégorie
    std::vector<Generateur*> generateurs;
    std::vector<Convoyeur*> convoyeurs;
    std::vector<Stockage*> stockages;

    // Recettes disponibles
    Recette extractionFer;
    Recette extractionNoigrumes;
    Recette fonteCapsule;      // fer -> demi_capsule
    Recette presseBouton;      // noigrumes -> bouton
    Recette assemblagePokeball; // 2 demi_capsule + 1 bouton -> pokeball

    int compteurId;
    int cycle;

    std::string nouvelId(const std::string& prefixe);
    Case& caseValide(int x, int y);                  // lève std::out_of_range
    Case* voisine(int x, int y, Direction d);        // nullptr si hors grille
    void majMeteo();
    void collecterProductionVoisine(Stockage* st);   // conteneur <- machines adjacentes

public:
    Usine(Grille& grille, ReseauEnergie& reseau);
    ~Usine();

    // Placement : chaque fonction peut lever une SimulateurException
    void placerExtracteur(int x, int y);
    void placerFour(int x, int y);
    void placerPresse(int x, int y);
    void placerAssembleur(int x, int y);
    void placerStockage(int x, int y);
    void placerConvoyeur(int x, int y, Direction d);
    void placerSolaire(int x, int y);
    void placerEolienne(int x, int y);
    void placerBatterie(int x, int y);

    bool supprimer(int x, int y);   // false si la case était vide

    void avancerCycle();            // énergie + transport
    int getCycle() const;
    int totalEnStock(Ressource r) const;
    int getNbElements() const;
};
