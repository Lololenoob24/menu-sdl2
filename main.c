#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdbool.h>

#include "jeu.h"

#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 600

#define GRILLE_X 40
#define GRILLE_Y 110
#define CASE_TAILLE 64
#define PANNEAU_X 400

typedef enum {
    SCENE_MENU,
    SCENE_MODES,
    SCENE_PAGE,
    SCENE_JEU
} Scene;

typedef struct {
    SDL_Rect rect;
    const char *texte;
} Bouton;

typedef struct {
    Scene scene;
    ModeJeu mode_courant;
    bool partie_en_cours;
    bool quit;
    char message[160];
    Uint32 message_debut;
    Partie partie;
} Etat;

static const SDL_Color COULEUR_TEXTE = {255, 255, 255, 255};
static const SDL_Color COULEUR_NOIRE = {0, 0, 0, 255};
static const SDL_Color COULEUR_CADRE = {100, 100, 100, 255};

static const SDL_Color COULEURS[NB_COULEURS] = {
    {70, 130, 220, 255},
    {210, 80, 80, 255},
    {80, 170, 90, 255},
    {230, 200, 70, 255}
};
static const char LETTRES[NB_COULEURS] = {'A', 'B', 'C', 'D'};

static const Bouton BOUTONS_MENU[] = {
    {{250, 160, 300, 50}, "Reprendre une partie"},
    {{250, 230, 300, 50}, "Modes de jeu"},
    {{250, 300, 300, 50}, "Page d'informations"},
    {{250, 370, 300, 50}, "Quitter"}
};
#define NB_BOUTONS_MENU 4

static const Bouton BOUTONS_MODES[] = {
    {{250, 160, 300, 50}, "Mode Aventure"},
    {{250, 230, 300, 50}, "Mode Arcade"},
    {{250, 300, 300, 50}, "Mode Défi"},
    {{250, 430, 300, 50}, "Retour"}
};

static const Bouton BOUTON_PAGE_RETOUR = {{250, 460, 300, 50}, "Retour"};
static const Bouton BOUTON_JEU_MENU = {{PANNEAU_X, 500, 360, 50}, "Retour au menu"};

static const char *NOMS_MODES[NB_MODES] = {"Mode Aventure", "Mode Arcade", "Mode Défi"};

static const char *LIGNES_PAGE[] = {
    "Ceci est une page d'informations interne à l'application.",
    "Utilisez la souris pour cliquer sur les boutons.",
    "La touche Échap retourne au menu principal.",
    "",
    "Trois modes de jeu sont disponibles : Aventure, Arcade et Défi.",
    "Choisissez un mode pour démarrer une partie, puis reprenez-la",
    "quand vous le souhaitez depuis le menu principal."
};
#define NB_LIGNES_PAGE 7

static TTF_Font *police = NULL;
static TTF_Font *police_petite = NULL;

static const char *CHEMINS_POLICE[] = {
    "font.ttf",
    "DejaVuSans.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/dejavu/DejaVuSans.ttf",
    "C:/Windows/Fonts/arial.ttf",
    "C:/Windows/Fonts/segoeui.ttf",
    "/System/Library/Fonts/Helvetica.ttc",
    NULL
};

static bool charger_polices(void) {
    for (int i = 0; CHEMINS_POLICE[i] != NULL; i++) {
        police = TTF_OpenFont(CHEMINS_POLICE[i], 28);
        if (police != NULL) {
            police_petite = TTF_OpenFont(CHEMINS_POLICE[i], 20);
            if (police_petite != NULL) {
                printf("Polices chargées : %s\n", CHEMINS_POLICE[i]);
                return true;
            }
            TTF_CloseFont(police);
            police = NULL;
        }
    }
    fprintf(stderr, "Erreur : aucune police TTF trouvée. Placez font.ttf à côté de l'exécutable.\n");
    return false;
}

static void dessiner_texte(SDL_Renderer *renderer, TTF_Font *f, const char *texte,
                           int x, int y, SDL_Color couleur) {
    SDL_Surface *surface = TTF_RenderUTF8_Blended(f, texte, couleur);
    if (surface == NULL) return;
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (texture != NULL) {
        SDL_Rect dest = {x, y, surface->w, surface->h};
        SDL_RenderCopy(renderer, texture, NULL, &dest);
        SDL_DestroyTexture(texture);
    }
    SDL_FreeSurface(surface);
}

