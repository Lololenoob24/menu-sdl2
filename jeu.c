#include "jeu.h"

#include <stdio.h>
#include <string.h>

static const int GRILLE_EXEMPLE[TAILLE_GRILLE][TAILLE_GRILLE] = {
    {0, 0, 1, 2, 3},
    {1, 0, 2, 2, 0},
    {1, 3, 3, 0, 1},
    {2, 2, 0, 1, 1},
    {3, 0, 1, 2, 0}
};

static const int ZONE_J1[3][2] = {{0, 0}, {0, 1}, {1, 1}};
static const int ZONE_J2[3][2] = {{2, 4}, {3, 3}, {3, 4}};

static void compter_zones(Partie *p) {
    p->nb_cases_zone[PROPRIAIRE_J1] = 0;
    p->nb_cases_zone[PROPRIAIRE_J2] = 0;
    for (int l = 0; l < TAILLE_GRILLE; l++) {
        for (int c = 0; c < TAILLE_GRILLE; c++) {
            int o = p->proprietaire[l][c];
            if (o == PROPRIAIRE_J1 || o == PROPRIAIRE_J2) {
                p->nb_cases_zone[o]++;
            }
        }
    }
}

void partie_initialiser(Partie *p, int mode) {
    memset(p, 0, sizeof(*p));
    p->mode = mode;
    p->tour = PROPRIAIRE_J1;
    p->couleur_choisie = -1;
    for (int l = 0; l < TAILLE_GRILLE; l++) {
        for (int c = 0; c < TAILLE_GRILLE; c++) {
            p->couleur[l][c] = GRILLE_EXEMPLE[l][c];
            p->proprietaire[l][c] = PROPRIAIRE_LIBRE;
        }
    }
    for (int i = 0; i < 3; i++) {
        p->proprietaire[ZONE_J1[i][0]][ZONE_J1[i][1]] = PROPRIAIRE_J1;
    }
    p->couleur_zone[PROPRIAIRE_J1] = GRILLE_EXEMPLE[0][0];
    if (mode != MODE_AVENTURE) {
        for (int i = 0; i < 3; i++) {
            p->proprietaire[ZONE_J2[i][0]][ZONE_J2[i][1]] = PROPRIAIRE_J2;
        }
        p->couleur_zone[PROPRIAIRE_J2] = GRILLE_EXEMPLE[2][4];
    }
    compter_zones(p);
    p->message[0] = '\0';
}

int couleur_jouable(const Partie *p, int joueur, int couleur) {
    if (couleur < 0 || couleur >= NB_COULEURS) return 0;
    if (couleur == p->couleur_zone[joueur]) return 0;
    for (int l = 0; l < TAILLE_GRILLE; l++) {
        for (int c = 0; c < TAILLE_GRILLE; c++) {
            if (p->couleur[l][c] == couleur) return 1;
        }
    }
    return 0;
}

int coup_valide(const Partie *p, int joueur, int couleur, char *message, size_t taille) {
    if (p->termine) {
        snprintf(message, taille, "Partie terminée.");
        return 0;
    }
    if (joueur != p->tour) {
        snprintf(message, taille, "Ce n'est pas ton tour.");
        return 0;
    }
    if (couleur < 0 || couleur >= NB_COULEURS) {
        snprintf(message, taille, "Couleur invalide.");
        return 0;
    }
    int existe = 0;
    for (int l = 0; l < TAILLE_GRILLE; l++) {
        for (int c = 0; c < TAILLE_GRILLE; c++) {
            if (p->couleur[l][c] == couleur) existe = 1;
        }
    }
    if (!existe) {
        snprintf(message, taille, "Couleur absente de la grille.");
        return 0;
    }
    if (couleur == p->couleur_zone[joueur]) {
        snprintf(message, taille, "Couleur déjà celle de ta zone.");
        return 0;
    }
    message[0] = '\0';
    return 1;
}

int a_coup_valide(const Partie *p, int joueur) {
    for (int c = 0; c < NB_COULEURS; c++) {
        if (couleur_jouable(p, joueur, c)) return 1;
    }
    return 0;
}

