#include <iomanip>
#include <sstream>
#include "Affichage.hpp"

//==============================================================
//    Affichage                                          [ SFML ]
//==============================================================

namespace {
    // Couleurs de l'interface
    const sf::Color FOND_FENETRE  = sf::Color(15, 15, 15);
    const sf::Color FOND_ZONE     = sf::Color(28, 28, 34);
    const sf::Color BORD_ZONE     = sf::Color(70, 70, 80);
    const sf::Color TITRE         = sf::Color(255, 200, 60);
    const sf::Color TEXTE         = sf::Color(230, 230, 230);
    const sf::Color TEXTE_DISCRET = sf::Color(150, 150, 150);
    const sf::Color BLEU_INFO     = sf::Color(130, 200, 255);
    const sf::Color VERT_INFO     = sf::Color(130, 230, 130);
    const sf::Color JAUNE_INFO    = sf::Color(255, 230, 120);

    const float MARGE = 10.f;
    const float INTERLIGNE = 22.f;
}


Affichage::Affichage(sf::RenderWindow& fenetre)
    : fenetre(fenetre), policeOK(false) {

    // Police Windows, sinon Linux ; sans police, le jeu marche mais sans texte
    policeOK = police.openFromFile("C:/Windows/Fonts/arial.ttf")
            || police.openFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");

    chargerTextures();
}

sf::VideoMode Affichage::modeFenetre() {
    unsigned largeur = static_cast<unsigned>(LARGEUR_GRILLE + LARGEUR_PANNEAU);
    unsigned hauteur = static_cast<unsigned>(HAUTEUR_GRILLE + HAUTEUR_BANDEAU);
    return sf::VideoMode({ largeur, hauteur });
}

// Le bouton "Carte vierge", en bas du panneau de droite.
// Jeu s'en sert pour savoir si un clic tombe dessus.
sf::FloatRect Affichage::boutonCarteVierge() {
    sf::Vector2f position = { LARGEUR_GRILLE + MARGE, HAUTEUR_GRILLE - 96.f };
    sf::Vector2f taille = { LARGEUR_PANNEAU - 2 * MARGE, 34.f };
    return sf::FloatRect(position, taille);
}


//==============================================================
//    Images
//==============================================================

// Charge toutes les images de assets/ ; une image absente est simplement ignorée
void Affichage::chargerTextures() {
    const std::string noms[] = {
        // bâtiments
        "extracteur", "four", "presse", "assembleur", "conteneur", "boutique",
        "solaire", "eolienne", "batterie",
        "convoyeur_droite", "convoyeur_gauche", "convoyeur_bas", "convoyeur_haut",
        // gisements
        "gisement_fer", "gisement_noigrumes",
        // ressources (la demi-capsule n'a pas d'image : elle reste un rond rouge)
        "fer", "noigrumes", "bouton", "pokeball", "capsule"
    };

    for (const std::string& nom : noms) {
        sf::Texture texture;
        if (texture.loadFromFile("assets/" + nom + ".png")) {
            texture.setSmooth(true);   // adoucit la réduction de 64 px à la taille d'une case
            textures.emplace(nom, std::move(texture));
        }
    }
}

const sf::Texture* Affichage::chercherTexture(const std::string& nom) const {
    auto it = textures.find(nom);
    if (it == textures.end()) {
        return nullptr;
    }
    return &it->second;
}

// Quelle image pour cet élément ? (nullptr : il sera dessiné en couleur)
const sf::Texture* Affichage::textureElement(const ElementGrille* e) const {
    if (e == nullptr) {
        return nullptr;
    }

    if (auto* conv = dynamic_cast<const Convoyeur*>(e)) {
        switch (conv->getDirection()) {
        case Direction::DROITE: return chercherTexture("convoyeur_droite");
        case Direction::GAUCHE: return chercherTexture("convoyeur_gauche");
        case Direction::BAS:    return chercherTexture("convoyeur_bas");
        case Direction::HAUT:   return chercherTexture("convoyeur_haut");
        }
    }
    if (dynamic_cast<const Extracteur*>(e)) return chercherTexture("extracteur");
    if (dynamic_cast<const Four*>(e))       return chercherTexture("four");
    if (dynamic_cast<const Presse*>(e))     return chercherTexture("presse");
    if (dynamic_cast<const Assembleur*>(e)) return chercherTexture("assembleur");
    if (dynamic_cast<const Stockage*>(e))   return chercherTexture("conteneur");
    if (dynamic_cast<const Boutique*>(e))   return chercherTexture("boutique");
    if (dynamic_cast<const Solaire*>(e))    return chercherTexture("solaire");
    if (dynamic_cast<const Eolienne*>(e))   return chercherTexture("eolienne");
    if (dynamic_cast<const Batterie*>(e))   return chercherTexture("batterie");

    return nullptr;
}