static void dessiner_texteCentre(SDL_Renderer *renderer, TTF_Font *f, const char *texte,
                                 int centre_x, int y, SDL_Color couleur) {
    int w = 0, h = 0;
    TTF_SizeUTF8(f, texte, &w, &h);
    dessiner_texte(renderer, f, texte, centre_x - w / 2, y, couleur);
}

static void dessiner_bouton(SDL_Renderer *renderer, const Bouton *b, bool survol) {
    if (survol) {
        SDL_SetRenderDrawColor(renderer, 90, 90, 90, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, 55, 55, 55, 255);
    }
    SDL_RenderFillRect(renderer, &b->rect);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDrawRect(renderer, &b->rect);

    int w = 0, h = 0;
    TTF_SizeUTF8(police, b->texte, &w, &h);
    dessiner_texte(renderer, police, b->texte,
                   b->rect.x + (b->rect.w - w) / 2,
                   b->rect.y + (b->rect.h - h) / 2, COULEUR_TEXTE);
}

static bool clique_rect(const SDL_Rect *r, int x, int y) {
    return x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h;
}

static bool clique_dans(const Bouton *b, int x, int y) {
    return clique_rect(&b->rect, x, y);
}

static void clic_menu(Etat *etat, int cx, int cy) {
    for (int i = 0; i < NB_BOUTONS_MENU; i++) {
        if (!clique_dans(&BOUTONS_MENU[i], cx, cy)) continue;
        switch (i) {
            case 0:
                if (etat->partie_en_cours) {
                    etat->scene = SCENE_JEU;
                } else {
                    snprintf(etat->message, sizeof(etat->message),
                             "Aucune partie en cours : choisissez un mode de jeu.");
                    etat->message_debut = SDL_GetTicks();
                }
                break;
            case 1: etat->scene = SCENE_MODES; break;
            case 2: etat->scene = SCENE_PAGE; break;
            case 3: etat->quit = true; break;
        }
    }
}

static void clic_modes(Etat *etat, int cx, int cy) {
    for (int i = 0; i < NB_MODES; i++) {
        if (clique_dans(&BOUTONS_MODES[i], cx, cy)) {
            etat->mode_courant = (ModeJeu)i;
            partie_initialiser(&etat->partie, i);
            etat->partie_en_cours = true;
            etat->scene = SCENE_JEU;
        }
    }
    if (clique_dans(&BOUTONS_MODES[NB_MODES], cx, cy)) {
        etat->scene = SCENE_MENU;
    }
}

static void clic_page(Etat *etat, int cx, int cy) {
    if (clique_dans(&BOUTON_PAGE_RETOUR, cx, cy)) {
        etat->scene = SCENE_MENU;
    }
}

static SDL_Rect rect_case(int l, int c) {
    SDL_Rect r = {GRILLE_X + c * CASE_TAILLE, GRILLE_Y + l * CASE_TAILLE,
                  CASE_TAILLE, CASE_TAILLE};
    return r;
}

static SDL_Rect rect_bouton_couleur(int i) {
    SDL_Rect r = {GRILLE_X + i * (CASE_TAILLE + 10),
                  GRILLE_Y + TAILLE_GRILLE * CASE_TAILLE + 20,
                  CASE_TAILLE, 44};
    return r;
}

static bool dans_grille(int x, int y) {
    return x >= GRILLE_X && x < GRILLE_X + TAILLE_GRILLE * CASE_TAILLE &&
           y >= GRILLE_Y && y < GRILLE_Y + TAILLE_GRILLE * CASE_TAILLE;
}

static bool tour_humain(const Partie *p) {
    return !(p->mode == MODE_ARCADE && p->tour == PROPRIAIRE_J2);
}

static void message_partie(Partie *p, const char *texte) {
    snprintf(p->message, sizeof(p->message), "%s", texte);
}

