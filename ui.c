#include "ui.h"
#include "raylib.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// les constante pour la fenetre et la taille du text
#define MAX_AFFICHAGE 20000
#define FONT_SIZE     16
#define VISIBLE_ROWS  12
#define FICHIER_BIN_ETUDIANTS "etudiants.bin"

// les diffrent mode d'affichage en haut
typedef enum {
    MODE_UI_NORMAL = 0,
    MODE_UI_AJOUT,
    MODE_UI_RECHERCHE
} ModeUI;

// critere qu'on peut choisir pour chercher ou suprimer
typedef enum {
    CRIT_MOYENNE = 0,
    CRIT_NOM,
    CRIT_PRENOM,
    CRIT_AGE
} CritereRecherche;

// type de donner accepter dans un champ de saisi
typedef enum {
    TYPE_INT = 0,
    TYPE_FLOAT,
    TYPE_TEXT
} TypeChamp;

// structure pour gerer une case de texte cliquable
typedef struct {
    Rectangle rect;
    char texte[50];
    int longueur;
    int max_len;
    bool actif;
    const char *label;
    TypeChamp type;
} ChampSaisie;

// tout l'etat de l'interface graphique garder au meme endroit
typedef struct {
    StructureActive s_active;
    VueActive v_active;
    ModeGeneration mode_gen;
    ModeUI mode_ui;
    CritereRecherche critere;

    // les champs de la bar du haut
    ChampSaisie champ_n;
    ChampSaisie champ_k;

    // les champs pour ajouter un etudient manuelement
    ChampSaisie f_nom;
    ChampSaisie f_prenom;
    ChampSaisie f_age;
    char f_sexe;
    ChampSaisie f_notes[NB_MAT];

    // champ pour ecrire la valeur a rechercher
    ChampSaisie r_valeur;

    // tableau principal en memoire et tableau filtrer pour l'ecran
    Etudiant *base_complete;
    int nb_total;

    Etudiant *liste_affichage;
    int nb_affiches;
    int scroll;

    // mesure du temps et message en bas de fenetre
    double dernier_temps_ms;
    char statut[220];

    // controle pour quitter proprement apres clic sur un des 2 boutons
    bool demander_quitter;

    // image des courbe si elle existe
    Texture2D tex_graphe;
    bool graphe_charge;
} UIState;

// renvoie le nom du mode de generation en text
static const char *nom_mode_gen(ModeGeneration mode) {
    switch (mode) {
        case GEN_ALEATOIRE:   return "Aleatoire";
        case GEN_CROISSANT:   return "Croissant";
        case GEN_DECROISSANT: return "Decroissant";
        case GEN_CONSTANTE:   return "Constant";
        case GEN_EQUILIBRE:   return "Equilibre";
        default:              return "Aleatoire";
    }
}

// renvoie le nom de la structure selectionner
static const char *nom_structure(StructureActive s) {
    switch (s) {
        case STRUCT_S1: return "S1 : Liste";
        case STRUCT_S2: return "S2 : Tableau trie";
        case STRUCT_S3: return "S3 : ABR";
        default:        return "S1 : Liste";
    }
}

// renvoie le libeler du critere de recherche
static const char *nom_critere(CritereRecherche c) {
    switch (c) {
        case CRIT_MOYENNE: return "Moyenne";
        case CRIT_NOM:     return "Nom";
        case CRIT_PRENOM:  return "Prenom";
        case CRIT_AGE:     return "Age";
        default:           return "Moyenne";
    }
}





// evite que le scroll depasse le debut ou la fin de la liste
static void borner_scroll(UIState *st) {
    if (st->scroll < 0) st->scroll = 0;
    int max_s = (st->nb_affiches > VISIBLE_ROWS) ? (st->nb_affiches - VISIBLE_ROWS) : 0;
    if (st->scroll > max_s) st->scroll = max_s;
}

