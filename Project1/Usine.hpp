#pragma once
#include <deque>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "Grille.hpp"
#include "ReseauEnergie.hpp"
#include "Recette.hpp"
#include "Machine.hpp"
#include "Generateur.hpp"
#include "Convoyeur.hpp"
#include "Stockage.hpp"
#include "Boutique.hpp"

//==============================================================
//    Usine.hpp
//    Le "moteur" du jeu (sans aucun affichage) :
//      - possède tous les éléments posés par le joueur ;
//      - les construit (contre de l'argent) et les supprime ;
//      - fait avancer un cycle : énergie, conteneurs, convoyeurs, ventes ;
//      - tient les statistiques de production.
//    Les machines, elles, tournent seules dans leur propre thread.
//==============================================================


// Coût de construction de chaque élément (en $)
namespace Cout {
    constexpr int EXTRACTEUR = 50;
    constexpr int FOUR       = 80;
    constexpr int PRESSE     = 80;
    constexpr int ASSEMBLEUR = 150;
    constexpr int CONTENEUR  = 20;
    constexpr int CONVOYEUR  = 2;
    constexpr int SOLAIRE    = 60;
    constexpr int EOLIENNE   = 70;
    constexpr int BATTERIE   = 120;
    constexpr int BOUTIQUE   = 100;
}

constexpr int ARGENT_DE_DEPART = 1000;


class Usine {
private:
    Grille& grille;
    ReseauEnergie& reseau;

    // --- Éléments posés ---
    std::vector<std::unique_ptr<ElementGrille>> elements;   // propriétaire de tout
    std::map<const ElementGrille*, int> coutPaye;           // pour rembourser à la suppression

    std::vector<Machine*> machines;          // accès rapides par catégorie
    std::vector<Generateur*> generateurs;
    std::vector<Convoyeur*> convoyeurs;
    std::vector<Stockage*> stockages;
    std::vector<Boutique*> boutiques;

    // --- Recettes disponibles ---
    Recette extractionFer;
    Recette extractionNoigrumes;
    Recette cuissonBouton;        // Four   : fer -> bouton
    Recette pressageCapsule;      // Presse : noigrumes -> demi_capsule
    Recette assemblagePokeball;   // 2 demi_capsule + 1 bouton -> pokeball

    // --- Économie et statistiques ---
    int argent;
    int compteurId;
    int cycle;
    std::map<Ressource, int> productionArchivee;   // production des machines supprimées
    std::map<Ressource, int> ventes;               // total vendu par ressource
    int chiffreAffaires;

    struct Releve {                                // photo de la production à un instant
        int cycle;
        std::map<Ressource, int> totaux;
    };
    std::deque<Releve> historique;                 // pour calculer la cadence

    // --- Outils internes ---
    std::string nouvelId(const std::string& prefixe);
    Case& caseValide(int x, int y);                 // lève std::out_of_range
    Case* voisine(int x, int y, Direction d);       // nullptr si hors grille
    void verifierFonds(int cout) const;             // lève FondsInsuffisantsException
    void enregistrer(std::unique_ptr<ElementGrille> element, int cout);

    void majMeteo();
    void collecterProductionVoisine(Stockage* st);  // machines voisines -> conteneur
    void deposerChezVoisins(Stockage* st);          // conteneur -> machines, boutiques, convoyeurs
    void encaisserVentes();
    void releverProduction();

public:
    Usine(Grille& grille, ReseauEnergie& reseau);
    ~Usine();

    // --- Construction (chaque fonction peut lever une SimulateurException) ---
    void placerExtracteur(int x, int y);
    void placerFour(int x, int y);
    void placerPresse(int x, int y);
    void placerAssembleur(int x, int y);
    void placerStockage(int x, int y);
    void placerConvoyeur(int x, int y, Direction d);
    void placerSolaire(int x, int y);
    void placerEolienne(int x, int y);
    void placerBatterie(int x, int y);
    void placerBoutique(int x, int y);

    int supprimer(int x, int y);   // renvoie la somme remboursée, -1 si la case était vide
    void reinitialiser();          // carte vierge : tout est détruit, argent et statistiques remis à zéro
    void crediter(int montant);    // ajoute de l'argent (ex. : chaîne de départ offerte)

    // --- Simulation ---
    void avancerCycle();

    // --- Informations pour l'affichage ---
    int getCycle() const;
    int getArgent() const;
    int getNbElements() const;
    const ReseauEnergie& getReseau() const;

    int totalProduit(Ressource r) const;        // depuis le début de la partie
    int totalVendu(Ressource r) const;
    int getChiffreAffaires() const;
    float cadenceParMinute(Ressource r) const;  // sur les 30 dernières secondes
    float energieProduite() const;              // somme de la production des générateurs (par cycle)
    float energieConsommee() const;             // somme de la conso des machines (dernière étape)
};
