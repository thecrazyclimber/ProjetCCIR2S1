#include "Generateur.hpp"

//==============================================================
//    Generateur
//==============================================================


Generateur::Generateur(std::string id, Case* pos, ReseauEnergie* reseau, float productionNominale)
    : id(id), pos(pos), reseau(reseau), productionNominale(productionNominale) {

    if (pos != nullptr) {
        pos->setOccupant(this);   // se pose sur sa case (peut lever CaseOccupeeException)
    }
}

Generateur::~Generateur() {
    if (pos != nullptr && pos->getOccupant() == this) {
        pos->liberer();
    }
}


Elem Generateur::getTypeElem() const {
    return Elem::GENERATEUR;
}

const std::string& Generateur::getId() const {
    return id;
}

Case* Generateur::getPos() const {
    return pos;
}


void Generateur::produire() {
    if (reseau != nullptr) {
        reseau->ajouterProduction(calculerProduction());
    }
}


//==============================================================
//    Solaire
//==============================================================

Solaire::Solaire(std::string id, Case* pos, ReseauEnergie* reseau,
                 float productionNominale, float rendementMeteo)
    : Generateur(id, pos, reseau, productionNominale), rendementMeteo(rendementMeteo) {}

void Solaire::setRendementMeteo(float rendement) {
    if (rendement < 0.0f) rendement = 0.0f;   // nuit
    if (rendement > 1.0f) rendement = 1.0f;   // plein soleil
    rendementMeteo = rendement;
}

float Solaire::calculerProduction() const {
    return productionNominale * rendementMeteo;
}


//==============================================================
//    Eolienne
//==============================================================

Eolienne::Eolienne(std::string id, Case* pos, ReseauEnergie* reseau,
                   float productionNominale, float rendementMeteo)
    : Generateur(id, pos, reseau, productionNominale), rendementMeteo(rendementMeteo) {}

void Eolienne::setRendementMeteo(float rendement) {
    if (rendement < 0.0f) rendement = 0.0f;   // pas de vent
    if (rendement > 1.0f) rendement = 1.0f;   // vent maximal
    rendementMeteo = rendement;
}

float Eolienne::calculerProduction() const {
    return productionNominale * rendementMeteo;
}


//==============================================================
//    Batterie
//==============================================================

Batterie::Batterie(std::string id, Case* pos, ReseauEnergie* reseau, float productionNominale)
    : Generateur(id, pos, reseau, productionNominale) {}

float Batterie::calculerProduction() const {
    return productionNominale;   // énergie constante, sans aucune condition
}
