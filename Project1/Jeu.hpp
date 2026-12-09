#pragma once
#include <string>
#include <SFML/Graphics.hpp>
#include "Grille.hpp"
#include "ReseauEnergie.hpp"
#include "Usine.hpp"
#include "Affichage.hpp"

//==============================================================
//    Jeu.hpp                                            [ SFML ]
//    La partie : la fenêtre, la boucle principale, la souris et
//    le clavier. Transforme les actions du joueur en appels à
//    l'Usine et affiche les erreurs (exceptions) dans le bandeau.
//==============================================================

class Jeu {
private:
    // L'ordre compte : l'usine est détruite AVANT la grille
    // (elle arrête les threads et libère les cases).
    Grille grille;
    ReseauEnergie reseau;
    Usine usine;

    sf::RenderWindow fenetre;
    Affichage affichage;
    EtatInterface ui;

    sf::Clock horlogeCycle;     // temps depuis le dernier cycle de simulation
    sf::Clock horlogeMessage;   // temps depuis le dernier message

    static constexpr int DUREE_CYCLE_MS = 100;     // un cycle toutes les 100 ms
    static constexpr int DUREE_MESSAGE_MS = 4000;  // un message reste 4 s

    void creerGisements();
    void construireChaineDeDepart();   // une chaîne complète, offerte au lancement
    void carteVierge();                // bouton "Carte vierge" ou touche R

    // --- Actions du joueur ---
    void traiterEvenements();
    void adapterVue(sf::Vector2u tailleFenetre);   // garde les proportions quand on redimensionne
    void traiterClic(const sf::Event::MouseButtonPressed& clic);   // grille ou bouton
    void traiterTouche(sf::Keyboard::Scan touche);
    void construire(sf::Keyboard::Scan touche);    // peut lever une exception
    void poserConvoyeur(Direction d);
    void supprimerSelection();

    void afficherMessage(const std::string& texte, sf::Color couleur);
    void effacerVieuxMessage();

public:
    Jeu();
    void lancer();   // boucle principale, jusqu'à la fermeture de la fenêtre
};