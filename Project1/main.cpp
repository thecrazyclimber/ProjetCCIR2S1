#include <iostream>
#include "Grille.hpp"
#include <SFML/Graphics.hpp>

using namespace std;

int main() {



        // Création d'une fenêtre de 800x600 pixels
        sf::RenderWindow window(sf::VideoMode({ 800, 600 }), "Test SFML 3");

        // Création d'un cercle vert
        sf::CircleShape shape(100.f);
        shape.setFillColor(sf::Color::Green);

        // Boucle principale
        while (window.isOpen())
        {
            // Gestion des événements (nouvelle syntaxe SFML 3)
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

    

}