// copie toute la base complete dans la liste d'affichage
static void afficher_toute_la_base(UIState *st) {
    free(st->liste_affichage);
    st->liste_affichage = NULL;
    st->nb_affiches = 0;
    st->scroll = 0;

    if (st->nb_total > 0 && st->base_complete != NULL) {
        st->liste_affichage = (Etudiant *)malloc((size_t)st->nb_total * sizeof(Etudiant));
        if (st->liste_affichage) {
            memcpy(st->liste_affichage, st->base_complete, (size_t)st->nb_total * sizeof(Etudiant));
            st->nb_affiches = st->nb_total;
        }
    }
}

// dessine un bouton noir et blanc et detecte le clic souris
static bool dessiner_bouton(Rectangle r, const char *texte, bool selectionne) {
    Vector2 souris = GetMousePosition();
    bool survol = CheckCollisionPointRec(souris, r);

    // inverse les couleur si le bouton est actif
    Color fond = selectionne ? WHITE : BLACK;
    Color encre = selectionne ? BLACK : WHITE;

    DrawRectangleRec(r, fond);
    DrawRectangleLinesEx(r, survol ? 2.0f : 1.0f, WHITE);

    // centre le texte dans le rectangle du bouton
    int tw = MeasureText(texte, FONT_SIZE);
    DrawText(texte, (int)(r.x + (r.width - tw) / 2.0f), (int)(r.y + (r.height - FONT_SIZE) / 2.0f), FONT_SIZE, encre);

    return survol && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

// convertie les touche du clavier azerty ou pave numerique en chifre
static int char_depuis_clavier_numerique(int key) {
    if (key >= '0' && key <= '9') return key;

    // gestion du pave numerique a droite du clavier
    if (IsKeyPressed(KEY_KP_0)) return '0';
    if (IsKeyPressed(KEY_KP_1)) return '1';
    if (IsKeyPressed(KEY_KP_2)) return '2';
    if (IsKeyPressed(KEY_KP_3)) return '3';
    if (IsKeyPressed(KEY_KP_4)) return '4';
    if (IsKeyPressed(KEY_KP_5)) return '5';
    if (IsKeyPressed(KEY_KP_6)) return '6';
    if (IsKeyPressed(KEY_KP_7)) return '7';
    if (IsKeyPressed(KEY_KP_8)) return '8';
    if (IsKeyPressed(KEY_KP_9)) return '9';

    // pour taper les chifre en haut sur clavier azerty sans shift
    switch (key) {
        case '&':  return '1';
        case 0xE9: return '2'; // touche e accent aigu
        case '"':  return '3';
        case '\'': return '4';
        case '(':  return '5';
        case '-':  return '6';
        case 0xE8: return '7'; // touche e accent grave
        case '_':  return '8';
        case 0xE7: return '9'; // touche c cedille
        case 0xE0: return '0'; // touche a accent grave
        case ',':  return '.';
        default:   return 0;
    }
}

// initialise proprement un champ de saisie avec sa valeur par defaut
static ChampSaisie creer_champ(Rectangle rect, const char *init, int max_len, const char *label, TypeChamp type) {
    ChampSaisie c = {0};
    c.rect = rect;
    c.max_len = (max_len > 0 && max_len < (int)sizeof(c.texte)) ? max_len : ((int)sizeof(c.texte) - 1);
    c.label = label;
    c.type = type;
    c.actif = false;

    if (init) {
        snprintf(c.texte, sizeof(c.texte), "%s", init);
        if ((int)strlen(c.texte) > c.max_len) {
            c.texte[c.max_len] = '\0';
        }
        c.longueur = (int)strlen(c.texte);
    }
    return c;
}

// gere le clic, la frappe clavier et l'affichage d'un champ texte
static void gerer_champ(ChampSaisie *champ) {
    // active ou desactive le champ quand on clique dessus
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        champ->actif = CheckCollisionPointRec(GetMousePosition(), champ->rect);
    }

    if (champ->actif) {
        int key = GetCharPressed();
        while (key > 0) {
            int ch = 0;
            // filtre selon si on attend un nombre ou du text
            if (champ->type == TYPE_INT || champ->type == TYPE_FLOAT) {
                ch = char_depuis_clavier_numerique(key);
                if (ch == '.' && (champ->type != TYPE_FLOAT || strchr(champ->texte, '.') != NULL)) {
                    ch = 0;
                }
            } else if (key >= 32 && key <= 126) {
                ch = key;
            }

            // ajoute le caractere si on depasse pas la taille max
            if (ch != 0 && champ->longueur < champ->max_len && champ->longueur < (int)sizeof(champ->texte) - 1) {
                champ->texte[champ->longueur++] = (char)ch;
                champ->texte[champ->longueur] = '\0';
            }
            key = GetCharPressed();
        }

        // efface le dernier caractere avec la touche retour arriere
        if (IsKeyPressed(KEY_BACKSPACE) && champ->longueur > 0) {
            champ->texte[--champ->longueur] = '\0';
        }
    }

    // dessin du label, du cadre et du contenu ecrit
    DrawText(champ->label, (int)champ->rect.x, (int)champ->rect.y - 19, FONT_SIZE, WHITE);
    DrawRectangleRec(champ->rect, BLACK);
    DrawRectangleLinesEx(champ->rect, champ->actif ? 2.0f : 1.0f, WHITE);
    DrawText(champ->texte, (int)champ->rect.x + 7, (int)champ->rect.y + 7, FONT_SIZE, WHITE);
}

