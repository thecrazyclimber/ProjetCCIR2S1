#include <iomanip>
#include <sstream>
#include "Affichage.hpp"

//==============================================================
//    Affichage                                          [ SFML ]
//==============================================================


Affichage::Affichage(sf::RenderWindow& fenetre)
    : fenetre(fenetre), policeOK(false) {

    // Police Windows, sinon Linux ; sans police, le jeu marche mais sans texte
    policeOK = police.openFromFile("C:/Windows/Fonts/arial.ttf")
            || police.openFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
}

sf::VideoMode Affichage::modeFenetre() {
    unsigned largeur = static_cast<unsigned>(LARGEUR * TAILLE_CASE);
    unsigned hauteur = static_cast<unsigned>(LONGUEUR * TAILLE_CASE + HAUTEUR_BANDEAU);
    return sf::VideoMode({ largeur, hauteur });
}


//--------------------------------------------------------------
//    Couleurs et symboles
//--------------------------------------------------------------

sf::Color Affichage::couleurRessource(Ressource r) {
    switch (r) {
    case Ressource::fer:          return sf::Color(170, 170, 190);
    case Ressource::noigrumes:    return sf::Color(60, 160, 60);
    case Ressource::demi_capsule: return sf::Color(230, 60, 60);
    case Ressource::bouton:       return sf::Color(250, 250, 250);
    case Ressource::pokeball:     return sf::Color(255, 120, 120);
    default:                      return sf::Color::Transparent;
    }
}

sf::Color Affichage::couleurCase(const Case& c) {
    switch (c.getTypeElem()) {
    case Elem::MACHINE:    return sf::Color(200, 60, 60);     // rouge
    case Elem::GENERATEUR: return sf::Color(240, 200, 40);    // jaune
    case Elem::CONVOYEUR:  return sf::Color(110, 110, 110);   // gris
    case Elem::CONTENEUR:  return sf::Color(60, 120, 200);    // bleu
    case Elem::BOUTIQUE:   return sf::Color(160, 90, 210);    // violet

    case Elem::RESS_NAT:                                       // gisement libre
        if (c.getGisement() == Ressource::fer) {
            return sf::Color(110, 75, 40);                     // marron
        }
        return sf::Color(30, 90, 40);                          // vert foncé

    default:
        return sf::Color(35, 35, 35);                          // vide
    }
}

// Lettre affichée sur un élément (la même que la touche qui le construit)
std::string Affichage::lettreElement(const ElementGrille* e) {
    if (auto* conv = dynamic_cast<const Convoyeur*>(e)) {
        switch (conv->getDirection()) {
        case Direction::DROITE: return ">";
        case Direction::GAUCHE: return "<";
        case Direction::BAS:    return "v";
        default:                return "^";
        }
    }

    if (dynamic_cast<const Extracteur*>(e)) return "E";
    if (dynamic_cast<const Four*>(e))       return "F";
    if (dynamic_cast<const Presse*>(e))     return "P";
    if (dynamic_cast<const Assembleur*>(e)) return "A";
    if (dynamic_cast<const Solaire*>(e))    return "S";
    if (dynamic_cast<const Eolienne*>(e))   return "V";
    if (dynamic_cast<const Batterie*>(e))   return "B";
    if (dynamic_cast<const Stockage*>(e))   return "C";
    if (dynamic_cast<const Boutique*>(e))   return "M";
    return "?";
}


//--------------------------------------------------------------
//    Dessin
//--------------------------------------------------------------

void Affichage::dessiner(const Grille& grille, const Usine& usine, const EtatInterface& ui) {
    fenetre.clear(sf::Color(15, 15, 15));

    dessinerGrille(grille);

    if (ui.selX >= 0) {
        dessinerSelection(ui.selX, ui.selY);
    }

    if (policeOK) {
        dessinerBandeau(grille, usine, ui);
    }

    fenetre.display();
}

