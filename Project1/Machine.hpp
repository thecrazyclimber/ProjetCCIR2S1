#pragma once
#include <string>
#include <map>
#include <atomic>
#include <thread>
#include <mutex>
#include "Case.hpp"
#include "Recette.hpp"
#include "ReseauEnergie.hpp"

class Machine : public ElementGrille {
protected:
    std::string id;
    Case* pos;
    float conso;
    Recette recette;
    ReseauEnergie* reseau;
    std::atomic<bool> actif;
    std::thread worker;

    std::map<Ressource, int> stockEntree;   // ingrédients reçus (une quantité par ressource)
    int stockSortie;                         // produits finis en attente d'être évacués
    mutable std::mutex mtx;                  // protège les stocks (thread de la machine + convoyeurs)

    static const int CAPACITE_MAX = 10;      // capacité de chaque stock interne

public:
    Machine(std::string id, Case* pos, float conso, Recette recette, ReseauEnergie* reseau);
    ~Machine() override;

    Elem getTypeElem() const override;
    const std::string& getId() const;
    Case* getPos() const;
    int getStockSortie() const;
    int getStockEntree(Ressource res) const;

    virtual Ressource getTypeSortie() const;   // ressource produite

    // Échanges avec les convoyeurs
    bool recevoir(Ressource res, int quantite);   // dépose un ingrédient dans la machine
    bool prelever(Ressource& res);                // retire 1 produit fini

    virtual bool peutProd() const;
    virtual void consomme();
    virtual void produit(); // Peut lever ProductionImpossibleException
    virtual void boucleProduction();

    void demarrer();
    void arreter();
};

class Extracteur : public Machine {
private:
    Ressource ressourceExtraite; // Ressource naturelle infinie

public:
    Extracteur(std::string id, Case* pos, float conso, Recette recette,
        ReseauEnergie* reseau, Ressource ressourceExtraite);
    ~Extracteur() override { arreter(); }   // arrête le thread avant de détruire la partie Extracteur

    Ressource getTypeSortie() const override;
    bool peutProd() const override;
    void consomme() override;
    void produit() override;
};

class Four : public Machine {
public:
    Four(std::string id, Case* pos, float conso, Recette recette, ReseauEnergie* reseau);
    ~Four() override { arreter(); }
    void produit() override;
};

class Assembleur : public Machine {
public:
    Assembleur(std::string id, Case* pos, float conso, Recette recette, ReseauEnergie* reseau);
    ~Assembleur() override { arreter(); }
    void produit() override;
};