static void clic_jeu(Etat *etat, int cx, int cy) {
    Partie *p = &etat->partie;
    if (clique_dans(&BOUTON_JEU_MENU, cx, cy)) {
        etat->scene = SCENE_MENU;
        return;
    }
    if (p->termine || !tour_humain(p)) return;

    for (int i = 0; i < NB_COULEURS; i++) {
        SDL_Rect r = rect_bouton_couleur(i);
        if (clique_rect(&r, cx, cy)) {
            p->couleur_choisie = i;
            p->message[0] = '\0';
            return;
        }
    }

    if (!dans_grille(cx, cy)) return;
    if (p->couleur_choisie < 0) {
        message_partie(p, "Choisis d'abord une couleur (A-D).");
        return;
    }
    char erreur[160];
    if (!coup_valide(p, p->tour, p->couleur_choisie, erreur, sizeof(erreur))) {
        message_partie(p, erreur);
        p->couleur_choisie = -1;
        return;
    }
    jouer_coup(p, p->tour, p->couleur_choisie);
    p->couleur_choisie = -1;
    if (p->mode == MODE_ARCADE && !p->termine && p->tour == PROPRIAIRE_J2) {
        int choix = ia_choisir_couleur(p);
        if (choix >= 0) jouer_coup(p, PROPRIAIRE_J2, choix);
    }
}

static void gerer_clic(Etat *etat, int cx, int cy) {
    switch (etat->scene) {
        case SCENE_MENU: clic_menu(etat, cx, cy); break;
        case SCENE_MODES: clic_modes(etat, cx, cy); break;
        case SCENE_PAGE: clic_page(etat, cx, cy); break;
        case SCENE_JEU: clic_jeu(etat, cx, cy); break;
    }
}

static const char *titre_scene(const Etat *etat) {
    switch (etat->scene) {
        case SCENE_MENU: return "MENU PRINCIPAL";
        case SCENE_MODES: return "CHOISISSEZ UN MODE DE JEU";
        case SCENE_PAGE: return "PAGE D'INFORMATIONS";
        case SCENE_JEU: return NOMS_MODES[etat->mode_courant];
    }
    return "";
}

static void dessiner_menu(SDL_Renderer *renderer, const Etat *etat, int souris_x, int souris_y) {
    for (int i = 0; i < NB_BOUTONS_MENU; i++) {
        dessiner_bouton(renderer, &BOUTONS_MENU[i],
                        clique_dans(&BOUTONS_MENU[i], souris_x, souris_y));
    }
    if (etat->message[0] != '\0' && SDL_GetTicks() - etat->message_debut < 3000) {
        dessiner_texteCentre(renderer, police_petite, etat->message,
                             SCREEN_WIDTH / 2, 480, COULEUR_TEXTE);
    }
}

static void dessiner_modes(SDL_Renderer *renderer, int souris_x, int souris_y) {
    for (int i = 0; i < NB_MODES + 1; i++) {
        dessiner_bouton(renderer, &BOUTONS_MODES[i],
                        clique_dans(&BOUTONS_MODES[i], souris_x, souris_y));
    }
}

static void dessiner_page(SDL_Renderer *renderer, int souris_x, int souris_y) {
    for (int i = 0; i < NB_LIGNES_PAGE; i++) {
        dessiner_texte(renderer, police_petite, LIGNES_PAGE[i], 100, 140 + i * 35, COULEUR_TEXTE);
    }
    dessiner_bouton(renderer, &BOUTON_PAGE_RETOUR,
                    clique_dans(&BOUTON_PAGE_RETOUR, souris_x, souris_y));
}

static void dessiner_cadre(SDL_Renderer *renderer, SDL_Rect r, SDL_Color couleur, int epaisseur) {
    SDL_SetRenderDrawColor(renderer, couleur.r, couleur.g, couleur.b, 255);
    for (int i = 0; i < epaisseur; i++) {
        SDL_Rect contour = {r.x + i, r.y + i, r.w - 2 * i, r.h - 2 * i};
        SDL_RenderDrawRect(renderer, &contour);
    }
}