const sf::Texture* Affichage::textureGisement(const Case& c) const {
    switch (c.getGisement()) {
    case Ressource::fer:       return chercherTexture("gisement_fer");
    case Ressource::noigrumes: return chercherTexture("gisement_noigrumes");
    default:                   return nullptr;
    }
}

std::string Affichage::imageRessource(Ressource r) {
    switch (r) {
    case Ressource::fer:       return "fer";
    case Ressource::noigrumes: return "noigrumes";
    case Ressource::bouton:    return "bouton";
    case Ressource::pokeball:  return "pokeball";
    case Ressource::demi_capsule:  return "capsule";
    default:                   return "";   // demi-capsule : pas d'image
    }
}

// Dessine une image carrée de "taille" pixels, coin haut-gauche en (x, y)
void Affichage::dessinerImage(const sf::Texture& texture, float x, float y, float taille) {
    sf::Sprite sprite(texture);

    float echelle = taille / static_cast<float>(texture.getSize().x);
    sprite.setScale({ echelle, echelle });
    sprite.setPosition({ x, y });

    fenetre.draw(sprite);
}


//==============================================================
//    Couleurs, symboles, noms
//==============================================================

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

// Le "sol" d'une case : ce qu'on voit sous un élément
sf::Color Affichage::couleurSol(const Case& c) {
    if (c.getGisement() == Ressource::fer) {
        return sf::Color(110, 75, 40);     // gisement de fer : marron
    }
    if (c.getGisement() == Ressource::noigrumes) {
        return sf::Color(30, 90, 40);      // gisement de noigrumes : vert foncé
    }
    return sf::Color(35, 35, 35);          // vide
}

// Couleur d'une case dont l'élément n'a pas d'image
sf::Color Affichage::couleurCase(const Case& c) {
    switch (c.getTypeElem()) {
    case Elem::MACHINE:    return sf::Color(200, 60, 60);     // rouge
    case Elem::GENERATEUR: return sf::Color(240, 200, 40);    // jaune
    case Elem::CONVOYEUR:  return sf::Color(110, 110, 110);   // gris
    case Elem::CONTENEUR:  return sf::Color(60, 120, 200);    // bleu
    case Elem::BOUTIQUE:   return sf::Color(160, 90, 210);    // violet
    default:               return couleurSol(c);              // vide ou gisement libre
    }
}

// Lettre affichée sur un élément sans image (la même que la touche qui le construit)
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

std::string Affichage::nomElement(const ElementGrille* e) {
    if (dynamic_cast<const Extracteur*>(e)) return "Extracteur";
    if (dynamic_cast<const Four*>(e))       return "Four";
    if (dynamic_cast<const Presse*>(e))     return "Presse";
    if (dynamic_cast<const Assembleur*>(e)) return "Assembleur";
    if (dynamic_cast<const Solaire*>(e))    return "Panneau solaire";
    if (dynamic_cast<const Eolienne*>(e))   return "Eolienne";
    if (dynamic_cast<const Batterie*>(e))   return "Batterie";
    if (dynamic_cast<const Stockage*>(e))   return "Conteneur";
    if (dynamic_cast<const Convoyeur*>(e))  return "Convoyeur";
    if (dynamic_cast<const Boutique*>(e))   return "Boutique";
    return "Inconnu";
}

