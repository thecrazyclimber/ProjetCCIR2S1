#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include "Usine.hpp"
#include "Exceptions.hpp"

//========================================
//    Usine
//========================================

Usine::Usine(Grille& grille, ReseauEnergie& reseau)
    : grille(grille), reseau(reseau),
    extractionFer("R_FER", "Extraction fer", {}, Ressource::fer, 1, 1.0f),
    extractionNoigrumes("R_NOI", "Cueillette noigrumes", {}, Ressource::noigrumes, 1, 1.0f),
    fonteCapsule("R_CAPSULE", "Demi-capsule", { { Ressource::fer, 1 } }, Ressource::demi_capsule, 1, 2.0f),
    presseBouton("R_BOUTON", "Bouton", { { Ressource::noigrumes, 1 } }, Ressource::bouton, 1, 2.0f),
    assemblagePokeball("R_POKEBALL", "Pokeball",
        { { Ressource::demi_capsule, 2 },{ Ressource::bouton, 1 } }, Ressource::pokeball, 1, 3.0f),
    compteurId(0), cycle(0) {}

Usine::~Usine() {
    // On arrête tous les threads AVANT de détruire quoi que ce soit :
    // une machine ne doit pas tourner pendant que sa voisine disparaît.
    for (Machine* m : machines) m->arreter();
    for (auto& e : elements) {
        if (auto* gen = dynamic_cast<Generateur*>(e.get())) {
            if (gen->getPos() != nullptr) gen->getPos()->liberer();
        }
        else if (auto* st = dynamic_cast<Stockage*>(e.get())) {
            if (st->getPos() != nullptr) st->getPos()->liberer();
        }
    }
}

std::string Usine::nouvelId(const std::string& prefixe) {
    return prefixe + "_" + std::to_string(++compteurId);
}

Case& Usine::caseValide(int x, int y) {
    if (x < 0 || x >= grille.getLargeur() || y < 0 || y >= grille.getLongueur()) {
        throw std::out_of_range("Case hors de la grille");
    }
    return grille.getCase(x, y);
}

Case* Usine::voisine(int x, int y, Direction d) {
    switch (d) {
    case Direction::DROITE: x++; break;
    case Direction::GAUCHE: x--; break;
    case Direction::BAS:    y++; break;
    case Direction::HAUT:   y--; break;
    }
    if (x < 0 || x >= grille.getLargeur() || y < 0 || y >= grille.getLongueur()) return nullptr;
    return &grille.getCase(x, y);
}


// ---------- Placement ----------
// Le constructeur de chaque élément appelle Case::setOccupant(),
// qui lève CaseOccupeeException si la case est déjà prise.
// Grâce aux unique_ptr, un objet dont le constructeur a échoué ne fuit pas.

void Usine::placerExtracteur(int x, int y) {
    Case& c = caseValide(x, y);
    if (!c.aGisement()) {
        throw ProductionImpossibleException("pas de gisement sous cette case");
    }
    const Recette& r = (c.getGisement() == Ressource::fer) ? extractionFer : extractionNoigrumes;
    auto ext = std::make_unique<Extracteur>(nouvelId("EXT"), &c, 1.0f, r, &reseau, c.getGisement());
    ext->demarrer();
    machines.push_back(ext.get());
    elements.push_back(std::move(ext));
}

void Usine::placerFour(int x, int y) {
    auto four = std::make_unique<Four>(nouvelId("FOUR"), &caseValide(x, y), 1.0f, fonteCapsule, &reseau);
    four->demarrer();
    machines.push_back(four.get());
    elements.push_back(std::move(four));
}

void Usine::placerPresse(int x, int y) {
    // Une presse est un Four avec une autre recette : noigrumes -> bouton
    auto presse = std::make_unique<Four>(nouvelId("PRESSE"), &caseValide(x, y), 1.0f, presseBouton, &reseau);
    presse->demarrer();
    machines.push_back(presse.get());
    elements.push_back(std::move(presse));
}

void Usine::placerAssembleur(int x, int y) {
    auto ass = std::make_unique<Assembleur>(nouvelId("ASS"), &caseValide(x, y), 2.0f, assemblagePokeball, &reseau);
    ass->demarrer();
    machines.push_back(ass.get());
    elements.push_back(std::move(ass));
}

void Usine::placerStockage(int x, int y) {
    Case& c = caseValide(x, y);
    auto st = std::make_unique<Stockage>(Ressource::aucun, 50);   // aucun = accepte la 1re ressource reçue
    c.setOccupant(st.get());                                       // peut lever CaseOccupeeException
    st->setPos(&c);
    stockages.push_back(st.get());
    elements.push_back(std::move(st));
}