static void appliquer_coup(Partie *p, int joueur, int couleur) {
    int file[TAILLE_GRILLE * TAILLE_GRILLE][2];
    int debut = 0;
    int fin = 0;
    for (int l = 0; l < TAILLE_GRILLE; l++) {
        for (int c = 0; c < TAILLE_GRILLE; c++) {
            if (p->proprietaire[l][c] == joueur) {
                p->couleur[l][c] = couleur;
                file[fin][0] = l;
                file[fin][1] = c;
                fin++;
            }
        }
    }
    static const int DL[4] = {-1, 1, 0, 0};
    static const int DC[4] = {0, 0, -1, 1};
    while (debut < fin) {
        int l = file[debut][0];
        int c = file[debut][1];
        debut++;
        for (int d = 0; d < 4; d++) {
            int nl = l + DL[d];
            int nc = c + DC[d];
            if (nl < 0 || nl >= TAILLE_GRILLE || nc < 0 || nc >= TAILLE_GRILLE) continue;
            if (p->proprietaire[nl][nc] != joueur && p->couleur[nl][nc] == couleur) {
                p->proprietaire[nl][nc] = joueur;
                file[fin][0] = nl;
                file[fin][1] = nc;
                fin++;
            }
        }
    }
    p->couleur_zone[joueur] = couleur;
    compter_zones(p);
}

static void terminer_par_cases(Partie *p, const char *raison) {
    p->termine = 1;
    if (p->nb_cases_zone[PROPRIAIRE_J1] > p->nb_cases_zone[PROPRIAIRE_J2]) {
        p->gagnant = PROPRIAIRE_J1;
    } else if (p->nb_cases_zone[PROPRIAIRE_J2] > p->nb_cases_zone[PROPRIAIRE_J1]) {
        p->gagnant = PROPRIAIRE_J2;
    } else {
        p->gagnant = 0;
    }
    if (p->gagnant == 0) {
        snprintf(p->message, sizeof(p->message), "%s Égalité !", raison);
    } else {
        snprintf(p->message, sizeof(p->message), "%s J%d gagne !", raison, p->gagnant);
    }
}

void jouer_coup(Partie *p, int joueur, int couleur) {
    if (p->termine || joueur != p->tour) return;
    if (!couleur_jouable(p, joueur, couleur)) return;
    appliquer_coup(p, joueur, couleur);

    if (p->mode == MODE_AVENTURE) {
        if (p->nb_cases_zone[PROPRIAIRE_J1] == TAILLE_GRILLE * TAILLE_GRILLE) {
            p->termine = 1;
            p->gagnant = PROPRIAIRE_J1;
            snprintf(p->message, sizeof(p->message), "Victoire ! Grille couverte.");
        } else {
            snprintf(p->message, sizeof(p->message), "Bien joué !");
        }
        return;
    }

    if (p->nb_cases_zone[PROPRIAIRE_J2] == 0) {
        p->termine = 1;
        p->gagnant = PROPRIAIRE_J1;
        snprintf(p->message, sizeof(p->message), "Zone adverse éliminée !");
        return;
    }
    if (p->nb_cases_zone[PROPRIAIRE_J1] == 0) {
        p->termine = 1;
        p->gagnant = PROPRIAIRE_J2;
        snprintf(p->message, sizeof(p->message), "Ta zone a été éliminée !");
        return;
    }
    if (p->nb_cases_zone[PROPRIAIRE_J1] + p->nb_cases_zone[PROPRIAIRE_J2]
        == TAILLE_GRILLE * TAILLE_GRILLE) {
        terminer_par_cases(p, "Grille couverte.");
        return;
    }

    p->tour = (p->tour == PROPRIAIRE_J1) ? PROPRIAIRE_J2 : PROPRIAIRE_J1;

    if (!a_coup_valide(p, p->tour)) {
        terminer_par_cases(p, "Plus de coup possible.");
        return;
    }

    if (p->mode == MODE_DEFI) {
        snprintf(p->message, sizeof(p->message), "Au tour du joueur %d.", p->tour);
    } else if (p->tour == PROPRIAIRE_J2) {
        snprintf(p->message, sizeof(p->message), "L'IA va jouer...");
    } else {
        snprintf(p->message, sizeof(p->message), "À toi de jouer !");
    }
}

int ia_choisir_couleur(const Partie *p) {
    int meilleure = -1;
    int meilleur_score = -1;
    for (int c = 0; c < NB_COULEURS; c++) {
        if (!couleur_jouable(p, PROPRIAIRE_J2, c)) continue;
        Partie copie = *p;
        appliquer_coup(&copie, PROPRIAIRE_J2, c);
        if (copie.nb_cases_zone[PROPRIAIRE_J2] > meilleur_score) {
            meilleur_score = copie.nb_cases_zone[PROPRIAIRE_J2];
            meilleure = c;
        }
    }
    return meilleure;
}
