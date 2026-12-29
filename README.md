# menu-sdl2

Jeu de grille SDL2 en C : menu initial (fond gris/noir, police blanche) et grille 5×5 interactive à 4 couleurs.

## Menu principal

- **Reprendre une partie** : rouvre la partie en cours (dernier mode sélectionné).
- **Modes de jeu** : lance une partie en solo, contre une IA ou en face à face.
- **Page d'informations** : page interne à l'application.
- **Quitter** : ferme l'application.

## Règles du jeu

Grille 5×5 à 4 couleurs (A, B, C, D), reprise de l'exemple fourni. Chaque joueur possède une **zone** de cases (bordure blanche pour le joueur 1, noire pour le joueur 2 / l'IA).

À chaque tour :
1. Choisis une couleur avec les boutons **A, B, C, D**.
2. Clique une case de la grille pour valider : **toute ta zone prend cette couleur**, puis elle **absorbe en cascade les cases voisines (4 directions) de cette couleur**, y compris les cases adverses (capture).

Couleur absente de la grille ou identique à la couleur de ta zone → message d'erreur, tu retentes.

### Modes de jeu

- **Aventure (solo)** : ta zone de départ = les 3 cases grisées de l'exemple (haut gauche). Tu gagnes quand ta zone couvre toute la grille.
- **Arcade (contre IA)** : l'IA a sa zone (3 cases en bas à droite) et joue après toi, en choisissant la couleur qui maximise sa zone.
- **Défi (face à face)** : deux joueurs alternent les tours sur la même souris, chacun avec sa zone.

En fin de partie (zone adverse éliminée, grille entièrement couverte ou plus de coup possible), le gagnant est celui qui contrôle le plus de cases.

## Structure du code

- `main.c` : interface SDL2 (menu, scènes, grille, boutons)
- `jeu.h` / `jeu.c` : logique de jeu pure, sans SDL (initialisation, validation des coups, absorption, captures, IA)
- `test_jeu.c` : tests unitaires de la logique

## Dépendances

- SDL2
- SDL2_ttf

Sous Debian/Ubuntu :

```bash
sudo apt install gcc libsdl2-dev libsdl2-ttf-dev
```

## Compilation

```bash
gcc -Wall -Wextra -o menu main.c jeu.c $(sdl2-config --cflags --libs) -lSDL2_ttf
```

## Tests de la logique de jeu

```bash
gcc -Wall -Wextra -o test_jeu test_jeu.c jeu.c && ./test_jeu
```

## Police

Le programme cherche une police TTF à plusieurs emplacements : `font.ttf` à côté de l'exécutable, DejaVu Sans (Linux), Arial / Segoe UI (Windows), Helvetica (macOS). Placez votre propre `font.ttf` à côté de l'exécutable pour utiliser votre police.

## Contrôles

- Souris : boutons du menu, boutons de couleur A–D, cases de la grille
- Échap : retour au menu principal, ou quitter depuis le menu