// recupere les info du formulaire et ajoute le nouvel etudient
static void valider_ajout_etudiant(UIState *st) {
    if (st->f_nom.longueur == 0 || st->f_prenom.longueur == 0) {
        snprintf(st->statut, sizeof(st->statut), "Erreur : Nom et Prenom obligatoires.");
        return;
    }

    // verifie l'age et met 19 si la valeur est bizzare
    int age = atoi(st->f_age.texte);
    if (age < 15 || age > 99) age = 19;

    // convertie les 5 notes saisie en float
    float notes[NB_MAT];
    for (int i = 0; i < NB_MAT; i++) {
        notes[i] = (float)atof(st->f_notes[i].texte);
    }

    // debut du chrono pour mesurer le temps d'ajout
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);

    Etudiant nouveau = creer_etudiant(st->f_nom.texte, st->f_prenom.texte, age, st->f_sexe, notes);

    // a brancher plus tard avec les fonction S1, S2 et S3
    Etudiant *tmp = (Etudiant *)realloc(st->base_complete, (size_t)(st->nb_total + 1) * sizeof(Etudiant));
    if (tmp) {
        st->base_complete = tmp;
        st->base_complete[st->nb_total++] = nouveau;
    }

    clock_gettime(CLOCK_MONOTONIC, &t1);
    st->dernier_temps_ms = ((double)(t1.tv_sec - t0.tv_sec) * 1000.0) +
                           ((double)(t1.tv_nsec - t0.tv_nsec) / 1e6);

    // met a jour l'ecran et descend tout en bas pour voir l'ajout
    afficher_toute_la_base(st);
    st->scroll = (st->nb_affiches > VISIBLE_ROWS) ? (st->nb_affiches - VISIBLE_ROWS) : 0;
    snprintf(st->statut, sizeof(st->statut),
             "Ajoute : %s %s (Moy: %.2f) dans %s.",
             nouveau.nom, nouveau.prenom, nouveau.moyenne, nom_structure(st->s_active));
}

// verifie si un etudient correspond au critere et a la valeur chercher
static bool correspond_critere(const Etudiant *e, CritereRecherche crit, const char *val) {
    if (crit == CRIT_MOYENNE) {
        float cible = (float)atof(val);
        return comparer_moyenne(e->moyenne, cible) == 0;
    } else if (crit == CRIT_AGE) {
        return e->age == atoi(val);
    } else if (crit == CRIT_NOM) {
        return strcmp(e->nom, val) == 0;
    } else if (crit == CRIT_PRENOM) {
        return strcmp(e->prenom, val) == 0;
    }
    return false;
}

