# menu-sdl2

Menu initial pour application SDL2 (langage C) : fond gris/noir, police blanche, 4 boutons fonctionnels.

## Boutons du menu principal

- **Reprendre une partie** : rouvre l'écran de jeu du dernier mode sélectionné. Affiche un message s'il n'y a pas de partie en cours.
- **Modes de jeu** : propose 3 modes différents (Aventure, Arcade, Défi). Choisir un mode démarre une partie (écran factice à compléter).
- **Page d'informations** : ouvre une page interne à l'application (scène SDL2), avec un bouton Retour.
- **Quitter** : ferme l'application.

## Dépendances

- SDL2
- SDL2_ttf

Sous Debian/Ubuntu :

```bash
sudo apt install gcc libsdl2-dev libsdl2-ttf-dev
```

## Compilation

```bash
gcc -Wall -Wextra -o menu main.c $(sdl2-config --cflags --libs) -lSDL2_ttf
```

## Police

Le programme cherche une police TTF à plusieurs emplacements : `font.ttf` à côté de l'exécutable, DejaVu Sans (Linux), Arial / Segoe UI (Windows), Helvetica (macOS). Placez votre propre `font.ttf` à côté de l'exécutable pour utiliser votre police.

## Contrôles

- Souris : survol (bouton grisé éclairci) et clic
- Échap : retour au menu principal, ou quitter depuis le menu
