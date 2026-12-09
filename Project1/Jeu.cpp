#include <optional>
#include "Jeu.hpp"
#include "Exceptions.hpp"

//==============================================================
//    Jeu                                                [ SFML ]
//==============================================================

namespace {
    // Couleurs des messages du bandeau
    const sf::Color VERT   = sf::Color(120, 220, 120);
    const sf::Color ROUGE  = sf::Color(255, 90, 90);
    const sf::Color ORANGE = sf::Color(255, 170, 60);
    const sf::Color GRIS   = sf::Color(180, 180, 180);

    const std::string AIDE = "Cliquez sur une case, puis appuyez sur une touche pour construire.";
}


Jeu::Jeu()
    : usine(grille, reseau),
      fenetre(Affichage::modeFenetre(), "Simulateur Pokeball"),
      affichage(fenetre) {

    fenetre.setFramerateLimit(60);
    creerGisements();
    afficherMessage(AIDE, GRIS);
}

// Place quelques gisements de fer et de noigrumes sur la carte
void Jeu::creerGisements() {
    auto zone = [this](int x0, int y0, int x1, int y1, Ressource r) {
        for (int x = x0; x <= x1; x++) {
            for (int y = y0; y <= y1; y++) {
                grille.getCase(x, y).setGisement(r);
            }
        }
    };

    zone(2, 2, 5, 4, Ressource::fer);
    zone(2, 22, 5, 25, Ressource::noigrumes);
    zone(40, 5, 43, 7, Ressource::fer);
    zone(38, 20, 41, 23, Ressource::noigrumes);
}


//--------------------------------------------------------------
//    Boucle principale
//--------------------------------------------------------------

void Jeu::lancer() {
    while (fenetre.isOpen()) {

        // 1. Actions du joueur
        traiterEvenements();

        // 2. Simulation : un cycle toutes les DUREE_CYCLE_MS
        if (!ui.enPause && horlogeCycle.getElapsedTime().asMilliseconds() >= DUREE_CYCLE_MS) {
            horlogeCycle.restart();
            usine.avancerCycle();
        }

        // 3. Dessin
        effacerVieuxMessage();
        affichage.dessiner(grille, usine, ui);
    }
}


//--------------------------------------------------------------
//    Événements (souris, clavier, fermeture)
//--------------------------------------------------------------

void Jeu::traiterEvenements() {
    while (const std::optional event = fenetre.pollEvent()) {

        if (event->is<sf::Event::Closed>()) {
            fenetre.close();
        }
        else if (const auto* clic = event->getIf<sf::Event::MouseButtonPressed>()) {
            traiterClic(*clic);
        }
        else if (const auto* touche = event->getIf<sf::Event::KeyPressed>()) {
            traiterTouche(touche->scancode);
        }
    }
}

// Clic gauche : sélectionne la case sous la souris
void Jeu::traiterClic(const sf::Event::MouseButtonPressed& clic) {
    if (clic.button != sf::Mouse::Button::Left) {
        return;
    }

    int x = static_cast<int>(clic.position.x / Affichage::TAILLE_CASE);
    int y = static_cast<int>(clic.position.y / Affichage::TAILLE_CASE);

    if (grille.estDansGrille(x, y)) {
        ui.selX = x;
        ui.selY = y;
    }
}

void Jeu::traiterTouche(sf::Keyboard::Scan touche) {
    using Scan = sf::Keyboard::Scan;

    // Touches qui marchent sans sélection
    if (touche == Scan::Escape) {
        fenetre.close();
        return;
    }
    if (touche == Scan::Space) {
        ui.enPause = !ui.enPause;
        return;
    }

    // Les autres touches agissent sur la case sélectionnée
    if (ui.selX < 0) {
        afficherMessage("Selectionnez d'abord une case (clic gauche).", ORANGE);
        return;
    }

    // Toutes les erreurs de construction arrivent ici sous forme d'exceptions
    try {
        construire(touche);
    }
    catch (const CaseOccupeeException& e) {
        afficherMessage(std::string(e.what()) + " : supprimez d'abord (Suppr).", ROUGE);
    }
    catch (const SimulateurException& e) {   // fonds insuffisants, pas de gisement...
        afficherMessage(e.what(), ROUGE);
    }
    catch (const std::exception& e) {        // ex. std::out_of_range
        afficherMessage(std::string("Erreur : ") + e.what(), ROUGE);
    }
}