// filtre la liste pour garder seulement les etudient trouver
static void executer_recherche(UIState *st) {
    if (st->r_valeur.longueur == 0) {
        snprintf(st->statut, sizeof(st->statut), "Saisissez une valeur a rechercher.");
        return;
    }

    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);

    // remet la liste d'affichage a zero avant de remplir les resultat
    free(st->liste_affichage);
    st->liste_affichage = NULL;
    st->nb_affiches = 0;
    st->scroll = 0;

    if (st->nb_total > 0) {
        st->liste_affichage = (Etudiant *)malloc((size_t)st->nb_total * sizeof(Etudiant));
        if (st->liste_affichage) {
            for (int i = 0; i < st->nb_total; i++) {
                if (correspond_critere(&st->base_complete[i], st->critere, st->r_valeur.texte)) {
                    st->liste_affichage[st->nb_affiches++] = st->base_complete[i];
                }
            }
        }
    }

    clock_gettime(CLOCK_MONOTONIC, &t1);
    st->dernier_temps_ms = ((double)(t1.tv_sec - t0.tv_sec) * 1000.0) +
                           ((double)(t1.tv_nsec - t0.tv_nsec) / 1e6);

    snprintf(st->statut, sizeof(st->statut),
             "Recherche [%s = %s] : %d resultat(s) (%s).",
             nom_critere(st->critere), st->r_valeur.texte, st->nb_affiches, nom_structure(st->s_active));
}

// suprime de la base tout les etudient qui match le critere
static void executer_suppression(UIState *st) {
    if (st->r_valeur.longueur == 0 || st->nb_total == 0) {
        snprintf(st->statut, sizeof(st->statut), "Rien a supprimer.");
        return;
    }

    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);

    // compacte le tableau en gardant seulement ceux qu'on suprime pas
    int supprimes = 0;
    int j = 0;
    for (int i = 0; i < st->nb_total; i++) {
        if (correspond_critere(&st->base_complete[i], st->critere, st->r_valeur.texte)) {
            supprimes++;
        } else {
            st->base_complete[j++] = st->base_complete[i];
        }
    }
    st->nb_total = j;

    clock_gettime(CLOCK_MONOTONIC, &t1);
    st->dernier_temps_ms = ((double)(t1.tv_sec - t0.tv_sec) * 1000.0) +
                           ((double)(t1.tv_nsec - t0.tv_nsec) / 1e6);

    afficher_toute_la_base(st);
    snprintf(st->statut, sizeof(st->statut),
             "Supprime : %d etudiant(s) avec [%s = %s] (%s).",
             supprimes, nom_critere(st->critere), st->r_valeur.texte, nom_structure(st->s_active));
}

// cherche et affiche les k meilleur moyenne de la base
static void executer_topk(UIState *st) {
    int k = atoi(st->champ_k.texte);
    if (k <= 0) k = 10;
    if (k > st->nb_total) k = st->nb_total;

    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);

    free(st->liste_affichage);
    st->liste_affichage = NULL;
    st->nb_affiches = 0;
    st->scroll = 0;

    if (k > 0) {
        // fait une copie pour pas casser l'ordre du tableau original
        Etudiant *copie = (Etudiant *)malloc((size_t)st->nb_total * sizeof(Etudiant));
        st->liste_affichage = (Etudiant *)malloc((size_t)k * sizeof(Etudiant));
        if (copie && st->liste_affichage) {
            memcpy(copie, st->base_complete, (size_t)st->nb_total * sizeof(Etudiant));
            // tri par selection partiel sur les k premier elements
            for (int i = 0; i < k; i++) {
                int best = i;
                for (int j = i + 1; j < st->nb_total; j++) {
                    if (copie[j].moyenne > copie[best].moyenne) best = j;
                }
                Etudiant tmp = copie[i];
                copie[i] = copie[best];
                copie[best] = tmp;
                st->liste_affichage[i] = copie[i];
            }
            st->nb_affiches = k;
        }
        free(copie);
    }

    clock_gettime(CLOCK_MONOTONIC, &t1);
    st->dernier_temps_ms = ((double)(t1.tv_sec - t0.tv_sec) * 1000.0) +
                           ((double)(t1.tv_nsec - t0.tv_nsec) / 1e6);

    snprintf(st->statut, sizeof(st->statut), "Top-%d affiche (%s).", k, nom_structure(st->s_active));
}