// Ex. : "2 demi-capsule + 1 bouton -> 1 pokeball"
std::string Affichage::texteRecette(const Recette& r) {
    std::string s;

    for (const auto& [ingredient, quantite] : r.getEntrees()) {
        if (!s.empty()) {
            s += " + ";
        }
        s += std::to_string(quantite) + " " + nomRessource(ingredient);
    }
    if (s.empty()) {
        s = "gisement";   // extraction : pas d'ingrédient
    }

    s += " -> " + std::to_string(r.getQuantiteSortie()) + " " + nomRessource(r.getSortie());
    return s;
}


//==============================================================
//    Dessin complet
//==============================================================

void Affichage::dessiner(const Grille& grille, const Usine& usine, const EtatInterface& ui) {
    fenetre.clear(FOND_FENETRE);

    // Zone 1 : le jeu
    dessinerGrille(grille);
    if (ui.selX >= 0) {
        dessinerSelection(ui.selX, ui.selY);
    }

    // Zones 2 et 3 : uniquement s'il y a une police pour écrire
    if (policeOK) {
        dessinerPanneau(usine);
        dessinerBandeau(grille, usine, ui);
    }

    fenetre.display();
}


//==============================================================
//    Zone 1 : la grille
//==============================================================

void Affichage::dessinerGrille(const Grille& grille) {
    sf::RectangleShape carre({ TAILLE_CASE - 1.f, TAILLE_CASE - 1.f });   // -1 : ligne de séparation

    for (int x = 0; x < LARGEUR; x++) {
        for (int y = 0; y < LONGUEUR; y++) {
            const Case& c = grille.getCase(x, y);
            const float px = x * TAILLE_CASE;
            const float py = y * TAILLE_CASE;

            const ElementGrille* e = c.getOccupant();
            const sf::Texture* image = textureElement(e);

            // 1. Le fond : le sol sous une image, sinon la couleur de l'élément
            carre.setPosition({ px, py });
            carre.setFillColor(image != nullptr ? couleurSol(c) : couleurCase(c));
            fenetre.draw(carre);

            // Case libre : on montre le gisement s'il y en a un
            if (e == nullptr) {
                const sf::Texture* gisement = textureGisement(c);
                if (gisement != nullptr) {
                    dessinerImage(*gisement, px, py, TAILLE_CASE - 1.f);
                }
                continue;
            }

            // 2. L'élément : son image, ou à défaut sa lettre
            if (image != nullptr) {
                dessinerImage(*image, px, py, TAILLE_CASE - 1.f);
            }
            else if (policeOK) {
                ecrire(lettreElement(e), px + 7.f, py + 3.f, sf::Color::Black, 13);
            }

            // 3. La ressource en cours de transport sur un convoyeur
            if (auto* conv = dynamic_cast<const Convoyeur*>(e)) {
                if (conv->estOccupe()) {
                    dessinerRessource(conv->getRessourceEnTransit(),
                                      px + TAILLE_CASE * 0.2f, py + TAILLE_CASE * 0.2f, TAILLE_CASE * 0.6f);
                }
            }
        }
    }
}

// Une ressource dans un carré de "taille" pixels : son image, sinon une pastille de sa couleur
void Affichage::dessinerRessource(Ressource r, float x, float y, float taille) {
    std::string nom = imageRessource(r);
    const sf::Texture* image = nom.empty() ? nullptr : chercherTexture(nom);

    if (image != nullptr) {
        dessinerImage(*image, x, y, taille);
        return;
    }

    float rayon = taille * 0.35f;
    sf::CircleShape pastille(rayon);
    pastille.setPosition({ x + taille / 2.f - rayon, y + taille / 2.f - rayon });
    pastille.setFillColor(couleurRessource(r));
    pastille.setOutlineColor(sf::Color::Black);
    pastille.setOutlineThickness(1.f);
    fenetre.draw(pastille);
}

void Affichage::dessinerSelection(int x, int y) {
    sf::RectangleShape cadre({ TAILLE_CASE - 3.f, TAILLE_CASE - 3.f });

    cadre.setPosition({ x * TAILLE_CASE + 1.f, y * TAILLE_CASE + 1.f });
    cadre.setFillColor(sf::Color::Transparent);
    cadre.setOutlineColor(sf::Color(255, 230, 0));   // contour jaune
    cadre.setOutlineThickness(2.f);

    fenetre.draw(cadre);
}


//==============================================================
//    Zone 2 : le panneau de droite (prix)
//==============================================================

