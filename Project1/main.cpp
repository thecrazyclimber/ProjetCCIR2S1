#include <iostream>
#include "Jeu.hpp"

//==============================================================
//    main.cpp
//    Point d'entrée : crée la partie et la lance.
//    Toute la logique est dans Usine, tout le SFML dans Jeu
//    et Affichage.
//==============================================================

int main() {
    try {
        Jeu jeu;
        jeu.lancer();
    }
    catch (const std::exception& e) {
        // Dernier filet de sécurité : une erreur que personne n'a traitée
        std::cerr << "Erreur fatale : " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
