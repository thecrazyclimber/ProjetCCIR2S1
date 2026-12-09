#include "Boutique.hpp"

//==============================================================
//    Boutique
//==============================================================


Boutique::Boutique(std::string id, Case* pos)
    : id(id), pos(pos), caisse(0) {

    if (pos != nullptr) {
        pos->setOccupant(this);   // se pose sur sa case (peut lever CaseOccupeeException)
    }
}

Boutique::~Boutique() {
    if (pos != nullptr && pos->getOccupant() == this) {
        pos->liberer();
    }
}


Elem Boutique::getTypeElem() const {
    return Elem::BOUTIQUE;
}

const std::string& Boutique::getId() const {
    return id;
}

Case* Boutique::getPos() const {
    return pos;
}


// Prix d'achat par la boutique (en $) : plus le produit est élaboré, plus il rapporte
int Boutique::prixDeVente(Ressource r) {
    switch (r) {
    case Ressource::fer:          return 1;
    case Ressource::noigrumes:    return 1;
    case Ressource::demi_capsule: return 5;
    case Ressource::bouton:       return 4;
    case Ressource::pokeball:     return 20;
    default:                      return 0;
    }
}


bool Boutique::vendre(Ressource r, int quantite) {
    if (r == Ressource::aucun || quantite <= 0) return false;

    caisse += prixDeVente(r) * quantite;
    ventes[r] += quantite;
    return true;
}

int Boutique::encaisser(std::map<Ressource, int>& totalVentes) {
    for (const auto& [ressource, quantite] : ventes) {
        totalVentes[ressource] += quantite;
    }
    ventes.clear();

    int argent = caisse;
    caisse = 0;
    return argent;
}
