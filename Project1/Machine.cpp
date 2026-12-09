#include <algorithm>
#include <chrono>
#include "Machine.hpp"

//==============================================================
//    Machine
//==============================================================


Machine::Machine(std::string id, Case* pos, float conso, Recette recette, ReseauEnergie* reseau)
    : id(id), pos(pos), conso(conso), recette(recette), reseau(reseau),
      actif(false), stockSortie(0), totalProduit(0),
      energieEtape(0.0f), consoDerniereEtape(0.0f) {

    if (pos != nullptr) {
        pos->setOccupant(this);   // se pose sur sa case (peut lever CaseOccupeeException)
    }
}

Machine::~Machine() {
    arreter();   // on attend la fin du thread avant de détruire la machine

    if (pos != nullptr && pos->getOccupant() == this) {
        pos->liberer();
    }
}


// ---------- Informations ----------

Elem Machine::getTypeElem() const {
    return Elem::MACHINE;
}

const std::string& Machine::getId() const {
    return id;
}

Case* Machine::getPos() const {
    return pos;
}

int Machine::getStockSortie() const {
    std::lock_guard<std::mutex> verrou(mtx);
    return stockSortie;
}

int Machine::getStockEntree(Ressource res) const {
    std::lock_guard<std::mutex> verrou(mtx);
    auto it = stockEntree.find(res);
    return (it == stockEntree.end()) ? 0 : it->second;
}

int Machine::getTotalProduit() const {
    return totalProduit;
}

float Machine::getConsoDerniereEtape() const {
    return consoDerniereEtape;
}

const Recette& Machine::getRecette() const {
    return recette;
}

Ressource Machine::getTypeSortie() const {
    return recette.getSortie();
}

std::string Machine::getEtat() const {
    return peutProd() ? "prete" : "en attente";
}


// ---------- Échanges avec les convoyeurs et les conteneurs ----------

// N'accepte que les ingrédients de la recette, dans la limite de CAPACITE_MAX
bool Machine::recevoir(Ressource res, int quantite) {
    if (quantite <= 0) return false;
    if (recette.getEntrees().count(res) == 0) return false;   // pas un ingrédient de la recette

    std::lock_guard<std::mutex> verrou(mtx);

    if (stockEntree[res] + quantite > CAPACITE_MAX) return false;
    stockEntree[res] += quantite;
    return true;
}

// Donne 1 produit fini s'il y en a
bool Machine::prelever(Ressource& res) {
    std::lock_guard<std::mutex> verrou(mtx);

    if (stockSortie <= 0) return false;
    stockSortie--;
    res = getTypeSortie();
    return true;
}


// ---------- Outils de production ----------

bool Machine::peutProduireLots(int nbLots) const {
    std::lock_guard<std::mutex> verrou(mtx);

    for (const auto& [ingredient, quantite] : recette.getEntrees()) {
        auto it = stockEntree.find(ingredient);
        int disponible = (it == stockEntree.end()) ? 0 : it->second;

        if (disponible < quantite * nbLots) {
            return false;   // pas assez de cet ingrédient
        }
    }

    // Il faut aussi de la place pour le résultat
    return stockSortie + recette.getQuantiteSortie() * nbLots <= CAPACITE_MAX;
}

void Machine::consommerLots(int nbLots) {
    std::lock_guard<std::mutex> verrou(mtx);

    for (const auto& [ingredient, quantite] : recette.getEntrees()) {
        stockEntree[ingredient] -= quantite * nbLots;
    }
}

void Machine::ajouterSortie(int quantite) {
    std::lock_guard<std::mutex> verrou(mtx);

    stockSortie += quantite;
    totalProduit += quantite;
}

bool Machine::demanderEnergie(float quantite) {
    bool obtenue = (reseau == nullptr) || reseau->consommer(quantite);

    if (obtenue) {
        energieEtape += quantite;   // on additionne tout ce que l'étape a consommé
    }
    return obtenue;
}


// ---------- Production standard (1 lot) ----------

bool Machine::peutProd() const {
    return peutProduireLots(1);
}

void Machine::consomme() {
    consommerLots(1);
}

void Machine::produit() {
    ajouterSortie(recette.getQuantiteSortie());
}

// Comportement par défaut : si tout est prêt, on produit en une seule étape
void Machine::etapeProduction() {
    if (!peutProd()) return;

    float energie = conso + recette.getEnergieRequise();
    if (!demanderEnergie(energie)) return;

    consomme();
    produit();
}


// ---------- Thread ----------

// Tourne dans le thread de la machine tant qu'elle est active
void Machine::boucleProduction() {
    while (actif) {
        energieEtape = 0.0f;
        etapeProduction();   // appel virtuel : chaque machine fait SON travail
        consoDerniereEtape = energieEtape;   // publié pour l'affichage
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
    }
}

void Machine::demarrer() {
    if (actif) return;   // déjà démarrée
    actif = true;
    worker = std::thread(&Machine::boucleProduction, this);
}

void Machine::arreter() {
    actif = false;
    if (worker.joinable()) {
        worker.join();   // attend que la boucle se termine
    }
}


//==============================================================
//    Extracteur
//==============================================================