//--------------------------------------------------------------
//    Construction
//--------------------------------------------------------------

void Jeu::construire(sf::Keyboard::Scan touche) {
    using Scan = sf::Keyboard::Scan;
    const int x = ui.selX;
    const int y = ui.selY;

    switch (touche) {

    // --- Machines ---
    case Scan::E:
        usine.placerExtracteur(x, y);
        afficherMessage("Extracteur construit.", VERT);
        break;

    case Scan::F:
        usine.placerFour(x, y);
        afficherMessage("Four construit (fer -> demi-capsule, doit prechauffer).", VERT);
        break;

    case Scan::P:
        usine.placerPresse(x, y);
        afficherMessage("Presse construite (noigrumes -> bouton, par lots de 3).", VERT);
        break;

    case Scan::A:
        usine.placerAssembleur(x, y);
        afficherMessage("Assembleur construit (2 demi-capsules + 1 bouton -> Pokeball).", VERT);
        break;

    // --- Stockage et vente ---
    case Scan::C:
        usine.placerStockage(x, y);
        afficherMessage("Conteneur construit.", VERT);
        break;

    case Scan::M:
        usine.placerBoutique(x, y);
        afficherMessage("Boutique construite : elle vend tout ce qu'on lui apporte.", VERT);
        break;

    // --- Énergie ---
    case Scan::S:
        usine.placerSolaire(x, y);
        afficherMessage("Panneau solaire construit.", VERT);
        break;

    case Scan::V:
        usine.placerEolienne(x, y);
        afficherMessage("Eolienne construite.", VERT);
        break;

    case Scan::B:
        usine.placerBatterie(x, y);
        afficherMessage("Batterie construite.", VERT);
        break;

    // --- Convoyeurs ---
    case Scan::Right: poserConvoyeur(Direction::DROITE); break;
    case Scan::Left:  poserConvoyeur(Direction::GAUCHE); break;
    case Scan::Down:  poserConvoyeur(Direction::BAS);    break;
    case Scan::Up:    poserConvoyeur(Direction::HAUT);   break;

    // --- Suppression ---
    case Scan::Delete:
    case Scan::Backspace:
        supprimerSelection();
        break;

    default:
        break;   // touche sans effet
    }
}

// Pose un convoyeur puis avance la sélection dans la même direction :
// on trace un tapis entier en appuyant plusieurs fois sur la flèche.
void Jeu::poserConvoyeur(Direction d) {
    usine.placerConvoyeur(ui.selX, ui.selY, d);
    afficherMessage("Convoyeur construit.", VERT);

    int x = ui.selX;
    int y = ui.selY;
    switch (d) {
    case Direction::DROITE: x++; break;
    case Direction::GAUCHE: x--; break;
    case Direction::BAS:    y++; break;
    case Direction::HAUT:   y--; break;
    }

    if (grille.estDansGrille(x, y)) {
        ui.selX = x;
        ui.selY = y;
    }
}

void Jeu::supprimerSelection() {
    int remboursement = usine.supprimer(ui.selX, ui.selY);

    if (remboursement < 0) {
        afficherMessage("Rien a supprimer ici.", ORANGE);
    }
    else {
        afficherMessage("Element supprime (" + std::to_string(remboursement) + " $ rembourses).", GRIS);
    }
}


//--------------------------------------------------------------
//    Messages
//--------------------------------------------------------------

void Jeu::afficherMessage(const std::string& texte, sf::Color couleur) {
    ui.message = texte;
    ui.couleurMessage = couleur;
    horlogeMessage.restart();
}

// Au bout de quelques secondes, on remet le message d'aide
void Jeu::effacerVieuxMessage() {
    if (ui.message != AIDE && horlogeMessage.getElapsedTime().asMilliseconds() > DUREE_MESSAGE_MS) {
        afficherMessage(AIDE, GRIS);
    }
}
