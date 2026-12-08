#include <iostream>
#include <sstream>
#include <iomanip>
#include <string>
#include <optional>
#include <SFML/Graphics.hpp>
#include "Grille.hpp"
#include "ReseauEnergie.hpp"
#include "Usine.hpp"
#include "Exceptions.hpp"

using namespace std;

//========================================
//    Paramètres d'affichage
//========================================

const float TAILLE_CASE = 28.f;          // taille d'une case en pixels
const float HAUTEUR_PANNEAU = 150.f;     // bandeau d'informations sous la grille
const int   DUREE_CYCLE_MS = 100;        // un cycle de simulation toutes les 100 ms
const int   DUREE_MESSAGE_MS = 4000;     // durée d'affichage d'un message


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

sf::Color couleurGisement(Ressource r) {
    return (r == Ressource::fer) ? sf::Color(110, 75, 40)     // fer : marron
        : sf::Color(30, 90, 40);     // noigrumes : vert foncé
}

sf::Color couleurCase(const Case& c) {
    switch (c.getTypeElem()) {
    case Elem::MACHINE:    return sf::Color(200, 60, 60);    // rouge
    case Elem::GENERATEUR: return sf::Color(240, 200, 40);   // jaune
    case Elem::CONVOYEUR:  return sf::Color(110, 110, 110);  // gris
    case Elem::CONTENEUR:  return sf::Color(60, 120, 200);   // bleu
    default:
        return c.aGisement() ? couleurGisement(c.getGisement())
            : sf::Color(35, 35, 35);       // vide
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

string nomDirection(Direction d) {
    switch (d) {
    case Direction::DROITE: return "droite";
    case Direction::GAUCHE: return "gauche";
    case Direction::BAS:    return "bas";
    default:                return "haut";
    }
}

// Lettre affichée sur un élément (la même que la touche qui le pose)
string lettreElement(const ElementGrille* e) {
    if (auto* conv = dynamic_cast<const Convoyeur*>(e)) {
        switch (conv->getDirection()) {
        case Direction::DROITE: return ">";
        case Direction::GAUCHE: return "<";
        case Direction::BAS:    return "v";
        default:                return "^";
        }
    }
    if (dynamic_cast<const Extracteur*>(e)) return "E";
    if (dynamic_cast<const Assembleur*>(e)) return "A";
    if (auto* m = dynamic_cast<const Machine*>(e)) {
        return (m->getId().rfind("PRESSE", 0) == 0) ? "P" : "F";
    }
    if (dynamic_cast<const Solaire*>(e))  return "S";
    if (dynamic_cast<const Eolienne*>(e)) return "V";
    if (dynamic_cast<const Batterie*>(e)) return "B";
    if (dynamic_cast<const Stockage*>(e)) return "C";
    return "?";
}

// Texte décrivant le contenu d'une case (mis à jour à chaque image)
string decrireCase(const Grille& grille, int x, int y) {
    const Case& c = grille.getCase(x, y);
    string s = "Case (" + to_string(x) + ", " + to_string(y) + ")";
    if (c.aGisement()) s += " | gisement : " + nomRessource(c.getGisement());

    const ElementGrille* e = c.getOccupant();
    if (e == nullptr) return s + " | vide";

    if (auto* m = dynamic_cast<const Machine*>(e)) {
        s += " | " + m->getId() + " | entree :";
        bool vide = true;
        for (Ressource r : { Ressource::fer, Ressource::noigrumes, Ressource::demi_capsule, Ressource::bouton }) {
            int q = m->getStockEntree(r);
            if (q > 0) { s += " " + to_string(q) + " " + nomRessource(r); vide = false; }
        }
        if (vide) s += " rien";
        s += " | sortie : " + to_string(m->getStockSortie()) + " " + nomRessource(m->getTypeSortie());
    }
    else if (auto* st = dynamic_cast<const Stockage*>(e)) {
        s += " | Conteneur : " + to_string(st->getStockage()) + " / " + to_string(st->getTaille())
            + " " + nomRessource(st->getTypeRessource());
    }
    else if (auto* conv = dynamic_cast<const Convoyeur*>(e)) {
        s += " | Convoyeur vers la " + nomDirection(conv->getDirection())
            + " | transporte : " + (conv->estOccupe() ? nomRessource(conv->getRessourceEnTransit()) : "rien");
    }
    else if (auto* g = dynamic_cast<const Generateur*>(e)) {
        ostringstream os;
        os << fixed << setprecision(1) << g->calculerProduction();
        s += " | " + g->getId() + " | produit " + os.str() + " energie/cycle";
    }
    return s;
}

// Place quelques gisements de fer et de noigrumes sur la carte
void creerGisements(Grille& grille) {
    auto zone = [&grille](int x0, int y0, int x1, int y1, Ressource r) {
        for (int x = x0; x <= x1; x++)
            for (int y = y0; y <= y1; y++)
                grille.getCase(x, y).setGisement(r);
        };
    zone(2, 2, 5, 4, Ressource::fer);
    zone(2, 22, 5, 25, Ressource::noigrumes);
    zone(40, 5, 43, 7, Ressource::fer);
    zone(38, 20, 41, 23, Ressource::noigrumes);
}


//========================================
//    Programme principal
//========================================
// Le joueur construit lui-même sa chaîne :
//   clic gauche = choisir une case, puis une touche pour y poser un élément.

int main() {
    Grille grille;
    ReseauEnergie reseau;
    creerGisements(grille);

    Usine usine(grille, reseau);

    // ---------- Fenêtre ----------
    const unsigned largeurFenetre = static_cast<unsigned>(LARGEUR * TAILLE_CASE);
    const unsigned hauteurFenetre = static_cast<unsigned>(LONGUEUR * TAILLE_CASE + HAUTEUR_PANNEAU);
    sf::RenderWindow window(sf::VideoMode({ largeurFenetre, hauteurFenetre }), "Simulateur Pokeball");
    window.setFramerateLimit(60);

    // Police (Windows, sinon Linux) ; si aucune n'est trouvée, on n'affiche pas le texte
    sf::Font police;
    bool policeOK = police.openFromFile("C:/Windows/Fonts/arial.ttf")
        || police.openFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");

    sf::Clock horloge;          // temps écoulé depuis le dernier cycle
    sf::Clock horlogeMessage;   // temps écoulé depuis le dernier message
    bool enPause = false;
    int selX = -1, selY = -1;   // case sélectionnée (-1 = aucune)
    string message = "Cliquez sur une case, puis appuyez sur une touche pour construire.";
    sf::Color couleurMessage = sf::Color(180, 180, 180);

    auto afficherMessage = [&](const string& texte, sf::Color couleur) {
        message = texte;
        couleurMessage = couleur;
        horlogeMessage.restart();
        };

    // ---------- Boucle principale ----------
    while (window.isOpen()) {

        // 1. Événements
        while (const optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
            else if (const auto* clic = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (clic->button == sf::Mouse::Button::Left) {
                    int x = static_cast<int>(clic->position.x / TAILLE_CASE);
                    int y = static_cast<int>(clic->position.y / TAILLE_CASE);
                    if (x >= 0 && x < LARGEUR && y >= 0 && y < LONGUEUR) {
                        selX = x;
                        selY = y;
                    }
                }
            }
            else if (const auto* touche = event->getIf<sf::Event::KeyPressed>()) {
                using Scan = sf::Keyboard::Scan;
                Scan k = touche->scancode;

                if (k == Scan::Escape) { window.close(); continue; }
                if (k == Scan::Space) { enPause = !enPause; continue; }
                if (selX < 0) {
                    afficherMessage("Selectionnez d'abord une case (clic gauche).", sf::Color(255, 170, 60));
                    continue;
                }

                // Toutes les erreurs de construction passent par des exceptions
                try {
                    string pose;
                    switch (k) {
                    case Scan::E: usine.placerExtracteur(selX, selY); pose = "Extracteur"; break;
                    case Scan::F: usine.placerFour(selX, selY);       pose = "Four (fer -> demi-capsule)"; break;
                    case Scan::P: usine.placerPresse(selX, selY);     pose = "Presse (noigrumes -> bouton)"; break;
                    case Scan::A: usine.placerAssembleur(selX, selY); pose = "Assembleur (2 demi-capsules + 1 bouton -> pokeball)"; break;
                    case Scan::C: usine.placerStockage(selX, selY);   pose = "Conteneur"; break;
                    case Scan::S: usine.placerSolaire(selX, selY);    pose = "Panneau solaire"; break;
                    case Scan::V: usine.placerEolienne(selX, selY);   pose = "Eolienne"; break;
                    case Scan::B: usine.placerBatterie(selX, selY);   pose = "Batterie"; break;

                        // Flèches : convoyeur dans cette direction, puis la sélection avance
                        // (on peut tracer un tapis entier en appuyant plusieurs fois)
                    case Scan::Right: usine.placerConvoyeur(selX, selY, Direction::DROITE); pose = "Convoyeur"; if (selX + 1 < LARGEUR) selX++; break;
                    case Scan::Left:  usine.placerConvoyeur(selX, selY, Direction::GAUCHE); pose = "Convoyeur"; if (selX > 0) selX--; break;
                    case Scan::Down:  usine.placerConvoyeur(selX, selY, Direction::BAS);    pose = "Convoyeur"; if (selY + 1 < LONGUEUR) selY++; break;
                    case Scan::Up:    usine.placerConvoyeur(selX, selY, Direction::HAUT);   pose = "Convoyeur"; if (selY > 0) selY--; break;

                    case Scan::Delete:
                    case Scan::Backspace:
                        if (usine.supprimer(selX, selY)) afficherMessage("Element supprime.", sf::Color(180, 180, 180));
                        else afficherMessage("Rien a supprimer ici.", sf::Color(255, 170, 60));
                        break;
                    default:
                        break;
                    }
                    if (!pose.empty()) afficherMessage(pose + " construit.", sf::Color(120, 220, 120));
                }
                catch (const CaseOccupeeException& e) {
                    afficherMessage(string(e.what()) + " : supprimez d'abord (Suppr).", sf::Color(255, 90, 90));
                }
                catch (const SimulateurException& e) {          // RecetteInvalide, ProductionImpossible...
                    afficherMessage(e.what(), sf::Color(255, 90, 90));
                }
                catch (const exception& e) {                     // ex. std::out_of_range
                    afficherMessage(string("Erreur : ") + e.what(), sf::Color(255, 90, 90));
                }
            }
        }

        // 2. Simulation : un cycle toutes les DUREE_CYCLE_MS
        if (!enPause && horloge.getElapsedTime().asMilliseconds() >= DUREE_CYCLE_MS) {
            horloge.restart();
            usine.avancerCycle();
        }

        // 3. Dessin de la grille
        window.clear(sf::Color(15, 15, 15));
        sf::RectangleShape carre({ TAILLE_CASE - 1.f, TAILLE_CASE - 1.f });   // -1 : ligne de séparation
        sf::CircleShape colis(TAILLE_CASE / 5.f);

        for (int x = 0; x < LARGEUR; x++) {
            for (int y = 0; y < LONGUEUR; y++) {
                const Case& c = grille.getCase(x, y);
                const float px = x * TAILLE_CASE, py = y * TAILLE_CASE;
                carre.setPosition({ px, py });
                carre.setFillColor(couleurCase(c));
                window.draw(carre);

                const ElementGrille* e = c.getOccupant();
                if (e == nullptr) continue;

                if (policeOK) {
                    sf::Text lettre(police, lettreElement(e), 14);
                    lettre.setFillColor(sf::Color::Black);
                    lettre.setPosition({ px + 8.f, py + 4.f });
                    window.draw(lettre);
                }
                // Ressource en cours de transport sur un convoyeur
                if (auto* conv = dynamic_cast<const Convoyeur*>(e)) {
                    if (conv->estOccupe()) {
                        colis.setPosition({ px + TAILLE_CASE * 0.55f, py + TAILLE_CASE * 0.55f });
                        colis.setFillColor(couleurRessource(conv->getRessourceEnTransit()));
                        window.draw(colis);
                    }
                }
            }
        }

        // Case sélectionnée : contour jaune
        if (selX >= 0) {
            sf::RectangleShape cadre({ TAILLE_CASE - 3.f, TAILLE_CASE - 3.f });
            cadre.setPosition({ selX * TAILLE_CASE + 1.f, selY * TAILLE_CASE + 1.f });
            cadre.setFillColor(sf::Color::Transparent);
            cadre.setOutlineColor(sf::Color(255, 230, 0));
            cadre.setOutlineThickness(2.f);
            window.draw(cadre);
        }

        // 4. Bandeau d'informations
        if (policeOK) {
            const float y0 = LONGUEUR * TAILLE_CASE + 8.f;

            ostringstream ligne1;
            ligne1 << fixed << setprecision(1)
                << "Cycle " << usine.getCycle() << (enPause ? "  [PAUSE]" : "")
                << "   |   Energie : " << reseau.getConsommationActuelle()
                << " / " << reseau.getProductionDisponible()
                << "   |   En stock : " << usine.totalEnStock(Ressource::pokeball) << " pokeballs, "
                << usine.totalEnStock(Ressource::demi_capsule) << " demi-capsules, "
                << usine.totalEnStock(Ressource::bouton) << " boutons"
                << "   |   " << usine.getNbElements() << " elements";

            string ligne2 = (selX >= 0) ? decrireCase(grille, selX, selY)
                : "Aucune case selectionnee";

            string aide1 = "E extracteur (sur gisement)   F four   P presse   A assembleur   C conteneur   "
                "S solaire   V eolienne   B batterie";
            string aide2 = "Fleches : convoyeur   Suppr : supprimer   Espace : pause   Echap : quitter";

            if (horlogeMessage.getElapsedTime().asMilliseconds() > DUREE_MESSAGE_MS
                && couleurMessage != sf::Color(180, 180, 180)) {
                message.clear();
            }

            const pair<string, sf::Color> lignes[] = {
                { ligne1.str(), sf::Color::White },
                { ligne2, sf::Color(255, 230, 120) },
                { message, couleurMessage },
                { aide1, sf::Color(150, 150, 150) },
                { aide2, sf::Color(150, 150, 150) },
            };
            float y = y0;
            for (const auto& [texte, couleur] : lignes) {
                sf::Text t(police, texte, 14);
                t.setFillColor(couleur);
                t.setPosition({ 8.f, y });
                window.draw(t);
                y += 27.f;
            }
        }

        window.display();
    }

    // ---------- Fin ----------
    // Le destructeur de Usine arrête tous les threads des machines.
    cout << "Pokeballs en stock : " << usine.totalEnStock(Ressource::pokeball) << endl;
    return 0;
}