void Affichage::dessinerPanneau(const Usine& usine) {
    const float x0 = LARGEUR_GRILLE;
    dessinerFond(x0, 0.f, LARGEUR_PANNEAU, HAUTEUR_GRILLE);

    const float xTexte = x0 + MARGE;
    float y = MARGE;

    // --- Argent disponible ---
    ecrire("Argent : " + std::to_string(usine.getArgent()) + " $", xTexte, y, VERT_INFO, 18);
    y += 34.f;

    // --- Prix de construction ---
    const Batiment batiments[] = {
        { "E",  "Extracteur", Cout::EXTRACTEUR, "extracteur",       sf::Color(200, 60, 60),   "E" },
        { "F",  "Four",       Cout::FOUR,       "four",             sf::Color(200, 60, 60),   "F" },
        { "P",  "Presse",     Cout::PRESSE,     "presse",           sf::Color(200, 60, 60),   "P" },
        { "A",  "Assembleur", Cout::ASSEMBLEUR, "assembleur",       sf::Color(200, 60, 60),   "A" },
        { "C",  "Conteneur",  Cout::CONTENEUR,  "conteneur",        sf::Color(60, 120, 200),  "C" },
        { "M",  "Boutique",   Cout::BOUTIQUE,   "boutique",         sf::Color(160, 90, 210),  "M" },
        { "->", "Convoyeur",  Cout::CONVOYEUR,  "convoyeur_droite", sf::Color(110, 110, 110), ">" },
        { "S",  "Solaire",    Cout::SOLAIRE,    "solaire",          sf::Color(240, 200, 40),  "S" },
        { "V",  "Eolienne",   Cout::EOLIENNE,   "eolienne",         sf::Color(240, 200, 40),  "V" },
        { "B",  "Batterie",   Cout::BATTERIE,   "batterie",         sf::Color(240, 200, 40),  "B" },
    };

    ecrire("CONSTRUIRE", xTexte, y, TITRE, 15);
    ecrire("touche", x0 + 175.f, y + 2.f, TEXTE_DISCRET, 11);
    ecrire("prix", x0 + 240.f, y + 2.f, TEXTE_DISCRET, 11);
    y += 26.f;

    for (const Batiment& b : batiments) {
        // Petite séparation avant les bâtiments d'énergie
        if (b.nom == "Solaire") {
            y += 8.f;
        }

        dessinerIcone(b, xTexte, y, 26.f);
        ecrire(b.nom, xTexte + 36.f, y + 4.f, TEXTE);
        ecrire(b.touche, x0 + 185.f, y + 4.f, JAUNE_INFO);
        ecrire(std::to_string(b.cout) + " $", x0 + 240.f, y + 4.f, TEXTE);
        y += 30.f;
    }

    ecrire("Suppr : rembourse 50 %", xTexte, y + 2.f, TEXTE_DISCRET, 12);
    y += 34.f;

    // --- Prix de revente à la boutique ---
    ecrire("REVENTE (boutique)", xTexte, y, TITRE, 15);
    y += 26.f;

    for (Ressource r : { Ressource::pokeball, Ressource::demi_capsule, Ressource::bouton,
                         Ressource::fer, Ressource::noigrumes }) {
        dessinerRessource(r, xTexte + 2.f, y - 1.f, 22.f);

        ecrire(nomRessource(r), xTexte + 36.f, y, TEXTE);
        ecrire(std::to_string(Boutique::prixDeVente(r)) + " $", x0 + 240.f, y, TEXTE);
        y += 24.f;
    }

    // --- Bouton et commandes générales, en bas du panneau ---
    dessinerBouton();
    ecrire("Clic : choisir une case    Espace : pause", xTexte, HAUTEUR_GRILLE - 50.f, TEXTE_DISCRET, 12);
    ecrire("R : carte vierge    Echap : quitter", xTexte, HAUTEUR_GRILLE - 30.f, TEXTE_DISCRET, 12);
}