// affiche la petite boite pour remplir un nouvel etudient
static void dessiner_panneau_ajout(UIState *st, Rectangle box) {
    DrawRectangleLinesEx(box, 1.0f, WHITE);
    int x = (int)box.x + 12;
    int y = (int)box.y + 24;

    st->f_nom.rect    = (Rectangle){(float)x, (float)y, 135, 30};
    st->f_prenom.rect = (Rectangle){(float)(x + 145), (float)y, 135, 30};
    st->f_age.rect    = (Rectangle){(float)(x + 290), (float)y, 55, 30};

    gerer_champ(&st->f_nom);
    gerer_champ(&st->f_prenom);
    gerer_champ(&st->f_age);

    // bouton pour changer entre M et F en un clic
    DrawText("Sexe", x + 355, y - 19, FONT_SIZE, WHITE);
    if (dessiner_bouton((Rectangle){(float)(x + 355), (float)y, 45, 30},
                        st->f_sexe == 'M' ? "M" : "F", false)) {
        st->f_sexe = (st->f_sexe == 'M') ? 'F' : 'M';
    }

    // les 5 cases pour les notes
    for (int i = 0; i < NB_MAT; i++) {
        st->f_notes[i].rect = (Rectangle){(float)(x + 415 + i * 62), (float)y, 54, 30};
        gerer_champ(&st->f_notes[i]);
    }

    if (dessiner_bouton((Rectangle){(float)(x + 735), (float)y, 105, 30}, "Valider", true)) {
        valider_ajout_etudiant(st);
    }
    if (dessiner_bouton((Rectangle){(float)(x + 850), (float)y, 85, 30}, "Fermer", false)) {
        st->mode_ui = MODE_UI_NORMAL;
    }
}

// affiche la boite pour choisir le critere de recherche ou supression
static void dessiner_panneau_recherche(UIState *st, Rectangle box) {
    DrawRectangleLinesEx(box, 1.0f, WHITE);
    int x = (int)box.x + 12;
    int y = (int)box.y + 22;

    DrawText("Critere :", x, y + 6, FONT_SIZE, WHITE);
    // les 4 boutons de critere
    for (int i = 0; i < 4; i++) {
        Rectangle r = {(float)(x + 85 + i * 95), (float)y, 88, 30};
        if (dessiner_bouton(r, nom_critere((CritereRecherche)i), (int)st->critere == i)) {
            st->critere = (CritereRecherche)i;
            // adapte le type de champ selon le critere choisi
            st->r_valeur.type = (st->critere == CRIT_MOYENNE) ? TYPE_FLOAT :
                                (st->critere == CRIT_AGE)     ? TYPE_INT : TYPE_TEXT;
            st->r_valeur.texte[0] = '\0';
            st->r_valeur.longueur = 0;
        }
    }

    st->r_valeur.rect = (Rectangle){(float)(x + 480), (float)y, 160, 30};
    st->r_valeur.label = "Valeur :";
    gerer_champ(&st->r_valeur);

    if (dessiner_bouton((Rectangle){(float)(x + 650), (float)y, 105, 30}, "Chercher", true)) {
        executer_recherche(st);
    }
    if (dessiner_bouton((Rectangle){(float)(x + 765), (float)y, 105, 30}, "Supprimer", false)) {
        executer_suppression(st);
    }
    // bouton pour revenir a toute la liste sans filtre
    if (dessiner_bouton((Rectangle){(float)(x + 880), (float)y, 65, 30}, "Tout", false)) {
        afficher_toute_la_base(st);
        snprintf(st->statut, sizeof(st->statut), "Affichage complet (%d etudiants).", st->nb_affiches);
    }
}

