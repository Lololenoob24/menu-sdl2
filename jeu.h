#ifndef JEU_H
#define JEU_H

#include <stddef.h>

#define TAILLE_GRILLE 5
#define NB_COULEURS 4

#define PROPRIAIRE_LIBRE 0
#define PROPRIAIRE_J1 1
#define PROPRIAIRE_J2 2

typedef enum {
    MODE_AVENTURE = 0,
    MODE_ARCADE = 1,
    MODE_DEFI = 2,
    NB_MODES = 3
} ModeJeu;

typedef struct {
    int couleur[TAILLE_GRILLE][TAILLE_GRILLE];
    int proprietaire[TAILLE_GRILLE][TAILLE_GRILLE];
    int couleur_zone[3];
    int nb_cases_zone[3];
    int tour;
    int couleur_choisie;
    int mode;
    int termine;
    int gagnant;
    char message[160];
} Partie;

void partie_initialiser(Partie *p, int mode);
int couleur_jouable(const Partie *p, int joueur, int couleur);
int coup_valide(const Partie *p, int joueur, int couleur, char *message, size_t taille);
int a_coup_valide(const Partie *p, int joueur);
void jouer_coup(Partie *p, int joueur, int couleur);
int ia_choisir_couleur(const Partie *p);

#endif