void Affichage::dessinerBouton() {
    sf::FloatRect zone = boutonCarteVierge();

    sf::RectangleShape bouton(zone.size);
    bouton.setPosition(zone.position);
    bouton.setFillColor(sf::Color(110, 35, 35));
    bouton.setOutlineColor(sf::Color(220, 90, 90));
    bouton.setOutlineThickness(1.f);
    fenetre.draw(bouton);

    ecrire("Carte vierge (R)", zone.position.x + 80.f, zone.position.y + 7.f, TEXTE, 15);
}

// Icône d'un bâtiment : son image, sinon un carré de sa couleur avec sa lettre
void Affichage::dessinerIcone(const Batiment& b, float x, float y, float taille) {
    const sf::Texture* image = b.image.empty() ? nullptr : chercherTexture(b.image);

    if (image != nullptr) {
        dessinerImage(*image, x, y, taille);
        return;
    }

    sf::RectangleShape carre({ taille, taille });
    carre.setPosition({ x, y });
    carre.setFillColor(b.couleur);
    fenetre.draw(carre);

    ecrire(b.lettre, x + 8.f, y + 4.f, sf::Color::Black);
}


//==============================================================
//    Zone 3 : le bandeau du bas (infos)
//==============================================================

void Affichage::dessinerBandeau(const Grille& grille, const Usine& usine, const EtatInterface& ui) {
    const float y0 = HAUTEUR_GRILLE;
    const float largeurTotale = LARGEUR_GRILLE + LARGEUR_PANNEAU;
    const float largeurGauche = largeurTotale * 0.5f;

    dessinerFond(0.f, y0, largeurGauche, HAUTEUR_BANDEAU);
    dessinerFond(largeurGauche, y0, largeurTotale - largeurGauche, HAUTEUR_BANDEAU);

    // ---------- Colonne gauche : la partie ----------
    std::ostringstream os;
    os << std::fixed << std::setprecision(1);

    float x = MARGE;
    float y = y0 + MARGE;

    ecrire("PARTIE", x, y, TITRE, 15);
    if (ui.enPause) {
        ecrire("[PAUSE]", x + 80.f, y, sf::Color(255, 120, 120), 15);
    }
    y += INTERLIGNE + 2.f;

    os << "Cycle " << usine.getCycle() << "   |   " << usine.getNbElements() << " elements";
    ecrire(os.str(), x, y, TEXTE);
    y += INTERLIGNE;

    os.str("");
    os << "E. produite : " << usine.energieProduite() << " / cycle";
    ecrire(os.str(), x, y, VERT_INFO);

    os.str("");
    os << "E. conso : " << usine.energieConsommee() << " / cycle";
    ecrire(os.str(), x + 250.f, y, sf::Color(255, 170, 90));
    y += INTERLIGNE;

    os.str("");
    os << "Production : "
       << usine.totalProduit(Ressource::fer) << " fer, "
       << usine.totalProduit(Ressource::noigrumes) << " noigrumes, "
       << usine.totalProduit(Ressource::demi_capsule) << " demi-capsules, "
       << usine.totalProduit(Ressource::bouton) << " boutons";
    ecrire(os.str(), x, y, BLEU_INFO);
    y += INTERLIGNE;

    os.str("");
    os << "Pokeballs : " << usine.totalProduit(Ressource::pokeball) << " produites ("
       << usine.cadenceParMinute(Ressource::pokeball) << " / min), "
       << usine.totalVendu(Ressource::pokeball) << " vendues";
    ecrire(os.str(), x, y, BLEU_INFO);
    y += INTERLIGNE;

    ecrire("Chiffre d'affaires : " + std::to_string(usine.getChiffreAffaires()) + " $", x, y, VERT_INFO);
    y += INTERLIGNE;

    ecrire(ui.message, x, y, ui.couleurMessage);

    // ---------- Colonne droite : la case sélectionnée ----------
    x = largeurGauche + MARGE;
    y = y0 + MARGE;

    ecrire("CASE SELECTIONNEE", x, y, TITRE, 15);
    y += INTERLIGNE + 2.f;

    if (ui.selX < 0) {
        ecrire("Cliquez sur une case de la grille.", x, y, TEXTE_DISCRET);
        return;
    }

    for (const std::string& ligne : detailsCase(grille.getCase(ui.selX, ui.selY))) {
        ecrire(ligne, x, y, JAUNE_INFO);
        y += INTERLIGNE;
    }
}

