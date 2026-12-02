#include <iostream>
#include <sstream>
#include <iomanip>
#include <string>
#include <SFML/Graphics.hpp>
#include "Grille.hpp"
#include "ReseauEnergie.hpp"
#include "Recette.hpp"
#include "Machine.hpp"
#include "Generateur.hpp"
#include "Convoyeur.hpp"
#include "Stokage.hpp"

using namespace std;

//========================================
//    Paramètres d'affichage
//========================================

const float TAILLE_CASE = 30.f;          // taille d'une case en pixels
const float HAUTEUR_PANNEAU = 70.f;      // bandeau d'informations sous la grille
const int   DUREE_CYCLE_MS = 100;        // un cycle de simulation toutes les 100 ms


//========================================
//    Fonctions d'aide à l'affichage
//========================================

sf::Color couleurRessource(Ressource r) {
    switch (r) {
    case Ressource::fer:          return sf::Color(170, 170, 190);
    case Ressource::noigrumes:    return sf::Color(60, 160, 60);
    case Ressource::demi_capsule: return sf::Color(230, 60, 60);
    case Ressource::bouton:       return sf::Color(250, 250, 250);
    case Ressource::pokeball:     return sf::Color(255, 120, 120);
    default:                      return sf::Color::Transparent;
    }
}

sf::Color couleurCase(const Case& c) {
    switch (c.getTypeElem()) {
    case Elem::MACHINE:    return sf::Color(200, 60, 60);    // rouge
    case Elem::GENERATEUR: return sf::Color(240, 200, 40);   // jaune
    case Elem::CONVOYEUR:  return sf::Color(110, 110, 110);  // gris
    case Elem::CONTENEUR:  return sf::Color(60, 120, 200);   // bleu
    default:
        return c.aGisement() ? sf::Color(110, 75, 40)        // gisement : marron
            : sf::Color(35, 35, 35);        // vide
    }
}

string nomElem(Elem e) {
    switch (e) {
    case Elem::MACHINE:    return "Machine";
    case Elem::GENERATEUR: return "Generateur";
    case Elem::CONVOYEUR:  return "Convoyeur";
    case Elem::CONTENEUR:  return "Stockage";
    case Elem::RESS_NAT:   return "Ressource naturelle";
    default:               return "Vide";
    }
}

string nomRessource(Ressource r) {
    switch (r) {
    case Ressource::fer:          return "fer";
    case Ressource::noigrumes:    return "noigrumes";
    case Ressource::demi_capsule: return "demi-capsule";
    case Ressource::bouton:       return "bouton";
    case Ressource::pokeball:     return "pokeball";
    default:                      return "aucune";
    }
}

void dessinerGrille(sf::RenderWindow& window, const Grille& grille) {
    sf::RectangleShape carre({ TAILLE_CASE - 1.f, TAILLE_CASE - 1.f });   // -1 : ligne de séparation
    sf::CircleShape colis(TAILLE_CASE / 4.f);                            // ressource transportée

    for (int x = 0; x < LARGEUR; x++) {
        for (int y = 0; y < LONGUEUR; y++) {
            const Case& c = grille.getCase(x, y);
            carre.setPosition({ x * TAILLE_CASE, y * TAILLE_CASE });
            carre.setFillColor(couleurCase(c));
            window.draw(carre);

            // Si c'est un convoyeur chargé, on dessine la ressource dessus
            if (auto* conv = dynamic_cast<Convoyeur*>(c.getOccupant())) {
                if (conv->estOccupe()) {
                    colis.setPosition({ x * TAILLE_CASE + TAILLE_CASE / 4.f,
                                        y * TAILLE_CASE + TAILLE_CASE / 4.f });
                    colis.setFillColor(couleurRessource(conv->getRessourceEnTransit()));
                    window.draw(colis);
                }
            }
        }
    }
}


//========================================
//    Programme principal
//========================================
// Chaîne de test : Extracteur (fer) -> Convoyeur -> Four (fer -> demi_capsule) -> Convoyeur -> Stockage
// Commandes : Espace = pause / reprise, clic gauche = infos sur une case, Échap = quitter

