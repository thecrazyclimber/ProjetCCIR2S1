#include <optional>
#include <cmath>
#include "Jeu.hpp"
#include "Exceptions.hpp"

//==============================================================
//    Jeu                                                [ SFML ]
//==============================================================

namespace {
    // Couleurs des messages du bandeau
    const sf::Color VERT = sf::Color(120, 220, 120);
    const sf::Color ROUGE = sf::Color(255, 90, 90);
    const sf::Color ORANGE = sf::Color(255, 170, 60);
    const sf::Color GRIS = sf::Color(180, 180, 180);

    const std::string AIDE = "Cliquez sur une case, puis appuyez sur une touche pour construire.";
}


Jeu::Jeu()
    : usine(grille, reseau),
    fenetre(Affichage::modeFenetre(), "Simulateur Pokeball"),
    affichage(fenetre) {

    fenetre.setFramerateLimit(60);
    creerGisements();
    construireChaineDeDepart();
    afficherMessage("Une chaine de depart est deja construite : observez-la, puis agrandissez-la !", GRIS);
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

    // Attention : tous les x doivent rester < LARGEUR et tous les y < LONGUEUR (Grille.hpp)
    zone(2, 2, 5, 4, Ressource::fer);
    zone(2, 15, 5, 18, Ressource::noigrumes);
    zone(26, 3, 29, 5, Ressource::fer);
    zone(24, 14, 27, 17, Ressource::noigrumes);
}

// Une chaîne complète et fonctionnelle, du gisement à la boutique :
//
//   fer       : Extracteur > Four (fer -> bouton) > Conteneur > Assembleur
//   noigrumes : Extracteur > Presse (noigrumes -> demi-capsule) > tapis qui monte > Assembleur
//   sortie    : Assembleur > 2 convoyeurs > Conteneur > Boutique
//   énergie   : 2 batteries, 1 éolienne, 1 panneau solaire (en haut)
//
// Elle est construite normalement (même règles qu'un joueur), puis remboursée.
void Jeu::construireChaineDeDepart() {
    const int argentAvant = usine.getArgent();

    // Énergie
    usine.placerBatterie(8, 0);
    usine.placerBatterie(9, 0);
    usine.placerEolienne(10, 0);
    usine.placerSolaire(11, 0);

    // Ligne du fer (gisement en haut à gauche)
    usine.placerExtracteur(5, 3);
    usine.placerConvoyeur(6, 3, Direction::DROITE);
    usine.placerFour(7, 3);
    usine.placerStockage(8, 3);          // récupère les boutons du four, les donne à l'assembleur
    usine.placerAssembleur(9, 3);

    // Ligne des noigrumes (gisement en bas à gauche)
    usine.placerExtracteur(5, 16);
    usine.placerConvoyeur(6, 16, Direction::DROITE);
    usine.placerPresse(7, 16);
    usine.placerConvoyeur(8, 16, Direction::DROITE);
    for (int y = 16; y >= 4; y--) {      // le tapis remonte jusqu'à l'assembleur
        usine.placerConvoyeur(9, y, Direction::HAUT);
    }

    // Sortie vers la boutique
    usine.placerConvoyeur(10, 3, Direction::DROITE);
    usine.placerConvoyeur(11, 3, Direction::DROITE);
    usine.placerStockage(12, 3);
    usine.placerBoutique(13, 3);

    // La chaîne de départ est offerte
    usine.crediter(argentAvant - usine.getArgent());
}

void Jeu::carteVierge() {
    usine.reinitialiser();
    ui.selX = -1;
    ui.selY = -1;
    afficherMessage("Carte vierge : a vous de construire votre usine !", GRIS);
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
        else if (const auto* redim = event->getIf<sf::Event::Resized>()) {
            adapterVue(redim->size);
        }
        else if (const auto* clic = event->getIf<sf::Event::MouseButtonPressed>()) {
            traiterClic(*clic);
        }
        else if (const auto* touche = event->getIf<sf::Event::KeyPressed>()) {
            traiterTouche(touche->scancode);
        }
    }
}

// Fenêtre redimensionnée ou plein écran : le jeu garde toujours la même
// taille "logique" et ses proportions. Il est agrandi autant que possible,
// et des bandes de couleur de fond comblent le reste (comme un film en 16/9).
void Jeu::adapterVue(sf::Vector2u tailleFenetre) {
    const float largeurJeu = Affichage::LARGEUR_GRILLE + Affichage::LARGEUR_PANNEAU;
    const float hauteurJeu = Affichage::HAUTEUR_GRILLE + Affichage::HAUTEUR_BANDEAU;

    const float rapportFenetre = static_cast<float>(tailleFenetre.x) / tailleFenetre.y;
    const float rapportJeu = largeurJeu / hauteurJeu;

    // Partie de la fenêtre (entre 0 et 1) où l'on dessine le jeu
    sf::FloatRect zone({ 0.f, 0.f }, { 1.f, 1.f });
    if (rapportFenetre > rapportJeu) {
        // fenêtre trop large : bandes à gauche et à droite
        zone.size.x = rapportJeu / rapportFenetre;
        zone.position.x = (1.f - zone.size.x) / 2.f;
    }
    else {
        // fenêtre trop haute : bandes en haut et en bas
        zone.size.y = rapportFenetre / rapportJeu;
        zone.position.y = (1.f - zone.size.y) / 2.f;
    }

    sf::View vue(sf::FloatRect({ 0.f, 0.f }, { largeurJeu, hauteurJeu }));
    vue.setViewport(zone);
    fenetre.setView(vue);
}

// Clic gauche : sur le bouton "Carte vierge", ou sur une case de la grille
void Jeu::traiterClic(const sf::Event::MouseButtonPressed& clic) {
    if (clic.button != sf::Mouse::Button::Left) {
        return;
    }

    // Pixels de l'écran -> coordonnées du jeu (tient compte de l'agrandissement)
    sf::Vector2f souris = fenetre.mapPixelToCoords(clic.position);
    if (Affichage::boutonCarteVierge().contains(souris)) {
        carteVierge();
        return;
    }

    // floor et non un simple cast : un clic dans la bande noire à gauche
    // donne x = -1 (hors grille) au lieu de 0
    int x = static_cast<int>(std::floor(souris.x / Affichage::TAILLE_CASE));
    int y = static_cast<int>(std::floor(souris.y / Affichage::TAILLE_CASE));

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
    if (touche == Scan::R) {
        carteVierge();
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
        afficherMessage("Four construit (fer -> bouton, doit prechauffer).", VERT);
        break;

    case Scan::P:
        usine.placerPresse(x, y);
        afficherMessage("Presse construite (noigrumes -> demi-capsule, par lots de 3).", VERT);
        break;

    case Scan::Q:
        usine.placerAssembleur(x, y);
        afficherMessage("Assembleur construit (2 demi-capsules + 1 bouton -> Pokeball).", VERT);
        break;

        // --- Stockage et vente ---
    case Scan::C:
        usine.placerStockage(x, y);
        afficherMessage("Conteneur construit.", VERT);
        break;

    case Scan::Semicolon:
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