void Usine::placerConvoyeur(int x, int y, Direction d) {
    Direction inverse = Direction::GAUCHE;
    switch (d) {
    case Direction::DROITE: inverse = Direction::GAUCHE; break;
    case Direction::GAUCHE: inverse = Direction::DROITE; break;
    case Direction::BAS:    inverse = Direction::HAUT;   break;
    case Direction::HAUT:   inverse = Direction::BAS;    break;
    }
    auto conv = std::make_unique<Convoyeur>(&caseValide(x, y), voisine(x, y, inverse), voisine(x, y, d), d);
    convoyeurs.push_back(conv.get());
    elements.push_back(std::move(conv));
}

void Usine::placerSolaire(int x, int y) {
    auto gen = std::make_unique<Solaire>(nouvelId("SOL"), &caseValide(x, y), &reseau, 10.0f);
    generateurs.push_back(gen.get());
    elements.push_back(std::move(gen));
}

void Usine::placerEolienne(int x, int y) {
    auto gen = std::make_unique<Eolienne>(nouvelId("EOL"), &caseValide(x, y), &reseau, 8.0f);
    generateurs.push_back(gen.get());
    elements.push_back(std::move(gen));
}

void Usine::placerBatterie(int x, int y) {
    auto gen = std::make_unique<Batterie>(nouvelId("BAT"), &caseValide(x, y), &reseau, 4.0f);
    generateurs.push_back(gen.get());
    elements.push_back(std::move(gen));
}


// ---------- Suppression ----------

bool Usine::supprimer(int x, int y) {
    Case& c = caseValide(x, y);
    ElementGrille* cible = c.getOccupant();
    if (cible == nullptr) return false;

    // Retire la cible des listes par catégorie
    auto retirer = [cible](auto& liste) {
        liste.erase(std::remove_if(liste.begin(), liste.end(),
            [cible](auto* p) { return static_cast<ElementGrille*>(p) == cible; }), liste.end());
        };
    retirer(machines);
    retirer(generateurs);
    retirer(convoyeurs);
    retirer(stockages);

    c.liberer();   // les générateurs et stockages ne libèrent pas leur case eux-mêmes

    // Détruire le unique_ptr appelle le destructeur (qui arrête le thread d'une machine)
    elements.erase(std::remove_if(elements.begin(), elements.end(),
        [cible](const std::unique_ptr<ElementGrille>& e) { return e.get() == cible; }), elements.end());
    return true;
}


// ---------- Simulation ----------

// Météo simple : le soleil suit un cycle jour/nuit, le vent varie au hasard
void Usine::majMeteo() {
    const float pi = 3.14159265f;
    float soleil = std::sin(2.0f * pi * (cycle % 300) / 300.0f);   // un "jour" = 300 cycles (30 s)
    if (soleil < 0.0f) soleil = 0.0f;                                // nuit
    float vent = 0.3f + 0.7f * (std::rand() % 100) / 100.0f;

    for (Generateur* g : generateurs) {
        if (auto* s = dynamic_cast<Solaire*>(g)) s->setRendementMeteo(soleil);
        else if (auto* e = dynamic_cast<Eolienne*>(g)) e->setRendementMeteo(vent);
    }
}

// Un conteneur récupère directement la production des machines qui le touchent
// (haut, bas, gauche, droite) : 1 produit par machine voisine et par cycle.
void Usine::collecterProductionVoisine(Stockage* st) {
    Case* pos = st->getPos();
    if (pos == nullptr) return;

    for (Direction d : { Direction::HAUT, Direction::BAS, Direction::GAUCHE, Direction::DROITE }) {
        Case* c = voisine(pos->getX(), pos->getY(), d);
        if (c == nullptr) continue;
        auto* machine = dynamic_cast<Machine*>(c->getOccupant());
        if (machine == nullptr || machine->getStockSortie() <= 0) continue;

        // On vérifie AVANT de prélever : un produit retiré de la machine
        // qui ne rentrerait pas dans le conteneur serait perdu.
        if (!st->peutAccepter(machine->getTypeSortie(), 1)) continue;

        Ressource produit;
        if (machine->prelever(produit)) {
            st->ajouter(produit, 1);
        }
    }
}

void Usine::avancerCycle() {
    if (cycle % 20 == 0) majMeteo();   // la météo change toutes les 2 s
    reseau.reinitialiserCycle();
    for (Generateur* g : generateurs) g->produire();
    for (Stockage* s : stockages) collecterProductionVoisine(s);
    for (Convoyeur* c : convoyeurs) c->transferer();
    cycle++;
}

int Usine::getCycle() const {
    return cycle;
}

int Usine::totalEnStock(Ressource r) const {
    int total = 0;
    for (const Stockage* s : stockages) {
        if (s->getTypeRessource() == r) total += s->getStockage();
    }
    return total;
}

int Usine::getNbElements() const {
    return static_cast<int>(elements.size());
}