int main() {
    Grille grille;
    ReseauEnergie reseau;

    // Gisement de fer en (1, 1)
    grille.getCase(1, 1).setGisement(Ressource::fer);

    // Recettes
    Recette extractionFer("R_FER", "Extraction fer", {}, Ressource::fer, 1, 1.0f);
    Recette fonteCapsule("R_CAPSULE", "Demi-capsule", { { Ressource::fer, 1 } }, Ressource::demi_capsule, 1, 2.0f);

    // Éléments posés sur la grille
    Solaire panneau("SOL_1", &grille.getCase(0, 0), &reseau, 20.0f);
    Extracteur extracteur("EXT_1", &grille.getCase(1, 1), 1.0f, extractionFer, &reseau, Ressource::fer);
    Four four("FOUR_1", &grille.getCase(3, 1), 1.0f, fonteCapsule, &reseau);
    Stockage stock(Ressource::demi_capsule, 50);
    grille.getCase(5, 1).setOccupant(&stock);

    Convoyeur c1(&grille.getCase(2, 1), &grille.getCase(1, 1), &grille.getCase(3, 1), Direction::DROITE);
    Convoyeur c2(&grille.getCase(4, 1), &grille.getCase(3, 1), &grille.getCase(5, 1), Direction::DROITE);

    extracteur.demarrer();
    four.demarrer();

    // ---------- Fenêtre ----------
    const unsigned largeurFenetre = static_cast<unsigned>(LARGEUR * TAILLE_CASE);
    const unsigned hauteurFenetre = static_cast<unsigned>(LONGUEUR * TAILLE_CASE + HAUTEUR_PANNEAU);
    sf::RenderWindow window(sf::VideoMode({ largeurFenetre, hauteurFenetre }), "Simulateur Pokeball");
    window.setFramerateLimit(60);

    // Police pour le texte (police Windows ; si elle manque, on n'affiche simplement pas le texte)
    sf::Font police;
    bool policeOK = police.openFromFile("C:/Windows/Fonts/arial.ttf");

    sf::Clock horloge;          // mesure le temps écoulé depuis le dernier cycle
    bool enPause = false;
    int cycle = 0;
    string infoCase = "Cliquez sur une case pour voir son contenu";

    // ---------- Boucle principale ----------
    while (window.isOpen()) {

        // 1. Événements
        while (const optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
            else if (const auto* touche = event->getIf<sf::Event::KeyPressed>()) {
                if (touche->scancode == sf::Keyboard::Scan::Escape) window.close();
                if (touche->scancode == sf::Keyboard::Scan::Space)  enPause = !enPause;
            }
            else if (const auto* clic = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (clic->button == sf::Mouse::Button::Left) {
                    int x = static_cast<int>(clic->position.x / TAILLE_CASE);
                    int y = static_cast<int>(clic->position.y / TAILLE_CASE);
                    if (x >= 0 && x < LARGEUR && y >= 0 && y < LONGUEUR) {
                        const Case& c = grille.getCase(x, y);
                        infoCase = "Case (" + to_string(x) + ", " + to_string(y) + ") : "
                            + nomElem(c.getTypeElem())
                            + " | gisement : " + nomRessource(c.getGisement());
                    }
                }
            }
        }

        // 2. Simulation : un cycle toutes les DUREE_CYCLE_MS
        if (!enPause && horloge.getElapsedTime().asMilliseconds() >= DUREE_CYCLE_MS) {
            horloge.restart();
            reseau.reinitialiserCycle();
            panneau.produire();
            c1.transferer();
            c2.transferer();
            cycle++;
        }

        // 3. Dessin
        window.clear(sf::Color(15, 15, 15));
        dessinerGrille(window, grille);

        if (policeOK) {
            ostringstream ligne1;
            ligne1 << fixed << setprecision(1)
                << "Cycle " << cycle << (enPause ? "  [PAUSE]" : "")
                << "   |   Energie : " << reseau.getConsommationActuelle()
                << " / " << reseau.getProductionDisponible()
                << "   |   Extracteur : " << extracteur.getStockSortie() << " fer"
                << "   |   Four : " << four.getStockSortie() << " en sortie"
                << "   |   Stockage : " << stock.getStockage() << " / " << stock.getTaille()
                << " demi-capsules";

            sf::Text texte1(police, ligne1.str(), 14);
            texte1.setFillColor(sf::Color::White);
            texte1.setPosition({ 8.f, LONGUEUR * TAILLE_CASE + 10.f });
            window.draw(texte1);

            sf::Text texte2(police, infoCase + "    (Espace : pause, Echap : quitter)", 14);
            texte2.setFillColor(sf::Color(180, 180, 180));
            texte2.setPosition({ 8.f, LONGUEUR * TAILLE_CASE + 38.f });
            window.draw(texte2);
        }

        window.display();
    }

    // ---------- Fin ----------
    extracteur.arreter();
    four.arreter();

    cout << "Demi-capsules stockees : " << stock.getStockage() << endl;
    return 0;
}