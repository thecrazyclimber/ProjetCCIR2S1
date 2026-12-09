#pragma once
#include <string>
#include <SFML/Graphics.hpp>
#include "Grille.hpp"
#include "Usine.hpp"

//==============================================================
//    Affichage.hpp                                      [ SFML ]
//    Tout le dessin du jeu : la grille, la case sélectionnée
//    et le bandeau d'informations.
//    L'affichage ne modifie jamais la simulation : il la lit.
//==============================================================


// Ce que le jeu demande d'afficher en plus de la simulation
struct EtatInterface {
    int selX = -1;                   // case sélectionnée (-1 = aucune)
    int selY = -1;
    bool enPause = false;
    std::string message;             // dernier message (succès ou erreur)
    sf::Color couleurMessage = sf::Color::White;
};


class Affichage {
public:
    static constexpr float TAILLE_CASE = 28.f;        // taille d'une case en pixels
    static constexpr float HAUTEUR_BANDEAU = 195.f;   // zone de texte sous la grille

    static sf::VideoMode modeFenetre();                // taille de la fenêtre à ouvrir

private:
    sf::RenderWindow& fenetre;
    sf::Font police;
    bool policeOK;

    // --- Couleurs et symboles ---
    static sf::Color couleurRessource(Ressource r);
    static sf::Color couleurCase(const Case& c);
    static std::string lettreElement(const ElementGrille* e);

    // --- Morceaux du dessin ---
    void dessinerGrille(const Grille& grille);
    void dessinerSelection(int x, int y);
    void dessinerBandeau(const Grille& grille, const Usine& usine, const EtatInterface& ui);
    void ecrire(const std::string& texte, float x, float y, sf::Color couleur, unsigned taille = 14);

    std::string decrireCase(const Case& c) const;

public:
    explicit Affichage(sf::RenderWindow& fenetre);

    void dessiner(const Grille& grille, const Usine& usine, const EtatInterface& ui);
};
