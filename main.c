#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdbool.h>

#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 600

typedef enum {
    SCENE_MENU,
    SCENE_MODES,
    SCENE_PAGE,
    SCENE_JEU
} Scene;

typedef enum {
    MODE_AVENTURE = 0,
    MODE_ARCADE = 1,
    MODE_DEFI = 2,
    NB_MODES = 3
} ModeJeu;

typedef struct {
    SDL_Rect rect;
    const char *texte;
} Bouton;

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
static const Bouton BOUTON_JEU_MENU = {{250, 460, 300, 50}, "Retour au menu"};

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

static bool charger_police(void) {
    for (int i = 0; CHEMINS_POLICE[i] != NULL; i++) {
        police = TTF_OpenFont(CHEMINS_POLICE[i], 28);
        if (police != NULL) {
            printf("Police chargée : %s\n", CHEMINS_POLICE[i]);
            return true;
        }
    }
    fprintf(stderr, "Erreur : aucune police TTF trouvée. Placez font.ttf à côté de l'exécutable.\n");
    return false;
}

static void dessiner_texte(SDL_Renderer *renderer, const char *texte, int x, int y) {
    SDL_Surface *surface = TTF_RenderUTF8_Blended(police, texte, (SDL_Color){255, 255, 255, 255});
    if (surface == NULL) return;
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (texture != NULL) {
        SDL_Rect dest = {x, y, surface->w, surface->h};
        SDL_RenderCopy(renderer, texture, NULL, &dest);
        SDL_DestroyTexture(texture);
    }
    SDL_FreeSurface(surface);
}

static void dessiner_texteCentre(SDL_Renderer *renderer, const char *texte, int centre_x, int y) {
    int w = 0, h = 0;
    TTF_SizeUTF8(police, texte, &w, &h);
    dessiner_texte(renderer, texte, centre_x - w / 2, y);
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
    dessiner_texte(renderer, b->texte,
                   b->rect.x + (b->rect.w - w) / 2,
                   b->rect.y + (b->rect.h - h) / 2);
}

static bool clique_dans(const Bouton *b, int x, int y) {
    return x >= b->rect.x && x < b->rect.x + b->rect.w &&
           y >= b->rect.y && y < b->rect.y + b->rect.h;
}

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init : %s\n", SDL_GetError());
        return 1;
    }
    if (TTF_Init() != 0) {
        fprintf(stderr, "TTF_Init : %s\n", TTF_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Window *fenetre = SDL_CreateWindow("Menu SDL2",
                                           SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                           SCREEN_WIDTH, SCREEN_HEIGHT,
                                           SDL_WINDOW_SHOWN);
    if (fenetre == NULL) {
        fprintf(stderr, "SDL_CreateWindow : %s\n", SDL_GetError());
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(fenetre, -1, SDL_RENDERER_ACCELERATED);
    if (renderer == NULL) {
        renderer = SDL_CreateRenderer(fenetre, -1, SDL_RENDERER_SOFTWARE);
    }
    if (renderer == NULL) {
        fprintf(stderr, "SDL_CreateRenderer : %s\n", SDL_GetError());
        SDL_DestroyWindow(fenetre);
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    if (!charger_police()) {
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(fenetre);
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    bool quit = false;
    Scene scene = SCENE_MENU;
    ModeJeu mode_courant = MODE_AVENTURE;
    bool partie_en_cours = false;
    char message[160] = "";
    Uint32 message_debut = 0;

    while (!quit) {
        int souris_x = 0, souris_y = 0;
        SDL_GetMouseState(&souris_x, &souris_y);

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                quit = true;
            } else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
                if (scene == SCENE_MENU) quit = true;
                else scene = SCENE_MENU;
            } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
                int cx = event.button.x;
                int cy = event.button.y;
                switch (scene) {
                    case SCENE_MENU:
                        for (int i = 0; i < NB_BOUTONS_MENU; i++) {
                            if (!clique_dans(&BOUTONS_MENU[i], cx, cy)) continue;
                            switch (i) {
                                case 0:
                                    if (partie_en_cours) {
                                        scene = SCENE_JEU;
                                    } else {
                                        snprintf(message, sizeof(message),
                                                 "Aucune partie en cours : choisissez un mode de jeu.");
                                        message_debut = SDL_GetTicks();
                                    }
                                    break;
                                case 1: scene = SCENE_MODES; break;
                                case 2: scene = SCENE_PAGE; break;
                                case 3: quit = true; break;
                            }
                        }
                        break;
                    case SCENE_MODES:
                        for (int i = 0; i < NB_MODES; i++) {
                            if (clique_dans(&BOUTONS_MODES[i], cx, cy)) {
                                mode_courant = (ModeJeu)i;
                                partie_en_cours = true;
                                scene = SCENE_JEU;
                            }
                        }
                        if (clique_dans(&BOUTONS_MODES[NB_MODES], cx, cy)) {
                            scene = SCENE_MENU;
                        }
                        break;
                    case SCENE_PAGE:
                        if (clique_dans(&BOUTON_PAGE_RETOUR, cx, cy)) scene = SCENE_MENU;
                        break;
                    case SCENE_JEU:
                        if (clique_dans(&BOUTON_JEU_MENU, cx, cy)) scene = SCENE_MENU;
                        break;
                }
            }
        }

        SDL_SetRenderDrawColor(renderer, 20, 20, 20, 255);
        SDL_RenderClear(renderer);

        const char *titre = "";
        switch (scene) {
            case SCENE_MENU: titre = "MENU PRINCIPAL"; break;
            case SCENE_MODES: titre = "CHOISISSEZ UN MODE DE JEU"; break;
            case SCENE_PAGE: titre = "PAGE D'INFORMATIONS"; break;
            case SCENE_JEU: titre = NOMS_MODES[mode_courant]; break;
        }
        dessiner_texteCentre(renderer, titre, SCREEN_WIDTH / 2, 60);

        switch (scene) {
            case SCENE_MENU:
                for (int i = 0; i < NB_BOUTONS_MENU; i++) {
                    dessiner_bouton(renderer, &BOUTONS_MENU[i],
                                    clique_dans(&BOUTONS_MENU[i], souris_x, souris_y));
                }
                if (message[0] != '\0' && SDL_GetTicks() - message_debut < 3000) {
                    dessiner_texteCentre(renderer, message, SCREEN_WIDTH / 2, 480);
                }
                break;
            case SCENE_MODES:
                for (int i = 0; i < NB_MODES + 1; i++) {
                    dessiner_bouton(renderer, &BOUTONS_MODES[i],
                                    clique_dans(&BOUTONS_MODES[i], souris_x, souris_y));
                }
                break;
            case SCENE_PAGE:
                for (int i = 0; i < NB_LIGNES_PAGE; i++) {
                    dessiner_texte(renderer, LIGNES_PAGE[i], 100, 140 + i * 35);
                }
                dessiner_bouton(renderer, &BOUTON_PAGE_RETOUR,
                                clique_dans(&BOUTON_PAGE_RETOUR, souris_x, souris_y));
                break;
            case SCENE_JEU:
                dessiner_texteCentre(renderer, "Partie en cours...", SCREEN_WIDTH / 2, 160);
                dessiner_texteCentre(renderer, "Ceci est un écran de jeu factice à compléter.",
                                     SCREEN_WIDTH / 2, 210);
                dessiner_bouton(renderer, &BOUTON_JEU_MENU,
                                clique_dans(&BOUTON_JEU_MENU, souris_x, souris_y));
                break;
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    TTF_CloseFont(police);
    TTF_Quit();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(fenetre);
    SDL_Quit();
    return 0;
}
