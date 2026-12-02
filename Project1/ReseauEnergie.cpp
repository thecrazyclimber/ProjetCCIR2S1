#include "ReseauEnergie.hpp"

//========================================
//    ReseauEnergie
//========================================
// Chaque cycle : les générateurs ajoutent leur production,
// puis les machines consomment tant qu'il reste de l'énergie.
// reinitialiserCycle() remet tout à zéro pour le cycle suivant.

ReseauEnergie::ReseauEnergie()
    : productionDisponible(0.0f), consommationActuelle(0.0f) {}

void ReseauEnergie::ajouterProduction(float quantite) {
    std::lock_guard<std::mutex> verrou(mtx);
    if (quantite > 0.0f) {
        productionDisponible += quantite;
    }
}

bool ReseauEnergie::consommer(float quantite) {
    std::lock_guard<std::mutex> verrou(mtx);
    if (consommationActuelle + quantite > productionDisponible) {
        return false;   // pas assez d'énergie ce cycle-ci
    }
    consommationActuelle += quantite;
    return true;
}

void ReseauEnergie::reinitialiserCycle() {
    std::lock_guard<std::mutex> verrou(mtx);
    productionDisponible = 0.0f;
    consommationActuelle = 0.0f;
}

float ReseauEnergie::getProductionDisponible() const {
    std::lock_guard<std::mutex> verrou(mtx);
    return productionDisponible;
}

float ReseauEnergie::getConsommationActuelle() const {
    std::lock_guard<std::mutex> verrou(mtx);
    return consommationActuelle;
}
