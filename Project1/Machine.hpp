#pragma once
#include <atomic>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include "Case.hpp"
#include "Recette.hpp"
#include "ReseauEnergie.hpp"

//==============================================================
//    Machine.hpp
//    Les machines transforment des ressources. Chacune tourne
//    dans son propre thread (une étape toutes les 100 ms).
//
//      Machine (classe mère)
//       ├── Extracteur : produit à l'infini, posé sur un gisement
//       ├── Four       : doit préchauffer avant de cuire
//       ├── Presse     : travaille par lots de 3
//       └── Assembleur : assemble en plusieurs étapes
//==============================================================


class Machine : public ElementGrille {
protected:
    std::string id;
    Case* pos;
    float conso;                             // énergie de fonctionnement par étape
    Recette recette;
    ReseauEnergie* reseau;

    std::atomic<bool> actif;                 // le thread tourne tant que actif == true
    std::thread worker;

    std::map<Ressource, int> stockEntree;    // ingrédients reçus
    int stockSortie;                         // produits finis en attente d'être évacués
    std::atomic<int> totalProduit;           // compteur pour les statistiques
    float energieEtape;                      // énergie obtenue pendant l'étape en cours (thread machine seul)
    std::atomic<float> consoDerniereEtape;   // énergie consommée lors de la dernière étape (lue par l'affichage)
    mutable std::mutex mtx;                  // protège les stocks (thread machine + thread principal)

    static constexpr int CAPACITE_MAX = 10;      // capacité de chaque stock interne

    // --- Outils pour les sous-classes ---
    bool peutProduireLots(int nbLots) const; // assez d'ingrédients et de place pour nbLots ?
    void consommerLots(int nbLots);
    void ajouterSortie(int quantite);
    bool demanderEnergie(float quantite);    // true si le réseau a fourni l'énergie

    // Une étape de travail ; chaque sous-classe peut la redéfinir
    virtual void etapeProduction();
    void boucleProduction();                 // fonction exécutée par le thread

public:
    Machine(std::string id, Case* pos, float conso, Recette recette, ReseauEnergie* reseau);
    ~Machine() override;

    // --- Informations ---
    Elem getTypeElem() const override;
    const std::string& getId() const;
    Case* getPos() const;
    int getStockSortie() const;
    int getStockEntree(Ressource res) const;
    int getTotalProduit() const;
    float getConsoDerniereEtape() const;     // 0 si la machine n'a rien fait
    const Recette& getRecette() const;
    virtual Ressource getTypeSortie() const;
    virtual std::string getEtat() const;     // texte court pour l'affichage

    // --- Échanges avec les convoyeurs et les conteneurs ---
    bool recevoir(Ressource res, int quantite);   // dépose un ingrédient dans la machine
    bool prelever(Ressource& res);                // retire 1 produit fini

    // --- Production (1 lot) ---
    virtual bool peutProd() const;
    virtual void consomme();
    virtual void produit();

    // --- Thread ---
    void demarrer();
    void arreter();
};


//==============================================================

class Extracteur : public Machine {
private:
    Ressource ressourceExtraite;   // ressource naturelle infinie

public:
    Extracteur(std::string id, Case* pos, float conso, Recette recette,
               ReseauEnergie* reseau, Ressource ressourceExtraite);
    ~Extracteur() override;

    Ressource getTypeSortie() const override;
    std::string getEtat() const override;

    bool peutProd() const override;   // doit être sur le bon gisement
    void consomme() override;         // rien à retirer
    void produit() override;          // +1 ressource
};


//==============================================================

class Four : public Machine {
private:
    std::atomic<int> temperature;               // en % de la température de cuisson

    static constexpr int TEMPERATURE_CUISSON = 100;
    static constexpr int CHAUFFE_PAR_ETAPE = 20;    // 5 étapes (0,5 s) pour préchauffer
    static constexpr int REFROIDISSEMENT = 5;       // perte par étape quand il ne cuit rien

protected:
    void etapeProduction() override;

public:
    Four(std::string id, Case* pos, float conso, Recette recette, ReseauEnergie* reseau);
    ~Four() override;

    int getTemperature() const;
    std::string getEtat() const override;
};


//==============================================================

class Presse : public Machine {
private:
    static constexpr int TAILLE_LOT = 3;   // attend 3 lots d'ingrédients, puis presse tout d'un coup

protected:
    void etapeProduction() override;

public:
    Presse(std::string id, Case* pos, float conso, Recette recette, ReseauEnergie* reseau);
    ~Presse() override;

    std::string getEtat() const override;
};


//==============================================================

class Assembleur : public Machine {
private:
    std::atomic<bool> enCours;          // pièces en place, assemblage commencé
    std::atomic<int> progression;       // nombre d'étapes faites

    static constexpr int NB_ETAPES = 5;     // 5 étapes (0,5 s) par Pokéball

protected:
    void etapeProduction() override;

public:
    Assembleur(std::string id, Case* pos, float conso, Recette recette, ReseauEnergie* reseau);
    ~Assembleur() override;

    std::string getEtat() const override;
};
