#include "jeu.h"

#include <stdio.h>

static int echecs = 0;

#define VERIFIER(cond) do { \
    if (!(cond)) { \
        printf("ÉCHEC ligne %d : %s\n", __LINE__, #cond); \
        echecs++; \
    } \
} while (0)

static void test_initialisation(void) {
    Partie p;
    partie_initialiser(&p, MODE_AVENTURE);
    VERIFIER(p.nb_cases_zone[PROPRIAIRE_J1] == 3);
    VERIFIER(p.nb_cases_zone[PROPRIAIRE_J2] == 0);
    VERIFIER(p.couleur_zone[PROPRIAIRE_J1] == 0);
    VERIFIER(p.proprietaire[0][0] == PROPRIAIRE_J1);
    VERIFIER(p.proprietaire[0][1] == PROPRIAIRE_J1);
    VERIFIER(p.proprietaire[1][1] == PROPRIAIRE_J1);
    VERIFIER(p.tour == PROPRIAIRE_J1);
    VERIFIER(!p.termine);

    partie_initialiser(&p, MODE_ARCADE);
    VERIFIER(p.nb_cases_zone[PROPRIAIRE_J1] == 3);
    VERIFIER(p.nb_cases_zone[PROPRIAIRE_J2] == 3);
    VERIFIER(p.couleur_zone[PROPRIAIRE_J2] == 1);
    VERIFIER(p.proprietaire[2][4] == PROPRIAIRE_J2);
    VERIFIER(p.proprietaire[3][3] == PROPRIAIRE_J2);
    VERIFIER(p.proprietaire[3][4] == PROPRIAIRE_J2);
}

static void test_coups_invalides(void) {
    Partie p;
    char msg[160];
    partie_initialiser(&p, MODE_AVENTURE);
    VERIFIER(!coup_valide(&p, PROPRIAIRE_J1, 0, msg, sizeof(msg)));
    VERIFIER(coup_valide(&p, PROPRIAIRE_J1, 1, msg, sizeof(msg)));

    for (int l = 0; l < TAILLE_GRILLE; l++) {
        for (int c = 0; c < TAILLE_GRILLE; c++) {
            p.couleur[l][c] = 0;
        }
    }
    VERIFIER(!coup_valide(&p, PROPRIAIRE_J1, 3, msg, sizeof(msg)));
}

static void test_absorption(void) {
    Partie p;
    partie_initialiser(&p, MODE_AVENTURE);
    jouer_coup(&p, PROPRIAIRE_J1, 1);
    VERIFIER(p.nb_cases_zone[PROPRIAIRE_J1] == 6);
    VERIFIER(p.proprietaire[1][0] == PROPRIAIRE_J1);
    VERIFIER(p.proprietaire[0][2] == PROPRIAIRE_J1);
    VERIFIER(p.proprietaire[2][0] == PROPRIAIRE_J1);
    VERIFIER(p.proprietaire[2][4] == PROPRIAIRE_LIBRE);
    VERIFIER(p.couleur_zone[PROPRIAIRE_J1] == 1);
    VERIFIER(!p.termine);
}

static void test_cascade_et_victoire(void) {
    Partie p;
    partie_initialiser(&p, MODE_AVENTURE);
    for (int l = 0; l < TAILLE_GRILLE; l++) {
        for (int c = 0; c < TAILLE_GRILLE; c++) {
            p.couleur[l][c] = 1;
        }
    }
    p.couleur[0][0] = 0;
    p.couleur[0][1] = 0;
    p.couleur[1][1] = 0;
    p.couleur_zone[PROPRIAIRE_J1] = 0;
    jouer_coup(&p, PROPRIAIRE_J1, 1);
    VERIFIER(p.nb_cases_zone[PROPRIAIRE_J1] == 25);
    VERIFIER(p.termine);
    VERIFIER(p.gagnant == PROPRIAIRE_J1);
}

static void test_capture(void) {
    Partie p;
    partie_initialiser(&p, MODE_ARCADE);
    for (int l = 0; l < TAILLE_GRILLE; l++) {
        for (int c = 0; c < TAILLE_GRILLE; c++) {
            p.couleur[l][c] = 1;
            p.proprietaire[l][c] = PROPRIAIRE_LIBRE;
        }
    }
    p.proprietaire[0][0] = PROPRIAIRE_J1;
    p.couleur[0][0] = 0;
    p.proprietaire[4][4] = PROPRIAIRE_J2;
    p.couleur[4][4] = 1;
    p.couleur_zone[PROPRIAIRE_J1] = 0;
    p.couleur_zone[PROPRIAIRE_J2] = 1;
    p.nb_cases_zone[PROPRIAIRE_J1] = 1;
    p.nb_cases_zone[PROPRIAIRE_J2] = 1;
    p.tour = PROPRIAIRE_J1;
    p.termine = 0;
    jouer_coup(&p, PROPRIAIRE_J1, 1);
    VERIFIER(p.nb_cases_zone[PROPRIAIRE_J1] == 25);
    VERIFIER(p.nb_cases_zone[PROPRIAIRE_J2] == 0);
    VERIFIER(p.termine);
    VERIFIER(p.gagnant == PROPRIAIRE_J1);
}

static void test_face_a_face(void) {
    Partie p;
    char msg[160];
    partie_initialiser(&p, MODE_DEFI);
    VERIFIER(coup_valide(&p, PROPRIAIRE_J1, 1, msg, sizeof(msg)));
    jouer_coup(&p, PROPRIAIRE_J1, 1);
    VERIFIER(p.tour == PROPRIAIRE_J2);
    VERIFIER(!coup_valide(&p, PROPRIAIRE_J1, 2, msg, sizeof(msg)));
    int nb = p.nb_cases_zone[PROPRIAIRE_J1];
    jouer_coup(&p, PROPRIAIRE_J1, 2);
    VERIFIER(p.nb_cases_zone[PROPRIAIRE_J1] == nb);
    VERIFIER(p.tour == PROPRIAIRE_J2);
}

static void test_ia(void) {
    Partie p;
    partie_initialiser(&p, MODE_ARCADE);
    jouer_coup(&p, PROPRIAIRE_J1, 1);
    VERIFIER(p.tour == PROPRIAIRE_J2);
    int c = ia_choisir_couleur(&p);
    VERIFIER(c >= 0 && c < NB_COULEURS);
    VERIFIER(c != p.couleur_zone[PROPRIAIRE_J2]);
    int avant = p.nb_cases_zone[PROPRIAIRE_J2];
    jouer_coup(&p, PROPRIAIRE_J2, c);
    VERIFIER(p.nb_cases_zone[PROPRIAIRE_J2] >= avant);
    VERIFIER(p.tour == PROPRIAIRE_J1 || p.termine);
}

int main(void) {
    test_initialisation();
    test_coups_invalides();
    test_absorption();
    test_cascade_et_victoire();
    test_capture();
    test_face_a_face();
    test_ia();
    if (echecs == 0) {
        printf("Tous les tests passent.\n");
        return 0;
    }
    printf("%d test(s) en échec.\n", echecs);
    return 1;
}
