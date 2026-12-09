#pragma once
#include "Types.hpp"

//==============================================================
//    ElementGrille.hpp
//    Classe mère abstraite de tout ce qui peut occuper une case :
//    Machine, Generateur, Convoyeur, Stockage, Boutique.
//==============================================================

class ElementGrille {
public:
    virtual ~ElementGrille() = default;

    virtual Elem getTypeElem() const = 0;   // chaque sous-classe dit ce qu'elle est
};