static void dessiner_lettre(SDL_Renderer *renderer, int indice, SDL_Rect r) {
    char lettre[2] = {LETTRES[indice], '\0'};
    SDL_Color encre = (indice == 3) ? COULEUR_NOIRE : COULEUR_TEXTE;
    int w = 0, h = 0;
    TTF_SizeUTF8(police, lettre, &w, &h);
    dessiner_texte(renderer, police, lettre,
                   r.x + (r.w - w) / 2, r.y + (r.h - h) / 2, encre);
}

static void dessiner_grille(SDL_Renderer *renderer, const Partie *p) {
    for (int l = 0; l < TAILLE_GRILLE; l++) {
        for (int c = 0; c < TAILLE_GRILLE; c++) {
            SDL_Rect r = rect_case(l, c);
            SDL_Color fond = COULEURS[p->couleur[l][c]];
            SDL_SetRenderDrawColor(renderer, fond.r, fond.g, fond.b, 255);
            SDL_RenderFillRect(renderer, &r);
            int proprio = p->proprietaire[l][c];
            if (proprio == PROPRIAIRE_J1) {
                dessiner_cadre(renderer, r, COULEUR_TEXTE, 3);
            } else if (proprio == PROPRIAIRE_J2) {
                dessiner_cadre(renderer, r, COULEUR_NOIRE, 3);
            } else {
                dessiner_cadre(renderer, r, COULEUR_CADRE, 1);
            }
            dessiner_lettre(renderer, p->couleur[l][c], r);
        }
    }
}

static void dessiner_boutons_couleur(SDL_Renderer *renderer, const Partie *p) {
    for (int i = 0; i < NB_COULEURS; i++) {
        SDL_Rect r = rect_bouton_couleur(i);
        SDL_Color fond = COULEURS[i];
        SDL_SetRenderDrawColor(renderer, fond.r, fond.g, fond.b, 255);
        SDL_RenderFillRect(renderer, &r);
        if (p->couleur_choisie == i) {
            dessiner_cadre(renderer, r, COULEUR_TEXTE, 3);
        } else {
            dessiner_cadre(renderer, r, COULEUR_CADRE, 1);
        }
        dessiner_lettre(renderer, i, r);
    }
}

static void ligne_panneau(SDL_Renderer *renderer, const char *texte, int *y) {
    dessiner_texte(renderer, police_petite, texte, PANNEAU_X, *y, COULEUR_TEXTE);
    *y += 26;
}

static void dessiner_panneau_jeu(SDL_Renderer *renderer, const Partie *p) {
    int y = GRILLE_Y;
    char tampon[160];

    if (p->mode == MODE_AVENTURE) {
        ligne_panneau(renderer, "Mode solo : couvre toute", &y);
        ligne_panneau(renderer, "la grille pour gagner.", &y);
    } else if (p->mode == MODE_ARCADE) {
        ligne_panneau(renderer, "Mode arcade : contre l'IA.", &y);
    } else {
        ligne_panneau(renderer, "Mode défi : face à face.", &y);
    }
    y += 10;

    snprintf(tampon, sizeof(tampon), "Joueur 1 : %d cases", p->nb_cases_zone[PROPRIAIRE_J1]);
    ligne_panneau(renderer, tampon, &y);
    if (p->mode != MODE_AVENTURE) {
        if (p->mode == MODE_ARCADE) {
            snprintf(tampon, sizeof(tampon), "IA : %d cases", p->nb_cases_zone[PROPRIAIRE_J2]);
        } else {
            snprintf(tampon, sizeof(tampon), "Joueur 2 : %d cases", p->nb_cases_zone[PROPRIAIRE_J2]);
        }
        ligne_panneau(renderer, tampon, &y);
        if (!p->termine) {
            snprintf(tampon, sizeof(tampon), "Tour : joueur %d", p->tour);
            ligne_panneau(renderer, tampon, &y);
        }
    }
    y += 10;

    if (p->message[0] != '\0') ligne_panneau(renderer, p->message, &y);
    y += 10;

    ligne_panneau(renderer, "1. Choisis une couleur", &y);
    ligne_panneau(renderer, "   avec les boutons A-D.", &y);
    ligne_panneau(renderer, "2. Clique une case de la", &y);
    ligne_panneau(renderer, "   grille pour valider.", &y);
    ligne_panneau(renderer, "Échap : menu principal.", &y);
}

