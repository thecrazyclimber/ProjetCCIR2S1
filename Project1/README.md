# Simulateur industriel Pokémon

Le joueur construit sa propre usine de Pokéballs sur une grille de 32 × 21 cases,
puis vend sa production pour financer de nouvelles machines.

## Structure du projet

Une famille de classes par paire `.hpp` / `.cpp`. Seuls `Affichage` et `Jeu`
utilisent SFML : tout le reste est du C++ standard.

```
Types.hpp              Énumérations : Elem, Ressource, Direction
Exceptions.hpp         SimulateurException et ses 4 sous-classes
ElementGrille.hpp      Classe mère abstraite de tout ce qui occupe une case

── Le monde ─────────────────────────────────────────────
Case.hpp / .cpp        Une case : position, gisement, occupant
Grille.hpp / .cpp      Tableau 2D de 32 × 21 cases

── Production ───────────────────────────────────────────
Recette.hpp / .cpp     Ingrédients -> produit (validée à la construction)
Machine.hpp / .cpp     Machine + Extracteur, Four, Presse, Assembleur (1 thread chacune)

── Énergie ──────────────────────────────────────────────
ReseauEnergie.hpp/.cpp Bilan d'énergie de chaque cycle (protégé par mutex)
Generateur.hpp / .cpp  Generateur + Solaire, Eolienne, Batterie

── Transport, stockage, vente ───────────────────────────
Convoyeur.hpp / .cpp   Transporte 1 ressource à la fois
Stockage.hpp / .cpp    Conteneur d'un seul type de ressource
Boutique.hpp / .cpp    Vend les produits contre de l'argent

── Moteur du jeu ────────────────────────────────────────
Usine.hpp / .cpp       Possède les éléments, construit, supprime,
                       fait avancer les cycles, tient les statistiques

── Interface [SFML] ─────────────────────────────────────
Affichage.hpp / .cpp   Dessin de la grille et du bandeau
Jeu.hpp / .cpp         Fenêtre, boucle principale, souris, clavier
main.cpp               Crée un Jeu et le lance

assets/                Images du jeu (64 × 64 px, fond transparent) :
                       bâtiments  : extracteur, four, presse, assembleur, conteneur, boutique,
                                    solaire, eolienne, batterie, convoyeur_droite/gauche/bas/haut
                       gisements  : gisement_fer, gisement_noigrumes
                       ressources : fer, noigrumes, bouton, pokeball (demi-capsule : rond rouge)
```

## Commandes

Clic gauche sur une case, puis une touche :

| Touche | Construit | Prix |
| --- | --- | --- |
| E | Extracteur (sur un gisement uniquement) | 50 $ |
| F | Four : fer -> bouton | 80 $ |
| P | Presse : noigrumes -> demi-capsule | 80 $ |
| A | Assembleur : 2 demi-capsules + 1 bouton -> Pokéball | 150 $ |
| C | Conteneur | 20 $ |
| M | Boutique | 100 $ |
| S / V / B | Solaire / Éolienne / Batterie | 60 / 70 / 120 $ |
| Flèches | Convoyeur dans cette direction (la sélection avance) | 2 $ |
| Suppr | Supprime l'élément (rembourse 50 %) | |
| R ou bouton « Carte vierge » | Détruit tout et remet l'argent à 1000 $ | |

Espace : pause. Échap : quitter. Argent de départ : 1000 $.
Au lancement, une chaîne complète est déjà construite (offerte) : elle sert d'exemple.

## Règles

- **Machines** (une étape toutes les 100 ms, dans leur propre thread) :
  - Extracteur : produit à l'infini tant qu'il est sur un gisement.
  - Four : doit préchauffer (0 -> 100 %) avant de cuire ; refroidit s'il n'a rien à cuire.
  - Presse : attend 3 lots d'ingrédients, puis presse les 3 d'un coup.
  - Assembleur : prend ses pièces, puis assemble en 5 étapes alimentées en énergie.
- **Conteneur** : prend définitivement le type de la première ressource reçue.
  À chaque cycle, il récupère la production des machines voisines et dépose son
  contenu dans les machines (si c'est un de leurs ingrédients), les boutiques et
  les convoyeurs voisins qui partent de lui.
- **Boutique** : achète tout ce qu'on lui apporte (Pokéball : 20 $).
- **Énergie** : le soleil suit un cycle jour / nuit de 30 s, le vent change toutes les 2 s.

## Exceptions

| Exception | Levée par | Quand |
| --- | --- | --- |
| `CaseOccupeeException` | `Case::setOccupant` | on construit sur une case prise |
| `RecetteInvalideException` | constructeur de `Recette` | recette incohérente |
| `ProductionImpossibleException` | `Usine::placerExtracteur` | pas de gisement sous la case |
| `FondsInsuffisantsException` | `Usine::verifierFonds` | pas assez d'argent |

Elles sont toutes attrapées dans `Jeu::traiterTouche` et affichées en rouge dans le bandeau.

## Images

`Affichage` charge les images de `assets/` au lancement. Un élément sans image
(ou dont l'image est introuvable) est dessiné en couleur avec sa lettre : le jeu
fonctionne même sans le dossier. Pour ajouter une image, la déposer dans `assets/`,
ajouter son nom dans `Affichage::chargerTextures()` et l'associer à un élément
dans `Affichage::textureElement()`.

## Compiler

- **Visual Studio** : ajouter tous les `.hpp` et `.cpp` de ce dossier au projet (C++17, SFML 3).
  Le dossier `assets/` doit être à côté du `.vcxproj` (c'est le répertoire de travail par défaut).
  Retirer les anciens fichiers `Stokage.hpp`, `Correct_Classe.hpp` et `classe.h`.
- **Ligne de commande** : `make` (voir le `Makefile`).
