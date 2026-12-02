#include <chrono>
#include "Machine.hpp"

//=============================== Machine =====================================

Machine::Machine(std::string id, Case* pos, float conso, Recette recette, ReseauEnergie* reseau)
    : id(id), pos(pos), conso(conso), recette(recette), reseau(reseau),
      actif(false), stockSortie(0) {
    if (pos != nullptr) {
        pos->setOccupant(this);   // la machine se pose sur sa case
    }
}

Machine::~Machine() {
    arreter();   // on attend la fin du thread avant de détruire la machine
    if (pos != nullptr && pos->getOccupant() == this) {
        pos->liberer();
    }
}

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

Ressource Machine::getTypeSortie() const {
    return recette.getSortie();
}


// ---------- Échanges avec les convoyeurs ----------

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


// ---------- Production ----------

// Assez d'ingrédients pour la recette et de la place pour le résultat ?
bool Machine::peutProd() const {
    std::lock_guard<std::mutex> verrou(mtx);
    for (const auto& [ingredient, quantite] : recette.getEntrees()) {
        auto it = stockEntree.find(ingredient);
        if (it == stockEntree.end() || it->second < quantite) {
            return false;
        }
    }
    return stockSortie + recette.getQuantiteSortie() <= CAPACITE_MAX;
}

// Retire les ingrédients de la recette
void Machine::consomme() {
    std::lock_guard<std::mutex> verrou(mtx);
    for (const auto& [ingredient, quantite] : recette.getEntrees()) {
        stockEntree[ingredient] -= quantite;
    }
}

// Ajoute le résultat de la recette
void Machine::produit() {
    std::lock_guard<std::mutex> verrou(mtx);
    stockSortie += recette.getQuantiteSortie();
}

// Tourne dans le thread de la machine tant qu'elle est active
void Machine::boucleProduction() {
    while (actif) {
        if (peutProd()) {
            float energie = conso + recette.getEnergieRequise();
            if (reseau == nullptr || reseau->consommer(energie)) {
                consomme();
                produit();
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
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


//=============================== Extracteur =====================================

Extracteur::Extracteur(std::string id, Case* pos, float conso, Recette recette,
    ReseauEnergie* reseau, Ressource ressourceExtraite)
    : Machine(id, pos, conso, recette, reseau), ressourceExtraite(ressourceExtraite) {}

Ressource Extracteur::getTypeSortie() const {
    return ressourceExtraite;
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
    std::lock_guard<std::mutex> verrou(mtx);
    stockSortie += 1;
}


//=============================== Four =====================================

Four::Four(std::string id, Case* pos, float conso, Recette recette, ReseauEnergie* reseau)
    : Machine(id, pos, conso, recette, reseau) {}

void Four::produit() {
    // Transformation simple (ex. fer -> demi_capsule) : comportement standard de la recette
    Machine::produit();
}


//=============================== Assembleur =====================================

Assembleur::Assembleur(std::string id, Case* pos, float conso, Recette recette, ReseauEnergie* reseau)
    : Machine(id, pos, conso, recette, reseau) {}

void Assembleur::produit() {
    // Assemblage (ex. 2 demi_capsule + 1 bouton -> pokeball) : comportement standard de la recette
    Machine::produit();
}