// dessine le tableau des etudient avec des colonnes bien aligner
static void dessiner_vue_liste(const UIState *st, Rectangle zone) {
    int x0 = (int)zone.x + 15;
    int y0 = (int)zone.y + 10;

    DrawText(TextFormat("Affiches : %d / %d  |  Ligne : %d",
                        st->nb_affiches, st->nb_total, st->nb_affiches > 0 ? st->scroll + 1 : 0),
             x0, y0, FONT_SIZE, WHITE);

    int y_hdr = y0 + 26;
    DrawLine((int)zone.x, y_hdr + 22, (int)(zone.x + zone.width), y_hdr + 22, WHITE);

    // position fixe en X pour chaque colone
    int c_idx   = x0;
    int c_nom   = x0 + 65;
    int c_pren  = x0 + 235;
    int c_age   = x0 + 405;
    int c_sexe  = x0 + 475;
    int c_notes = x0 + 545;
    int c_moy   = x0 + 835;

    DrawText("#", c_idx, y_hdr, FONT_SIZE, WHITE);
    DrawText("Nom", c_nom, y_hdr, FONT_SIZE, WHITE);
    DrawText("Prenom", c_pren, y_hdr, FONT_SIZE, WHITE);
    DrawText("Age", c_age, y_hdr, FONT_SIZE, WHITE);
    DrawText("Sexe", c_sexe, y_hdr, FONT_SIZE, WHITE);
    DrawText("Notes (N1..N5)", c_notes, y_hdr, FONT_SIZE, WHITE);
    DrawText("Moyenne", c_moy, y_hdr, FONT_SIZE, WHITE);

    // affiche uniquement les lignes visible a l'ecran selon le scroll
    int y_rows = y_hdr + 30;
    int max_rows = (int)((zone.height - 75) / 28);
    for (int i = 0; i < max_rows && (st->scroll + i) < st->nb_affiches; i++) {
        int idx = st->scroll + i;
        int y = y_rows + i * 28;
        const Etudiant *e = &st->liste_affichage[idx];

        DrawText(TextFormat("%d", idx + 1), c_idx, y, FONT_SIZE, WHITE);
        DrawText(e->nom, c_nom, y, FONT_SIZE, WHITE);
        DrawText(e->prenom, c_pren, y, FONT_SIZE, WHITE);
        DrawText(TextFormat("%d", e->age), c_age, y, FONT_SIZE, WHITE);
        DrawText(TextFormat("%c", e->sexe), c_sexe, y, FONT_SIZE, WHITE);
        DrawText(TextFormat("%.1f  %.1f  %.1f  %.1f  %.1f",
                            e->notes[0], e->notes[1], e->notes[2], e->notes[3], e->notes[4]),
                 c_notes, y, FONT_SIZE, WHITE);
        DrawText(TextFormat("%.2f", e->moyenne), c_moy, y, FONT_SIZE, WHITE);
    }
}