void Affichage::dessinerGrille(const Grille& grille) {
    sf::RectangleShape carre({ TAILLE_CASE - 1.f, TAILLE_CASE - 1.f });   // -1 : ligne de séparation
    sf::CircleShape colis(TAILLE_CASE / 5.f);                            // ressource transportée

    for (int x = 0; x < LARGEUR; x++) {
        for (int y = 0; y < LONGUEUR; y++) {
            const Case& c = grille.getCase(x, y);
            const float px = x * TAILLE_CASE;
            const float py = y * TAILLE_CASE;

            // 1. Le fond de la case
            carre.setPosition({ px, py });
            carre.setFillColor(couleurCase(c));
            fenetre.draw(carre);

            const ElementGrille* e = c.getOccupant();
            if (e == nullptr) {
                continue;
            }

            // 2. La lettre de l'élément
            if (policeOK) {
                ecrire(lettreElement(e), px + 8.f, py + 4.f, sf::Color::Black);
            }

            // 3. La ressource en cours de transport sur un convoyeur
            if (auto* conv = dynamic_cast<const Convoyeur*>(e)) {
                if (conv->estOccupe()) {
                    colis.setPosition({ px + TAILLE_CASE * 0.55f, py + TAILLE_CASE * 0.55f });
                    colis.setFillColor(couleurRessource(conv->getRessourceEnTransit()));
                    fenetre.draw(colis);
                }
            }
        }
    }
}

void Affichage::dessinerSelection(int x, int y) {
    sf::RectangleShape cadre({ TAILLE_CASE - 3.f, TAILLE_CASE - 3.f });

    cadre.setPosition({ x * TAILLE_CASE + 1.f, y * TAILLE_CASE + 1.f });
    cadre.setFillColor(sf::Color::Transparent);
    cadre.setOutlineColor(sf::Color(255, 230, 0));   // contour jaune
    cadre.setOutlineThickness(2.f);

    fenetre.draw(cadre);
}

void Affichage::ecrire(const std::string& texte, float x, float y, sf::Color couleur, unsigned taille) {
    sf::Text t(police, texte, taille);
    t.setFillColor(couleur);
    t.setPosition({ x, y });
    fenetre.draw(t);
}


//--------------------------------------------------------------
//    Bandeau d'informations
//--------------------------------------------------------------