static void dessiner_jeu(SDL_Renderer *renderer, const Etat *etat, int souris_x, int souris_y) {
    dessiner_grille(renderer, &etat->partie);
    dessiner_boutons_couleur(renderer, &etat->partie);
    dessiner_panneau_jeu(renderer, &etat->partie);
    dessiner_bouton(renderer, &BOUTON_JEU_MENU,
                    clique_dans(&BOUTON_JEU_MENU, souris_x, souris_y));
}

static void dessiner(SDL_Renderer *renderer, const Etat *etat, int souris_x, int souris_y) {
    SDL_SetRenderDrawColor(renderer, 20, 20, 20, 255);
    SDL_RenderClear(renderer);

    dessiner_texteCentre(renderer, police, titre_scene(etat), SCREEN_WIDTH / 2, 60, COULEUR_TEXTE);

    switch (etat->scene) {
        case SCENE_MENU: dessiner_menu(renderer, etat, souris_x, souris_y); break;
        case SCENE_MODES: dessiner_modes(renderer, souris_x, souris_y); break;
        case SCENE_PAGE: dessiner_page(renderer, souris_x, souris_y); break;
        case SCENE_JEU: dessiner_jeu(renderer, etat, souris_x, souris_y); break;
    }

    SDL_RenderPresent(renderer);
}

static void gerer_evenements(Etat *etat) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            etat->quit = true;
        } else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
            if (etat->scene == SCENE_MENU) {
                etat->quit = true;
            } else {
                etat->scene = SCENE_MENU;
            }
        } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
            gerer_clic(etat, event.button.x, event.button.y);
        }
    }
}

static bool demarrer(SDL_Window **fenetre, SDL_Renderer **renderer) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init : %s\n", SDL_GetError());
        return false;
    }
    if (TTF_Init() != 0) {
        fprintf(stderr, "TTF_Init : %s\n", TTF_GetError());
        SDL_Quit();
        return false;
    }

    *fenetre = SDL_CreateWindow("Menu SDL2",
                                SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                SCREEN_WIDTH, SCREEN_HEIGHT,
                                SDL_WINDOW_SHOWN);
    if (*fenetre == NULL) {
        fprintf(stderr, "SDL_CreateWindow : %s\n", SDL_GetError());
        TTF_Quit();
        SDL_Quit();
        return false;
    }

    *renderer = SDL_CreateRenderer(*fenetre, -1, SDL_RENDERER_ACCELERATED);
    if (*renderer == NULL) {
        *renderer = SDL_CreateRenderer(*fenetre, -1, SDL_RENDERER_SOFTWARE);
    }
    if (*renderer == NULL) {
        fprintf(stderr, "SDL_CreateRenderer : %s\n", SDL_GetError());
        SDL_DestroyWindow(*fenetre);
        TTF_Quit();
        SDL_Quit();
        return false;
    }

    if (!charger_polices()) {
        SDL_DestroyRenderer(*renderer);
        SDL_DestroyWindow(*fenetre);
        TTF_Quit();
        SDL_Quit();
        return false;
    }

    return true;
}

static void fermer(SDL_Window *fenetre, SDL_Renderer *renderer) {
    TTF_CloseFont(police);
    TTF_CloseFont(police_petite);
    TTF_Quit();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(fenetre);
    SDL_Quit();
}

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    SDL_Window *fenetre = NULL;
    SDL_Renderer *renderer = NULL;
    if (!demarrer(&fenetre, &renderer)) {
        return 1;
    }

    Etat etat = {0};
    etat.scene = SCENE_MENU;
    etat.mode_courant = MODE_AVENTURE;

    while (!etat.quit) {
        int souris_x = 0, souris_y = 0;
        SDL_GetMouseState(&souris_x, &souris_y);
        gerer_evenements(&etat);
        dessiner(renderer, &etat, souris_x, souris_y);
        SDL_Delay(16);
    }

    fermer(fenetre, renderer);
    return 0;
}
