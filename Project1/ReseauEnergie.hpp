#pragma once
#include <mutex>

class ReseauEnergie {
private:
    float productionDisponible;
    float consommationActuelle;
    mutable std::mutex mtx;   // le réseau est utilisé par plusieurs threads (une machine = un thread)

public:
    ReseauEnergie();

    void ajouterProduction(float quantite);
    bool consommer(float quantite);
    void reinitialiserCycle();

    float getProductionDisponible() const;
    float getConsommationActuelle() const;
};
