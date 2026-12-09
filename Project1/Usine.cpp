#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include "Usine.hpp"
#include "Exceptions.hpp"

//==============================================================
//    Usine
//==============================================================


Usine::Usine(Grille& grille, ReseauEnergie& reseau)
    : grille(grille), reseau(reseau),
      extractionFer("R_FER", "Extraction fer", {}, Ressource::fer, 1, 1.0f),
      extractionNoigrumes("R_NOI", "Cueillette noigrumes", {}, Ressource::noigrumes, 1, 1.0f),
      cuissonBouton("R_BOUTON", "Bouton",
                    { { Ressource::fer, 1 } }, Ressource::bouton, 1, 1.0f),
      pressageCapsule("R_CAPSULE", "Demi-capsule",
                      { { Ressource::noigrumes, 1 } }, Ressource::demi_capsule, 1, 2.0f),
      assemblagePokeball("R_POKEBALL", "Pokeball",
                   { { Ressource::demi_capsule, 2 }, { Ressource::bouton, 1 } },
                   Ressource::pokeball, 1, 3.0f),
      argent(ARGENT_DE_DEPART), compteurId(0), cycle(0), chiffreAffaires(0) {}

Usine::~Usine() {
    // On arrête TOUS les threads avant de détruire quoi que ce soit :
    // une machine ne doit pas tourner pendant que sa voisine disparaît.
    for (Machine* m : machines) {
        m->arreter();
    }
    // Ensuite, le vector de unique_ptr détruit chaque élément,
    // et chaque destructeur libère sa case.
}


//--------------------------------------------------------------
//    Outils internes
//--------------------------------------------------------------

std::string Usine::nouvelId(const std::string& prefixe) {
    compteurId++;
    return prefixe + "_" + std::to_string(compteurId);
}