// fonction principale qui ouvre la fenetre et fait tourner la boucle raylib
void lancer_interface_graphique(void) {
    const int W = 1240;
    const int H = 720;

    InitWindow(W, H, "Gestion Etudiants - S1 / S2 / S3");
    SetTargetFPS(60);

    // initialisation de l'etat et des champs par defaut
    UIState st = {0};
    st.s_active = STRUCT_S1;
    st.v_active = VUE_LISTE;
    st.mode_gen = GEN_ALEATOIRE;
    st.mode_ui  = MODE_UI_NORMAL;
    st.critere  = CRIT_MOYENNE;
    st.f_sexe   = 'M';

    st.champ_n  = creer_champ((Rectangle){250, 76, 95, 30}, "1000", 6, "N :", TYPE_INT);
    st.champ_k  = creer_champ((Rectangle){470, 76, 65, 30}, "10", 4, "K :", TYPE_INT);

    st.f_nom    = creer_champ((Rectangle){0}, "Benali", 30, "Nom", TYPE_TEXT);
    st.f_prenom = creer_champ((Rectangle){0}, "Ilyes", 30, "Prenom", TYPE_TEXT);
    st.f_age    = creer_champ((Rectangle){0}, "20", 2, "Age", TYPE_INT);

    const char *lbl_notes[NB_MAT] = {"N1", "N2", "N3", "N4", "N5"};
    for (int i = 0; i < NB_MAT; i++) {
        st.f_notes[i] = creer_champ((Rectangle){0}, "14.0", 5, lbl_notes[i], TYPE_FLOAT);
    }

    st.r_valeur = creer_champ((Rectangle){0}, "12.50", 20, "Valeur :", TYPE_FLOAT);

    // recupere automatiquement les etudient du fichier binaire au demarage s'il y en a
    st.base_complete = charger_base_binaire(FICHIER_BIN_ETUDIANTS, &st.nb_total);
    if (st.base_complete != NULL && st.nb_total > 0) {
        afficher_toute_la_base(&st);
        snprintf(st.statut, sizeof(st.statut),
                 "Recupere %d etudiant(s) depuis %s.", st.nb_total, FICHIER_BIN_ETUDIANTS);
    } else {
        snprintf(st.statut, sizeof(st.statut), "Pret. Cliquez sur Generer, Ajouter ou Rechercher.");
    }

    // boucle principal tant que la fenetre n'est pas fermer
    while (!WindowShouldClose() && !st.demander_quitter) {
        // gere la molette de la souris pour defiler la liste
        int wheel = (int)GetMouseWheelMove();
        if (wheel != 0 && st.v_active == VUE_LISTE) {
            st.scroll -= wheel * 4;
            borner_scroll(&st);
        }

        BeginDrawing();
        ClearBackground(BLACK);

        // titre en haut de la fenetre
        DrawText("GESTION ANNUAIRE ETUDIANTS", 20, 14, FONT_SIZE, WHITE);
        DrawLine(0, 44, W, 44, WHITE);

        // menu lateral a gauche
        DrawLine(230, 44, 230, H - 30, WHITE);

        // choix de la structure S1, S2 ou S3
        DrawText("Structure :", 20, 58, FONT_SIZE, WHITE);
        for (int i = 0; i < 3; i++) {
            Rectangle r = {20, 82 + i * 40, 190, 32};
            if (dessiner_bouton(r, nom_structure((StructureActive)i), (int)st.s_active == i)) {
                st.s_active = (StructureActive)i;
                snprintf(st.statut, sizeof(st.statut), "Structure active : %s", nom_structure(st.s_active));
            }
        }

        // bouton qui change le mode de generation a chaque clic
        DrawText("Generation :", 20, 220, FONT_SIZE, WHITE);
        if (dessiner_bouton((Rectangle){20, 245, 190, 32}, nom_mode_gen(st.mode_gen), false)) {
            st.mode_gen = (ModeGeneration)(((int)st.mode_gen + 1) % 5);
        }

        // changement entre l'affichage liste et l'affichage courbe
        DrawText("Vue :", 20, 300, FONT_SIZE, WHITE);
        if (dessiner_bouton((Rectangle){20, 325, 190, 32}, "Liste", st.v_active == VUE_LISTE)) {
            st.v_active = VUE_LISTE;
        }
        if (dessiner_bouton((Rectangle){20, 365, 190, 32}, "Courbes", st.v_active == VUE_GRAPHES)) {
            st.v_active = VUE_GRAPHES;
            if (!st.graphe_charge && FileExists("courbe_recherche.png")) {
                st.tex_graphe = LoadTexture("courbe_recherche.png");
                st.graphe_charge = true;
            }
        }

        // barre d'actions en haut a droite
        gerer_champ(&st.champ_n);
        if (dessiner_bouton((Rectangle){355, 76, 100, 30}, "Generer", false)) {
            int n = atoi(st.champ_n.texte);
            if (n > 0 && n <= MAX_AFFICHAGE) {
                free(st.base_complete);
                st.base_complete = generer_base(n, st.mode_gen);
                st.nb_total = (st.base_complete != NULL) ? n : 0;
                afficher_toute_la_base(&st);
                snprintf(st.statut, sizeof(st.statut), "%d etudiants generes (%s).", n, nom_mode_gen(st.mode_gen));
            } else {
                snprintf(st.statut, sizeof(st.statut), "N invalide (1..%d).", MAX_AFFICHAGE);
            }
        }

        gerer_champ(&st.champ_k);
        if (dessiner_bouton((Rectangle){545, 76, 95, 30}, "Top-K", false)) {
            executer_topk(&st);
        }

        if (dessiner_bouton((Rectangle){660, 76, 130, 30}, "+ Ajouter...", st.mode_ui == MODE_UI_AJOUT)) {
            st.mode_ui = (st.mode_ui == MODE_UI_AJOUT) ? MODE_UI_NORMAL : MODE_UI_AJOUT;
        }

        if (dessiner_bouton((Rectangle){800, 76, 165, 30}, "Rechercher / Suppr", st.mode_ui == MODE_UI_RECHERCHE)) {
            st.mode_ui = (st.mode_ui == MODE_UI_RECHERCHE) ? MODE_UI_NORMAL : MODE_UI_RECHERCHE;
        }

        // affiche le panneau contextuel si l'utilisateur a ouvert ajout ou recherche
        int top_zone = 120;
        if (st.mode_ui == MODE_UI_AJOUT) {
            dessiner_panneau_ajout(&st, (Rectangle){250, 118, 965, 64});
            top_zone = 192;
        } else if (st.mode_ui == MODE_UI_RECHERCHE) {
            dessiner_panneau_recherche(&st, (Rectangle){250, 118, 965, 64});
            top_zone = 192;
        }

        // cadre principal au centre
        Rectangle zone = {250, (float)top_zone, 965, (float)(H - 78 - top_zone)};
        DrawRectangleLinesEx(zone, 1.0f, WHITE);

        if (st.v_active == VUE_LISTE) {
            dessiner_vue_liste(&st, zone);
        } else {
            if (st.graphe_charge) {
                DrawTexture(st.tex_graphe, 270, top_zone + 15, WHITE);
            } else {
                DrawText("Fichier 'courbe_recherche.png' introuvable.", 270, top_zone + 25, FONT_SIZE, WHITE);
            }
        }

        // deux boutons pour choisir d'enregestrer dans le fichier binaire ou le laisser vide avant de quitter
        DrawText("Fichier binaire :", 250, H - 64, FONT_SIZE, WHITE);
        if (dessiner_bouton((Rectangle){395, (float)(H - 70), 255, 30},
                            "Enregistrer .bin & Quitter", false)) {
            sauvegarder_base_binaire(FICHIER_BIN_ETUDIANTS, st.base_complete, st.nb_total);
            st.demander_quitter = true;
        }
        if (dessiner_bouton((Rectangle){665, (float)(H - 70), 275, 30},
                            "Quitter (Laisser .bin vide)", false)) {
            vider_fichier_binaire(FICHIER_BIN_ETUDIANTS);
            st.demander_quitter = true;
        }

        // barre d'etat tout en bas avec le chrono
        DrawLine(0, H - 30, W, H - 30, WHITE);
        DrawText(TextFormat("%s  |  Temps : %.3f ms", st.statut, st.dernier_temps_ms),
                 20, H - 23, FONT_SIZE, WHITE);

        EndDrawing();
    }

    // liberation de la memoire avant de quiter le programme
    if (st.graphe_charge) UnloadTexture(st.tex_graphe);
    free(st.base_complete);
    free(st.liste_affichage);
    CloseWindow();
}