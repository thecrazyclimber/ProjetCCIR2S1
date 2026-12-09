#pragma once
#include <mutex>

//==============================================================
//    ReseauEnergie.hpp
//    Bilan d'énergie d'un cycle : les générateurs ajoutent,
//    les machines consomment tant qu'il en reste.
//    Partagé entre plusieurs threads (une machine = un thread),
//    donc protégé par un mutex.
//==============================================================

class ReseauEnergie {
private:
    float productionDisponible;
    float consommationActuelle;
    float productionPrecedente;     // bilan complet du cycle précédent (pour l'affichage)
    float consommationPrecedente;
    mutable std::mutex mtx;

public:
    ReseauEnergie();

    void ajouterProduction(float quantite);
    bool consommer(float quantite);     // false s'il ne reste pas assez d'énergie
    void reinitialiserCycle();

    float getProductionDisponible() const;
    float getConsommationActuelle() const;
    float getProductionPrecedente() const;
    float getConsommationPrecedente() const;
};
