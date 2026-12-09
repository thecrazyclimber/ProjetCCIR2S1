#pragma once
#include <string>
#include "Case.hpp"
#include "ReseauEnergie.hpp"

//==============================================================
//    Generateur.hpp
//    Moyens de production d'énergie :
//      Generateur (abstrait)
//       ├── Solaire   : dépend du soleil (cycle jour / nuit)
//       ├── Eolienne  : dépend du vent
//       └── Batterie  : production constante
//==============================================================


class Generateur : public ElementGrille {
protected:
    std::string id;
    Case* pos;
    ReseauEnergie* reseau;
    float productionNominale;

public:
    Generateur(std::string id, Case* pos, ReseauEnergie* reseau, float productionNominale);
    ~Generateur() override;

    Elem getTypeElem() const override;   // Elem::GENERATEUR
    const std::string& getId() const;
    Case* getPos() const;

    virtual float calculerProduction() const = 0;
    void produire();                      // ajoute calculerProduction() au réseau
};


//--------------------------------------------------------------

class Solaire : public Generateur {
private:
    float rendementMeteo;   // 0 = nuit, 1 = plein soleil

public:
    Solaire(std::string id, Case* pos, ReseauEnergie* reseau,
            float productionNominale, float rendementMeteo = 1.0f);

    void setRendementMeteo(float rendement);
    float calculerProduction() const override;   // productionNominale * rendementMeteo
};


//--------------------------------------------------------------

class Eolienne : public Generateur {
private:
    float rendementMeteo;   // 0 = pas de vent, 1 = vent maximal

public:
    Eolienne(std::string id, Case* pos, ReseauEnergie* reseau,
             float productionNominale, float rendementMeteo = 1.0f);

    void setRendementMeteo(float rendement);
    float calculerProduction() const override;   // productionNominale * rendementMeteo
};


//--------------------------------------------------------------

class Batterie : public Generateur {
public:
    Batterie(std::string id, Case* pos, ReseauEnergie* reseau, float productionNominale);

    float calculerProduction() const override;   // toujours productionNominale
};
