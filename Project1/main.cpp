#include <iostream>
#include <thread>
#include <chrono>
#include "Grille.hpp"
<<<<<<< Updated upstream
#include <SFML/Graphics.hpp>
=======
#include "ReseauEnergie.hpp"
#include "Recette.hpp"
#include "Machine.hpp"
#include "Generateur.hpp"
#include "Convoyeur.hpp"
#include "Stokage.hpp"
>>>>>>> Stashed changes

using namespace std;

// Petit test : Extracteur (fer) -> Convoyeur -> Four (fer -> demi_capsule) -> Convoyeur -> Stockage
int main() {
<<<<<<< Updated upstream



        // CrÈation d'une fenÍtre de 800x600 pixels
        sf::RenderWindow window(sf::VideoMode({ 800, 600 }), "Test SFML 3");

        // CrÈation d'un cercle vert
        sf::CircleShape shape(100.f);
        shape.setFillColor(sf::Color::Green);

        // Boucle principale
        while (window.isOpen())
        {
            // Gestion des ÈvÈnements (nouvelle syntaxe SFML 3)
            while (const std::optional event = window.pollEvent())
            {
                if (event->is<sf::Event::Closed>())
                    window.close();
            }

            window.clear();
            window.draw(shape);
            window.display();
        }

        return 0;

    //Grille grille;
    //for (int x = 0; x < LARGEUR; x++) {
    //    for (int y = 0; y < LONGUEUR; y++) {
    //        grille.getCase(x, y).setType(Elem::CONTENEUR);
    //    }
    //}
    //grille.print();
=======
    Grille grille;
    ReseauEnergie reseau;
>>>>>>> Stashed changes

    // Gisement de fer en (1, 1)
    grille.getCase(1, 1).setGisement(Ressource::fer);

    // Recettes
    Recette extractionFer("R_FER", "Extraction fer", {}, Ressource::fer, 1, 1.0f);
    Recette fonteCapsule("R_CAPSULE", "Demi-capsule", { {Ressource::fer, 1} }, Ressource::demi_capsule, 1, 2.0f);

    // √âl√©ments pos√©s sur la grille
    Solaire panneau("SOL_1", &grille.getCase(0, 0), &reseau, 20.0f);
    Extracteur extracteur("EXT_1", &grille.getCase(1, 1), 1.0f, extractionFer, &reseau, Ressource::fer);
    Four four("FOUR_1", &grille.getCase(3, 1), 1.0f, fonteCapsule, &reseau);
    Stockage stock(Ressource::demi_capsule, 50);
    grille.getCase(5, 1).setOccupant(&stock);

    Convoyeur c1(&grille.getCase(2, 1), &grille.getCase(1, 1), &grille.getCase(3, 1), Direction::DROITE);
    Convoyeur c2(&grille.getCase(4, 1), &grille.getCase(3, 1), &grille.getCase(5, 1), Direction::DROITE);

    extracteur.demarrer();
    four.demarrer();

    // Boucle de simulation : 30 cycles
    for (int cycle = 0; cycle < 30; cycle++) {
        reseau.reinitialiserCycle();
        panneau.produire();
        c1.transferer();
        c2.transferer();
        this_thread::sleep_for(chrono::milliseconds(100));
    }

    extracteur.arreter();
    four.arreter();

    grille.print();
    cout << "Demi-capsules stockees : " << stock.getStockage() << endl;
    return 0;
}