Case& Usine::caseValide(int x, int y) {
    if (!grille.estDansGrille(x, y)) {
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

    if (!grille.estDansGrille(x, y)) {
        return nullptr;
    }
    return &grille.getCase(x, y);
}

void Usine::verifierFonds(int cout) const {
    if (argent < cout) {
        throw FondsInsuffisantsException(cout, argent);
    }
}

// Appelé une fois la construction réussie : on paie et on garde l'élément
void Usine::enregistrer(std::unique_ptr<ElementGrille> element, int cout) {
    argent -= cout;
    coutPaye[element.get()] = cout;
    elements.push_back(std::move(element));
}


//--------------------------------------------------------------
//    Construction
//--------------------------------------------------------------
// Schéma commun :
//   1. vérifier l'argent (FondsInsuffisantsException) ;
//   2. construire : le constructeur pose l'élément sur sa case
//      (CaseOccupeeException si elle est prise) ;
//   3. payer et enregistrer.
// Si l'étape 2 lève une exception, le unique_ptr détruit l'objet
// et le joueur ne paie rien.

void Usine::placerExtracteur(int x, int y) {
    verifierFonds(Cout::EXTRACTEUR);

    Case& c = caseValide(x, y);
    if (!c.aGisement()) {
        throw ProductionImpossibleException("pas de gisement sous cette case");
    }

    const Recette& recette = (c.getGisement() == Ressource::fer) ? extractionFer
                                                                  : extractionNoigrumes;

    auto ext = std::make_unique<Extracteur>(nouvelId("EXT"), &c, 1.0f, recette,
                                            &reseau, c.getGisement());
    ext->demarrer();
    machines.push_back(ext.get());
    enregistrer(std::move(ext), Cout::EXTRACTEUR);
}

void Usine::placerFour(int x, int y) {
    verifierFonds(Cout::FOUR);

    auto four = std::make_unique<Four>(nouvelId("FOUR"), &caseValide(x, y), 1.0f,
                                       cuissonBouton, &reseau);
    four->demarrer();
    machines.push_back(four.get());
    enregistrer(std::move(four), Cout::FOUR);
}

void Usine::placerPresse(int x, int y) {
    verifierFonds(Cout::PRESSE);

    auto presse = std::make_unique<Presse>(nouvelId("PRESSE"), &caseValide(x, y), 1.0f,
                                           pressageCapsule, &reseau);
    presse->demarrer();
    machines.push_back(presse.get());
    enregistrer(std::move(presse), Cout::PRESSE);
}

void Usine::placerAssembleur(int x, int y) {
    verifierFonds(Cout::ASSEMBLEUR);

    auto ass = std::make_unique<Assembleur>(nouvelId("ASS"), &caseValide(x, y), 1.0f,
                                            assemblagePokeball, &reseau);
    ass->demarrer();
    machines.push_back(ass.get());
    enregistrer(std::move(ass), Cout::ASSEMBLEUR);
}

void Usine::placerStockage(int x, int y) {
    verifierFonds(Cout::CONTENEUR);

    auto st = std::make_unique<Stockage>(&caseValide(x, y));   // type libre, 50 places
    stockages.push_back(st.get());
    enregistrer(std::move(st), Cout::CONTENEUR);
}

void Usine::placerConvoyeur(int x, int y, Direction d) {
    verifierFonds(Cout::CONVOYEUR);

    // L'entrée est la case "derrière" le convoyeur, la sortie celle "devant"
    Direction inverse = Direction::GAUCHE;
    switch (d) {
    case Direction::DROITE: inverse = Direction::GAUCHE; break;
    case Direction::GAUCHE: inverse = Direction::DROITE; break;
    case Direction::BAS:    inverse = Direction::HAUT;   break;
    case Direction::HAUT:   inverse = Direction::BAS;    break;
    }

    auto conv = std::make_unique<Convoyeur>(&caseValide(x, y),
                                            voisine(x, y, inverse),
                                            voisine(x, y, d),
                                            d);
    convoyeurs.push_back(conv.get());
    enregistrer(std::move(conv), Cout::CONVOYEUR);
}

void Usine::placerSolaire(int x, int y) {
    verifierFonds(Cout::SOLAIRE);

    auto gen = std::make_unique<Solaire>(nouvelId("SOL"), &caseValide(x, y), &reseau, 10.0f);
    generateurs.push_back(gen.get());
    enregistrer(std::move(gen), Cout::SOLAIRE);
}

void Usine::placerEolienne(int x, int y) {
    verifierFonds(Cout::EOLIENNE);

    auto gen = std::make_unique<Eolienne>(nouvelId("EOL"), &caseValide(x, y), &reseau, 8.0f);
    generateurs.push_back(gen.get());
    enregistrer(std::move(gen), Cout::EOLIENNE);
}

void Usine::placerBatterie(int x, int y) {
    verifierFonds(Cout::BATTERIE);

    auto gen = std::make_unique<Batterie>(nouvelId("BAT"), &caseValide(x, y), &reseau, 5.0f);
    generateurs.push_back(gen.get());
    enregistrer(std::move(gen), Cout::BATTERIE);
}

void Usine::placerBoutique(int x, int y) {
    verifierFonds(Cout::BOUTIQUE);

    auto boutique = std::make_unique<Boutique>(nouvelId("BOUTIQUE"), &caseValide(x, y));
    boutiques.push_back(boutique.get());
    enregistrer(std::move(boutique), Cout::BOUTIQUE);
}


//--------------------------------------------------------------
//    Suppression
//--------------------------------------------------------------

int Usine::supprimer(int x, int y) {
    Case& c = caseValide(x, y);
    ElementGrille* cible = c.getOccupant();

    if (cible == nullptr) {
        return -1;
    }

    // On garde la trace de ce que la cible a produit ou vendu
    if (auto* m = dynamic_cast<Machine*>(cible)) {
        m->arreter();
        productionArchivee[m->getTypeSortie()] += m->getTotalProduit();
    }
    if (auto* b = dynamic_cast<Boutique*>(cible)) {
        int recette = b->encaisser(ventes);
        argent += recette;
        chiffreAffaires += recette;
    }

    // On la retire des listes par catégorie
    auto retirer = [cible](auto& liste) {
        liste.erase(std::remove_if(liste.begin(), liste.end(),
                        [cible](auto* p) { return static_cast<ElementGrille*>(p) == cible; }),
                    liste.end());
    };
    retirer(machines);
    retirer(generateurs);
    retirer(convoyeurs);
    retirer(stockages);
    retirer(boutiques);

    // Remboursement de la moitié du prix
    int remboursement = coutPaye[cible] / 2;
    argent += remboursement;
    coutPaye.erase(cible);

    // Détruire le unique_ptr appelle le destructeur, qui libère la case
    elements.erase(std::remove_if(elements.begin(), elements.end(),
                       [cible](const std::unique_ptr<ElementGrille>& e) { return e.get() == cible; }),
                   elements.end());

    return remboursement;
}


// Remet la partie à zéro : plus aucun élément, argent et statistiques de départ.
// Les gisements, qui appartiennent à la grille, restent en place.
void Usine::reinitialiser() {
    // 1. Arrêter tous les threads avant de détruire quoi que ce soit
    for (Machine* m : machines) {
        m->arreter();
    }

    // 2. Vider les listes, puis détruire les éléments (chaque destructeur libère sa case)
    machines.clear();
    generateurs.clear();
    convoyeurs.clear();
    stockages.clear();
    boutiques.clear();
    coutPaye.clear();
    elements.clear();

    // 3. Économie et statistiques de départ
    argent = ARGENT_DE_DEPART;
    compteurId = 0;
    cycle = 0;
    productionArchivee.clear();
    ventes.clear();
    chiffreAffaires = 0;
    historique.clear();

    // Deux fois : efface le cycle en cours ET le bilan du cycle précédent
    reseau.reinitialiserCycle();
    reseau.reinitialiserCycle();
}

void Usine::crediter(int montant) {
    if (montant > 0) {
        argent += montant;
    }
}


//--------------------------------------------------------------
//    Simulation
//--------------------------------------------------------------

// Météo : le soleil suit un cycle jour / nuit, le vent varie au hasard
void Usine::majMeteo() {
    const float pi = 3.14159265f;

    float soleil = std::sin(2.0f * pi * (cycle % 300) / 300.0f);   // un "jour" = 300 cycles (30 s)
    if (soleil < 0.0f) {
        soleil = 0.0f;                                              // nuit
    }

    float vent = 0.3f + 0.7f * (std::rand() % 100) / 100.0f;

    for (Generateur* g : generateurs) {
        if (auto* s = dynamic_cast<Solaire*>(g)) {
            s->setRendementMeteo(soleil);
        }
        else if (auto* e = dynamic_cast<Eolienne*>(g)) {
            e->setRendementMeteo(vent);
        }
    }
}

// Un conteneur récupère directement la production des machines qui le touchent :
// 1 produit par machine voisine et par cycle.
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

// Un conteneur dépose son contenu chez ses voisins qui en veulent :
//   - une machine dont c'est un ingrédient ;
//   - une boutique (vente) ;
//   - un convoyeur vide qui part du conteneur.
// 1 ressource par voisin et par cycle.
void Usine::deposerChezVoisins(Stockage* st) {
    Case* pos = st->getPos();
    if (pos == nullptr) return;

    for (Direction d : { Direction::HAUT, Direction::BAS, Direction::GAUCHE, Direction::DROITE }) {
        if (st->getStockage() <= 0) return;   // plus rien à donner

        Case* c = voisine(pos->getX(), pos->getY(), d);
        if (c == nullptr || c->getOccupant() == nullptr) continue;

        ElementGrille* voisin = c->getOccupant();
        Ressource res = st->getTypeRessource();
        bool donne = false;

        if (auto* machine = dynamic_cast<Machine*>(voisin)) {
            donne = machine->recevoir(res, 1);   // refusé si ce n'est pas un ingrédient
        }
        else if (auto* boutique = dynamic_cast<Boutique*>(voisin)) {
            donne = boutique->vendre(res, 1);
        }
        else if (auto* conv = dynamic_cast<Convoyeur*>(voisin)) {
            if (conv->getEntree() == pos) {      // seulement s'il part du conteneur
                donne = conv->charger(res);
            }
        }

        if (donne) {
            st->retirer(res, 1);
        }
    }
}

void Usine::encaisserVentes() {
    for (Boutique* b : boutiques) {
        int recette = b->encaisser(ventes);
        argent += recette;
        chiffreAffaires += recette;
    }
}

// Toutes les secondes, on note la production totale (on garde 30 s d'historique)
void Usine::releverProduction() {
    Releve r;
    r.cycle = cycle;
    for (Ressource res : { Ressource::fer, Ressource::noigrumes, Ressource::demi_capsule,
                           Ressource::bouton, Ressource::pokeball }) {
        r.totaux[res] = totalProduit(res);
    }

    historique.push_back(r);
    if (historique.size() > 31) {
        historique.pop_front();
    }
}

void Usine::avancerCycle() {
    if (cycle % 20 == 0) {
        majMeteo();                       // la météo change toutes les 2 s
    }

    // 1. Énergie
    reseau.reinitialiserCycle();
    for (Generateur* g : generateurs) {
        g->produire();
    }

    // 2. Nouveau cycle pour les convoyeurs : chaque objet pourra avancer d'une case
    for (Convoyeur* c : convoyeurs) {
        c->nouveauCycle();
    }

    // 3. Conteneurs
    for (Stockage* s : stockages) {
        collecterProductionVoisine(s);
        deposerChezVoisins(s);
    }

    // 4. Transport
    for (Convoyeur* c : convoyeurs) {
        c->transferer();
    }

    // 5. Ventes et statistiques
    encaisserVentes();
    if (cycle % 10 == 0) {
        releverProduction();
    }

    cycle++;
}


//--------------------------------------------------------------
//    Informations
//--------------------------------------------------------------

int Usine::getCycle() const {
    return cycle;
}

int Usine::getArgent() const {
    return argent;
}

int Usine::getNbElements() const {
    return static_cast<int>(elements.size());
}

const ReseauEnergie& Usine::getReseau() const {
    return reseau;
}

int Usine::totalProduit(Ressource r) const {
    int total = 0;

    auto it = productionArchivee.find(r);
    if (it != productionArchivee.end()) {
        total = it->second;
    }

    for (const Machine* m : machines) {
        if (m->getTypeSortie() == r) {
            total += m->getTotalProduit();
        }
    }
    return total;
}

int Usine::totalVendu(Ressource r) const {
    auto it = ventes.find(r);
    return (it == ventes.end()) ? 0 : it->second;
}

int Usine::getChiffreAffaires() const {
    return chiffreAffaires;
}

float Usine::energieProduite() const {
    float total = 0.0f;
    for (const Generateur* g : generateurs) {
        total += g->calculerProduction();
    }
    return total;
}

float Usine::energieConsommee() const {
    float total = 0.0f;
    for (const Machine* m : machines) {
        total += m->getConsoDerniereEtape();
    }
    return total;
}

float Usine::cadenceParMinute(Ressource r) const {
    if (historique.size() < 2) {
        return 0.0f;
    }

    const Releve& debut = historique.front();
    const Releve& fin = historique.back();

    float secondes = (fin.cycle - debut.cycle) * 0.1f;   // 1 cycle = 100 ms
    if (secondes <= 0.0f) {
        return 0.0f;
    }

    int produit = fin.totaux.at(r) - debut.totaux.at(r);
    return produit / secondes * 60.0f;
}
