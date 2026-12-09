#pragma once
#include <string>

//==============================================================
//    Types.hpp
//    Énumérations partagées par tout le projet
//==============================================================


// Ce qui se trouve sur une case
enum class Elem {
    RESS_NAT,       // gisement libre (ressource naturelle)
    MACHINE,
    GENERATEUR,
    CONVOYEUR,
    CONTENEUR,
    BOUTIQUE,
    VIDE
};


// Toutes les ressources qui circulent dans l'usine
enum class Ressource {
    aucun,          // rien
    noigrumes,      // ressource naturelle
    fer,            // ressource naturelle
    demi_capsule,   // produit intermédiaire
    bouton,         // produit intermédiaire
    pokeball        // produit fini
};


// Sens de déplacement d'un convoyeur
enum class Direction {
    DROITE,
    BAS,
    GAUCHE,
    HAUT
};


//--------------------------------------------------------------
//    Noms lisibles (pour l'affichage)
//--------------------------------------------------------------

inline std::string nomRessource(Ressource r) {
    switch (r) {
    case Ressource::fer:          return "fer";
    case Ressource::noigrumes:    return "noigrumes";
    case Ressource::demi_capsule: return "demi-capsule";
    case Ressource::bouton:       return "bouton";
    case Ressource::pokeball:     return "pokeball";
    default:                      return "aucune";
    }
}

inline std::string nomDirection(Direction d) {
    switch (d) {
    case Direction::DROITE: return "droite";
    case Direction::GAUCHE: return "gauche";
    case Direction::BAS:    return "bas";
    default:                return "haut";
    }
}