Extracteur::Extracteur(std::string id, Case* pos, float conso, Recette recette,
                       ReseauEnergie* reseau, Ressource ressourceExtraite)
    : Machine(id, pos, conso, recette, reseau), ressourceExtraite(ressourceExtraite) {}

// Chaque sous-classe arrête le thread dans SON destructeur :
// sinon le thread pourrait appeler une méthode d'un objet à moitié détruit.
Extracteur::~Extracteur() {
    arreter();
}

Ressource Extracteur::getTypeSortie() const {
    return ressourceExtraite;
}

std::string Extracteur::getEtat() const {
    if (pos == nullptr || pos->getGisement() != ressourceExtraite) {
        return "hors gisement";
    }
    return peutProd() ? "extraction" : "sortie pleine";
}

// Pas d'ingrédient : il faut juste être posé sur le bon gisement et avoir de la place
bool Extracteur::peutProd() const {
    if (pos == nullptr || pos->getGisement() != ressourceExtraite) {
        return false;
    }

    std::lock_guard<std::mutex> verrou(mtx);
    return stockSortie < CAPACITE_MAX;
}

void Extracteur::consomme() {
    // La ressource naturelle est infinie : rien à retirer
}

void Extracteur::produit() {
    ajouterSortie(1);
}


//==============================================================
//    Four : préchauffage avant cuisson
//==============================================================
// Tant qu'il a des ingrédients, le four chauffe (en consommant de l'énergie).
// Il ne cuit qu'une fois chaud. Sans rien à cuire, il refroidit doucement.

Four::Four(std::string id, Case* pos, float conso, Recette recette, ReseauEnergie* reseau)
    : Machine(id, pos, conso, recette, reseau), temperature(0) {}

Four::~Four() {
    arreter();
}

int Four::getTemperature() const {
    return temperature;
}

std::string Four::getEtat() const {
    std::string t = std::to_string(temperature) + " %";

    if (temperature >= TEMPERATURE_CUISSON) {
        return "cuisson (" + t + ")";
    }
    if (peutProd()) {
        return "prechauffage (" + t + ")";
    }
    return "en attente, refroidit (" + t + ")";
}

void Four::etapeProduction() {
    // 1. Rien à cuire : le four refroidit
    if (!peutProd()) {
        temperature = std::max(0, temperature - REFROIDISSEMENT);
        return;
    }

    // 2. Pas encore chaud : il chauffe
    if (temperature < TEMPERATURE_CUISSON) {
        if (demanderEnergie(conso)) {
            temperature = std::min(TEMPERATURE_CUISSON, temperature + CHAUFFE_PAR_ETAPE);
        }
        return;
    }

    // 3. Chaud : il cuit un lot
    if (demanderEnergie(conso + recette.getEnergieRequise())) {
        consomme();
        produit();
    }
}


//==============================================================
//    Presse : production par lots de 3
//==============================================================
// La presse attend d'avoir les ingrédients de 3 lots,
// puis les presse tous en une seule fois.

Presse::Presse(std::string id, Case* pos, float conso, Recette recette, ReseauEnergie* reseau)
    : Machine(id, pos, conso, recette, reseau) {}

Presse::~Presse() {
    arreter();
}

std::string Presse::getEtat() const {
    // Nombre de lots complets déjà en stock
    int lots = TAILLE_LOT;
    for (const auto& [ingredient, quantite] : recette.getEntrees()) {
        lots = std::min(lots, getStockEntree(ingredient) / quantite);
    }
    return "lot " + std::to_string(lots) + " / " + std::to_string(TAILLE_LOT);
}

void Presse::etapeProduction() {
    if (!peutProduireLots(TAILLE_LOT)) return;   // on attend un lot complet

    float energie = conso + recette.getEnergieRequise() * TAILLE_LOT;
    if (!demanderEnergie(energie)) return;

    consommerLots(TAILLE_LOT);
    ajouterSortie(recette.getQuantiteSortie() * TAILLE_LOT);
}


//==============================================================
//    Assembleur : assemblage en plusieurs étapes
//==============================================================
// 1re étape : les pièces sont prises dans le stock d'entrée.
// Puis NB_ETAPES étapes alimentées en énergie ; sans énergie, l'assemblage
// est mis en pause (les pièces restent dans la machine).

Assembleur::Assembleur(std::string id, Case* pos, float conso, Recette recette, ReseauEnergie* reseau)
    : Machine(id, pos, conso, recette, reseau), enCours(false), progression(0) {}

Assembleur::~Assembleur() {
    arreter();
}

std::string Assembleur::getEtat() const {
    if (enCours) {
        return "assemblage " + std::to_string(progression) + " / " + std::to_string(NB_ETAPES);
    }
    return "attend ses pieces";
}

void Assembleur::etapeProduction() {
    // 1. Mise en place des pièces
    if (!enCours) {
        if (!peutProd()) return;
        consomme();
        enCours = true;
        progression = 0;
        return;
    }

    // 2. Une étape d'assemblage (si le réseau fournit l'énergie)
    float energie = conso + recette.getEnergieRequise() / NB_ETAPES;
    if (!demanderEnergie(energie)) return;

    progression++;

    // 3. Assemblage terminé
    if (progression >= NB_ETAPES) {
        produit();
        enCours = false;
        progression = 0;
    }
}