void Affichage::dessinerBandeau(const Grille& grille, const Usine& usine, const EtatInterface& ui) {
    const ReseauEnergie& reseau = usine.getReseau();
    std::ostringstream os;
    os << std::fixed << std::setprecision(1);

    // Ligne 1 : état général
    os << "Cycle " << usine.getCycle()
       << (ui.enPause ? "  [PAUSE]" : "")
       << "   |   Argent : " << usine.getArgent() << " $"
       << "   |   Energie (dernier cycle) : " << reseau.getConsommationPrecedente()
       << " consommee / " << reseau.getProductionPrecedente() << " produite"
       << "   |   " << usine.getNbElements() << " elements";
    std::string ligneEtat = os.str();

    // Ligne 2 : production totale et cadence
    os.str("");
    os << "Production : "
       << usine.totalProduit(Ressource::fer) << " fer   "
       << usine.totalProduit(Ressource::noigrumes) << " noigrumes   "
       << usine.totalProduit(Ressource::demi_capsule) << " demi-capsules   "
       << usine.totalProduit(Ressource::bouton) << " boutons   "
       << usine.totalProduit(Ressource::pokeball) << " Pokeballs"
       << "   |   Cadence : " << usine.cadenceParMinute(Ressource::pokeball) << " Pokeballs / min";
    std::string ligneProduction = os.str();

    // Ligne 3 : ventes
    os.str("");
    os << "Ventes : " << usine.totalVendu(Ressource::pokeball) << " Pokeballs"
       << " (" << Boutique::prixDeVente(Ressource::pokeball) << " $ piece)"
       << "   |   Chiffre d'affaires : " << usine.getChiffreAffaires() << " $";
    std::string ligneVentes = os.str();

    // Ligne 4 : case sélectionnée
    std::string ligneCase = "Aucune case selectionnee";
    if (ui.selX >= 0) {
        ligneCase = decrireCase(grille.getCase(ui.selX, ui.selY));
    }

    // Lignes 6 et 7 : aide (prix tirés de Usine.hpp)
    std::string aide1 =
        "Construire :  E extracteur " + std::to_string(Cout::EXTRACTEUR) + "$   "
        "F four " + std::to_string(Cout::FOUR) + "$   "
        "P presse " + std::to_string(Cout::PRESSE) + "$   "
        "A assembleur " + std::to_string(Cout::ASSEMBLEUR) + "$   "
        "C conteneur " + std::to_string(Cout::CONTENEUR) + "$   "
        "M boutique " + std::to_string(Cout::BOUTIQUE) + "$   "
        "Fleches : convoyeur " + std::to_string(Cout::CONVOYEUR) + "$";
    std::string aide2 =
        "Energie :  S solaire " + std::to_string(Cout::SOLAIRE) + "$   "
        "V eolienne " + std::to_string(Cout::EOLIENNE) + "$   "
        "B batterie " + std::to_string(Cout::BATTERIE) + "$"
        "      |      Suppr : supprimer (rembourse 50 %)   Espace : pause   Echap : quitter";

    // Dessin, ligne par ligne
    float y = LONGUEUR * TAILLE_CASE + 8.f;
    const float interligne = 26.f;

    ecrire(ligneEtat,       8.f, y, sf::Color::White);           y += interligne;
    ecrire(ligneProduction, 8.f, y, sf::Color(130, 200, 255));   y += interligne;
    ecrire(ligneVentes,     8.f, y, sf::Color(130, 230, 130));   y += interligne;
    ecrire(ligneCase,       8.f, y, sf::Color(255, 230, 120));   y += interligne;
    ecrire(ui.message,      8.f, y, ui.couleurMessage);          y += interligne;
    ecrire(aide1,           8.f, y, sf::Color(150, 150, 150));   y += interligne;
    ecrire(aide2,           8.f, y, sf::Color(150, 150, 150));
}

// Texte décrivant le contenu d'une case (mis à jour à chaque image)
std::string Affichage::decrireCase(const Case& c) const {
    std::string s = "Case (" + std::to_string(c.getX()) + ", " + std::to_string(c.getY()) + ")";

    if (c.aGisement()) {
        s += " | gisement de " + nomRessource(c.getGisement());
    }

    const ElementGrille* e = c.getOccupant();
    if (e == nullptr) {
        return s + " | libre";
    }

    if (auto* m = dynamic_cast<const Machine*>(e)) {
        s += " | " + m->getId() + " : " + m->getEtat() + " | entree :";

        bool vide = true;
        for (Ressource r : { Ressource::fer, Ressource::noigrumes,
                             Ressource::demi_capsule, Ressource::bouton }) {
            int q = m->getStockEntree(r);
            if (q > 0) {
                s += " " + std::to_string(q) + " " + nomRessource(r);
                vide = false;
            }
        }
        if (vide) {
            s += " rien";
        }

        s += " | sortie : " + std::to_string(m->getStockSortie()) + " " + nomRessource(m->getTypeSortie());
    }
    else if (auto* st = dynamic_cast<const Stockage*>(e)) {
        s += " | Conteneur : " + std::to_string(st->getStockage()) + " / " + std::to_string(st->getTaille())
           + " " + nomRessource(st->getTypeRessource());
    }
    else if (auto* conv = dynamic_cast<const Convoyeur*>(e)) {
        s += " | Convoyeur vers la " + nomDirection(conv->getDirection())
           + " | transporte : " + (conv->estOccupe() ? nomRessource(conv->getRessourceEnTransit()) : "rien");
    }
    else if (auto* g = dynamic_cast<const Generateur*>(e)) {
        std::ostringstream os;
        os << std::fixed << std::setprecision(1) << g->calculerProduction();
        s += " | " + g->getId() + " : produit " + os.str() + " energie / cycle";
    }
    else if (auto* b = dynamic_cast<const Boutique*>(e)) {
        s += " | " + b->getId() + " : achete tout ce qu'on lui apporte";
    }

    return s;
}