// Position, type, recette, production et stock d'une case (mis à jour à chaque image)
std::vector<std::string> Affichage::detailsCase(const Case& c) const {
    std::vector<std::string> lignes;

    std::string position = "Position : (" + std::to_string(c.getX()) + ", " + std::to_string(c.getY()) + ")";
    if (c.aGisement()) {
        position += "   |   gisement de " + nomRessource(c.getGisement());
    }
    lignes.push_back(position);

    const ElementGrille* e = c.getOccupant();

    // --- Case libre ---
    if (e == nullptr) {
        lignes.push_back("Type : case libre");
        if (c.aGisement()) {
            lignes.push_back("Posez un extracteur (E) pour exploiter ce gisement.");
        }
        return lignes;
    }

    // --- Machine : type, recette, état, stocks ---
    if (auto* m = dynamic_cast<const Machine*>(e)) {
        lignes.push_back("Type : " + nomElement(e) + " (" + m->getId() + ")   |   etat : " + m->getEtat());

        std::string recette = "Recette : " + texteRecette(m->getRecette());
        if (dynamic_cast<const Presse*>(e)) {
            recette += "   (par lots de 3)";
        }
        lignes.push_back(recette);

        std::string entree = "Stock d'entree :";
        bool vide = true;
        for (const auto& [ingredient, quantite] : m->getRecette().getEntrees()) {
            (void)quantite;
            entree += " " + std::to_string(m->getStockEntree(ingredient)) + " " + nomRessource(ingredient);
            vide = false;
        }
        if (vide) {
            entree += " aucun (ressource naturelle)";
        }
        lignes.push_back(entree);

        lignes.push_back("Stock de sortie : " + std::to_string(m->getStockSortie()) + " "
                         + nomRessource(m->getTypeSortie())
                         + "   |   total produit : " + std::to_string(m->getTotalProduit()));
    }
    // --- Conteneur ---
    else if (auto* st = dynamic_cast<const Stockage*>(e)) {
        lignes.push_back("Type : Conteneur");
        std::string contenu = (st->getTypeRessource() == Ressource::aucun)
                            ? "vide (prendra le type de la 1re ressource recue)"
                            : nomRessource(st->getTypeRessource());
        lignes.push_back("Contient : " + std::to_string(st->getStockage()) + " / "
                         + std::to_string(st->getTaille()) + "   |   " + contenu);
    }
    // --- Convoyeur ---
    else if (auto* conv = dynamic_cast<const Convoyeur*>(e)) {
        lignes.push_back("Type : Convoyeur vers la " + nomDirection(conv->getDirection()));
        lignes.push_back("Transporte : " + (conv->estOccupe() ? nomRessource(conv->getRessourceEnTransit())
                                                               : std::string("rien")));
    }
    // --- Générateur ---
    else if (auto* g = dynamic_cast<const Generateur*>(e)) {
        std::ostringstream os;
        os << std::fixed << std::setprecision(1) << g->calculerProduction();
        lignes.push_back("Type : " + nomElement(e) + " (" + g->getId() + ")");
        lignes.push_back("Produit : " + os.str() + " energie par cycle");
    }
    // --- Boutique ---
    else if (auto* b = dynamic_cast<const Boutique*>(e)) {
        lignes.push_back("Type : Boutique (" + b->getId() + ")");
        lignes.push_back("Achete tout ce qu'on lui apporte (prix dans le panneau de droite).");
    }

    return lignes;
}


//==============================================================
//    Outils
//==============================================================

// Fond d'une zone : rectangle sombre avec un bord
void Affichage::dessinerFond(float x, float y, float largeur, float hauteur) {
    sf::RectangleShape fond({ largeur - 2.f, hauteur - 2.f });
    fond.setPosition({ x + 1.f, y + 1.f });
    fond.setFillColor(FOND_ZONE);
    fond.setOutlineColor(BORD_ZONE);
    fond.setOutlineThickness(1.f);
    fenetre.draw(fond);
}

void Affichage::ecrire(const std::string& texte, float x, float y, sf::Color couleur, unsigned taille) {
    sf::Text t(police, texte, taille);
    t.setFillColor(couleur);
    t.setPosition({ x, y });
    fenetre.draw(t);
}
