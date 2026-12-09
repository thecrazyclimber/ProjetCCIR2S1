#pragma once
#include <map>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
#include "Grille.hpp"
#include "Usine.hpp"

//==============================================================
//    Affichage.hpp                                      [ SFML ]
//    Tout le dessin du jeu, en trois zones :
//
//      +---------------------------+-------------+
//      |                           |  PANNEAU    |
//      |          GRILLE           |  prix de    |
//      |        (le jeu)           |  construc-  |
//      |                           |  tion et de |
//      |                           |  revente    |
//      +---------------------------+-------------+
//      |  BANDEAU : infos partie   |  case       |
//      |                           |  cliquée    |
//      +-----------------------------------------+
//
//    L'affichage ne modifie jamais la simulation : il la lit.
//    Les images sont lues dans assets/ ; un élément sans image
//    est dessiné en couleur avec sa lettre.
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
    // --- Dimensions (en pixels) ---
    static constexpr float TAILLE_CASE = 32.f;
    static constexpr float LARGEUR_GRILLE = LARGEUR * TAILLE_CASE;    // zone du jeu
    static constexpr float HAUTEUR_GRILLE = LONGUEUR * TAILLE_CASE;
    static constexpr float LARGEUR_PANNEAU = 300.f;                    // zone de droite
    static constexpr float HAUTEUR_BANDEAU = 175.f;                    // zone du bas

    static sf::VideoMode modeFenetre();
    static sf::FloatRect boutonCarteVierge();   // zone cliquable du bouton (utilisée par Jeu)

private:
    sf::RenderWindow& fenetre;
    sf::Font police;
    bool policeOK;
    std::map<std::string, sf::Texture> textures;   // nom de l'image -> texture chargée

    // Une ligne du panneau de construction
    struct Batiment {
        std::string touche;
        std::string nom;
        int cout;
        std::string image;      // nom de l'image, "" si aucune
        sf::Color couleur;      // utilisée s'il n'y a pas d'image
        std::string lettre;
    };

    // --- Images ---
    void chargerTextures();
    const sf::Texture* chercherTexture(const std::string& nom) const;   // nullptr si absente
    const sf::Texture* textureElement(const ElementGrille* e) const;    // nullptr = pas d'image
    const sf::Texture* textureGisement(const Case& c) const;            // image d'un gisement libre
    static std::string imageRessource(Ressource r);                     // "" si pas d'image
    void dessinerImage(const sf::Texture& texture, float x, float y, float taille);

    // --- Couleurs, symboles, noms ---
    static sf::Color couleurRessource(Ressource r);
    static sf::Color couleurSol(const Case& c);      // case sans élément (vide ou gisement)
    static sf::Color couleurCase(const Case& c);
    static std::string lettreElement(const ElementGrille* e);
    static std::string nomElement(const ElementGrille* e);
    static std::string texteRecette(const Recette& r);

    // --- Zone 1 : la grille ---
    void dessinerGrille(const Grille& grille);
    void dessinerRessource(Ressource r, float x, float y, float taille);   // image ou pastille
    void dessinerSelection(int x, int y);

    // --- Zone 2 : le panneau de droite ---
    void dessinerPanneau(const Usine& usine);
    void dessinerIcone(const Batiment& b, float x, float y, float taille);
    void dessinerBouton();

    // --- Zone 3 : le bandeau du bas ---
    void dessinerBandeau(const Grille& grille, const Usine& usine, const EtatInterface& ui);
    std::vector<std::string> detailsCase(const Case& c) const;

    // --- Outils ---
    void dessinerFond(float x, float y, float largeur, float hauteur);
    void ecrire(const std::string& texte, float x, float y, sf::Color couleur, unsigned taille = 14);

public:
    explicit Affichage(sf::RenderWindow& fenetre);

    void dessiner(const Grille& grille, const Usine& usine, const EtatInterface& ui);
};
