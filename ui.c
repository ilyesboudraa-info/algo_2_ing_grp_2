#include "ui.h" // on inclu le header de notre interface
#include "listes_chainees.h" // on ramene les fonctions pour gerer S1 (liste chainee)
#include "tableaux.h" // on ramene les fonctions de tri et recherche pour S2
#include "arbre.h" // on ramene les fonctions de labr pour S3
#include "raylib.h" // bibliotheque graphique pour dessiner la fenetre et les bouton
#include "benchmark.h" // on inclu le benchmark pour generer les courbes gnuplot
#include <ctype.h> // utile pour tester les caractere si besoin
#include <stdio.h> // pour sprintf, snprintf, fopen et les entree sortie
#include <stdlib.h> // pour malloc, realloc, free, atoi et atof
#include <string.h> // pour memcpy, strcmp et strlen
#include <time.h> // pour mesurer le temps dexecution avec clock()

#define MAX_AFFICHAGE 20000 // limite max detudients quon peut generer dun coup
#define FONT_SIZE     16    // taille de la police decriture dans toute linterface
#define VISIBLE_ROWS  12    // nombre de lignes visibles en meme temps dans le tableau
#define FICHIER_BIN_ETUDIANTS "etudiants.bin" // nom du fichier binaire pour sauvegarder la base

typedef enum { // les differents etat de la barre du haut
    MODE_UI_NORMAL = 0,    // aucun panneau ouvert
    MODE_UI_AJOUT,         // le formulaire pour ajouter un etudient est ouvert
    MODE_UI_RECHERCHE      // le panneau pour chercher ou suprimer est ouvert
} ModeUI; // type pour savoir quel panneau est afficher

typedef enum { // les critere possible quand on cherche ou suprime
    CRIT_MOYENNE = 0, // chercher par moyenne generale
    CRIT_NOM,         // chercher par nom de famille
    CRIT_PRENOM,      // chercher par prenom
    CRIT_AGE          // chercher par age
} CritereRecherche; // type du critere choisi

typedef enum { // type de donner quon accepte dans une case de texte
    TYPE_INT = 0, // seulement des chifres entiers
    TYPE_FLOAT,   // des chifres avec une virgule ou un point
    TYPE_TEXT     // nimporte quel texte normal
} TypeChamp; // type du champ de saisie

typedef struct { // structure qui represente une boite de texte cliquable
    Rectangle rect;    // position x, y et largeur, hauteur a lecran
    char texte[50];    // le texte ecrit par lutilisateur dedans
    int longueur;      // nombre de caractere actuellement ecrit
    int max_len;       // limite de caractere autoriser
    bool actif;        // vrai si on a cliquer dedans et quon peut ecrire
    const char *label; // le petit titre afficher au dessus de la case
    TypeChamp type;    // quel genre de caractere on laisse passer
} ChampSaisie; // nom de la structure dun champ

typedef struct { // grosse structure qui garde toute la memoire de linterface
    StructureActive s_active; // quelle structure est selectionner (S1, S2 ou S3)
    VueActive v_active;       // si on regarde la liste ou les courbes
    ModeGeneration mode_gen;  // mode de generation (aleatoire, croissant, equilibre...)
    ModeUI mode_ui;           // panneau ouvert ou fermer
    CritereRecherche critere; // critere actif dans la recherche

    ChampSaisie champ_n; // case pour taper le nombre N detudients a generer
    ChampSaisie champ_k; // case pour taper le nombre K pour le Top-K

    ChampSaisie f_nom;           // case nom dans le formulaire dajout
    ChampSaisie f_prenom;        // case prenom dans le formulaire dajout
    ChampSaisie f_age;           // case age dans le formulaire dajout
    char f_sexe;                 // caractere 'M' ou 'F' pour le sexe
    ChampSaisie f_notes[NB_MAT]; // tableau de 5 cases pour les 5 notes

    ChampSaisie r_valeur; // case pour taper la valeur quon cherche ou suprime

    /* Les 3 structures de donnees en memoire */
    T_List s1_liste;       // S1 : notre liste chainee non triee
    Etudiant *s2_tab;      // S2 : notre tableau dynamique trie par moyenne
    Noeud *s3_abr;         // S3 : la racine de notre arbre binaire de recherche
    int nb_total;          // nombre total detudients actuellement en memoire

    Etudiant *liste_affichage; // tableau temporaire qui contient ce quon affiche a lecran
    int nb_affiches;           // combien detudients sont dans liste_affichage
    int scroll;                // decalage vertical quand on tourne la molette

    double dernier_temps_ms; // temps en milliseconde de la derniere operation faite
    char statut[220];        // message dinformation afficher tout en bas
    bool demander_quitter;   // passe a true quand on clique sur un bouton quitter

    Texture2D tex_graphe; // image chargee en carte graphique pour afficher une courbe
    bool graphe_charge;   // vrai si une image de courbe est bien chargee
    int graphe_index;     // numero de la courbe afficher (entre 0 et 5)
} UIState; // nom de letat global de lapplication

static const char *nom_mode_gen(ModeGeneration mode) { // convertit lenum du mode en texte lisible
    switch (mode) { // teste la valeur du mode
        case GEN_ALEATOIRE:   return "Aleatoire";   // retourne Aleatoire
        case GEN_CROISSANT:   return "Croissant";   // retourne Croissant
        case GEN_DECROISSANT: return "Decroissant"; // retourne Decroissant
        case GEN_CONSTANTE:   return "Constant";    // retourne Constant
        case GEN_EQUILIBRE:   return "Equilibre";   // retourne Equilibre
        default:              return "Aleatoire";   // par defaut retourne Aleatoire
    } // fin du switch
} // fin de nom_mode_gen

static const char *nom_structure(StructureActive s) { // donne le nom complet de la structure pour les bouton
    switch (s) { // regarde quelle structure est passee
        case STRUCT_S1: return "S1 : Liste";        // texte pour S1
        case STRUCT_S2: return "S2 : Tableau trie"; // texte pour S2
        case STRUCT_S3: return "S3 : ABR";          // texte pour S3
        default:        return "S1 : Liste";        // valeur par defaut
    } // fin du switch
} // fin de nom_structure

static const char *nom_critere(CritereRecherche c) { // donne le texte du critere de recherche
    switch (c) { // regarde quel critere est actif
        case CRIT_MOYENNE: return "Moyenne"; // texte Moyenne
        case CRIT_NOM:     return "Nom";     // texte Nom
        case CRIT_PRENOM:  return "Prenom";  // texte Prenom
        case CRIT_AGE:     return "Age";     // texte Age
        default:           return "Moyenne"; // par defaut Moyenne
    } // fin du switch
} // fin de nom_critere

static void borner_scroll(UIState *st) { // empeche de scroller dans le vide en haut ou en bas
    if (st->scroll < 0) st->scroll = 0; // si le scroll est negatif on le remet a 0
    int max_s = (st->nb_affiches > VISIBLE_ROWS) ? (st->nb_affiches - VISIBLE_ROWS) : 0; // calcule la limite max en bas
    if (st->scroll > max_s) st->scroll = max_s; // bloque le scroll sil depasse la fin de la liste
} // fin de borner_scroll

/* Parcours infixe de S3 pour remplir un tableau trie (pour affichage) */
static void remplir_depuis_abr(Noeud *racine, Etudiant *dest, int *idx) { // visite labr dans lordre croissant
    if (!racine) return; // condition darret si le noeud est vide
    remplir_depuis_abr(racine->gauche, dest, idx); // on visite dabord tout le sous arbre gauche (plus petit)
    dest[(*idx)++] = racine->etudiant; // on copie letudient du noeud courant et on avance lindice
    remplir_depuis_abr(racine->droite, dest, idx); // on visite ensuite le sous arbre droit (plus grand)
} // fin de remplir_depuis_abr

/* Reconstruit S1 (liste chainee), S2 (tableau trie) et S3 (ABR) depuis un tableau */
static void charger_dans_les_3_structures(UIState *st, const Etudiant *source, int n) { // synchronise les 3 structures en meme temps
    detruire_liste(st->s1_liste); // libere lancienne liste chainee pour pas avoir de fuite memoire
    st->s1_liste = NULL; // remet le pointeur de tete a NULL
    free(st->s2_tab); // libere lancien tableau trie
    st->s2_tab = NULL; // remet le pointeur a NULL
    detruit_arbre(&st->s3_abr); // libere tous les noeuds de lancien abr
    st->nb_total = 0; // remet le compteur total a zero

    if (!source || n <= 0) return; // si le tableau source est vide on sarrete la

    /* 1. S1 : Liste chainee (insertion en O(1) en queue pour garder lordre darrivee) */
    T_List queue = NULL; // pointeur vers le dernier maillon pour ajouter vite a la fin
    for (int i = 0; i < n; i++) { // boucle sur tous les etudients generes
        T_List m = creer_maillon(source[i]); // alloue un nouveau maillon avec letudient i
        if (!m) break; // arrete si plus de memoire RAM
        if (st->s1_liste == NULL) { // si cest le tout premier element de la liste
            st->s1_liste = m; // il devient la tete
            queue = m; // et aussi la queue
        } else { // sinon on laccroche a la suite
            queue->next = m; // le dernier pointe vers le nouveau
            queue = m; // le nouveau devient le dernier
        } // fin du if
        st->nb_total++; // incremente le nombre total detudients
    } // fin de la boucle S1

    /* 2. S2 : Tableau trie */
    st->s2_tab = (Etudiant *)malloc((size_t)st->nb_total * sizeof(Etudiant)); // alloue la memoire pour le tableau S2
    if (st->s2_tab) { // verifie que malloc a reussi
        memcpy(st->s2_tab, source, (size_t)st->nb_total * sizeof(Etudiant)); // copie tous les etudients dedans
        tri_insertion(st->s2_tab, st->nb_total); // trie le tableau par moyenne croissante
    } // fin du if S2

    /* 3. S3 : Arbre Binaire de Recherche */
    for (int i = 0; i < st->nb_total; i++) { // parcourt chaque etudient
        inserer_abr(&st->s3_abr, source[i]); // linsere a sa place dans labr
    } // fin de la boucle S3
} // fin de charger_dans_les_3_structures

/* Affiche le contenu de la structure active (S1, S2 ou S3) */
static void afficher_structure_active(UIState *st) { // prepare le tableau daffichage selon le bouton actif
    free(st->liste_affichage); // libere lancienne liste daffichage
    st->liste_affichage = NULL; // remet le pointeur a NULL
    st->nb_affiches = 0; // remet le compteur daffiche a 0
    st->scroll = 0; // remonte tout en haut de la liste

    if (st->nb_total <= 0) return; // rien a afficher si la base est vide

    st->liste_affichage = (Etudiant *)malloc((size_t)st->nb_total * sizeof(Etudiant)); // alloue le tableau pour lecran
    if (!st->liste_affichage) return; // sort si echec dallocation

    if (st->s_active == STRUCT_S1) { // si lutilisateur a cliquer sur S1 Liste
        T_List p = st->s1_liste; // commence au debut de la liste chainee
        int idx = 0; // indice de remplissage
        while (p != NULL && idx < st->nb_total) { // parcourt toute la liste
            st->liste_affichage[idx++] = p->value; // copie letudient dans le tableau ecran
            p = p->next; // passe au maillon suivant
        } // fin while
        st->nb_affiches = idx; // sauvegarde combien on en a copie
    } else if (st->s_active == STRUCT_S2 && st->s2_tab) { // si cest S2 Tableau trie
        memcpy(st->liste_affichage, st->s2_tab, (size_t)st->nb_total * sizeof(Etudiant)); // copie directe du tableau trie
        st->nb_affiches = st->nb_total; // tous les etudients sont affiches
    } else if (st->s_active == STRUCT_S3 && st->s3_abr) { // si cest S3 ABR
        int idx = 0; // compteur pour le parcours infixe
        remplir_depuis_abr(st->s3_abr, st->liste_affichage, &idx); // remplit le tableau dans lordre croissant de labr
        st->nb_affiches = idx; // met a jour le nombre daffiches
    } // fin des cas
} // fin de afficher_structure_active

static bool dessiner_bouton(Rectangle r, const char *texte, bool selectionne) { // dessine un bouton et renvoie vrai si cliquer
    Vector2 souris = GetMousePosition(); // recupere la position x, y du curseur
    bool survol = CheckCollisionPointRec(souris, r); // verifie si la souris est sur le rectangle du bouton

    Color fond = selectionne ? WHITE : BLACK; // fond blanc si selectionne sinon noir
    Color encre = selectionne ? BLACK : WHITE; // texte noir sur fond blanc ou inversement

    DrawRectangleRec(r, fond); // dessine linterieur du bouton
    DrawRectangleLinesEx(r, survol ? 2.0f : 1.0f, WHITE); // dessine le contour plus epais si on passe la souris dessus

    int tw = MeasureText(texte, FONT_SIZE); // calcule la largeur du texte en pixels
    DrawText(texte, (int)(r.x + (r.width - tw) / 2.0f), (int)(r.y + (r.height - FONT_SIZE) / 2.0f), FONT_SIZE, encre); // centre le texte dans le bouton

    return survol && IsMouseButtonPressed(MOUSE_LEFT_BUTTON); // renvoie vrai seulement si clic gauche dessus
} // fin de dessiner_bouton

static int char_depuis_clavier_numerique(int key) { // gere les chifres du pave numerique et clavier azerty
    if (key >= '0' && key <= '9') return key; // si cest deja un chifre standard on le garde
    if (IsKeyPressed(KEY_KP_0)) return '0'; // touche 0 du pave numerique
    if (IsKeyPressed(KEY_KP_1)) return '1'; // touche 1 du pave numerique
    if (IsKeyPressed(KEY_KP_2)) return '2'; // touche 2 du pave numerique
    if (IsKeyPressed(KEY_KP_3)) return '3'; // touche 3 du pave numerique
    if (IsKeyPressed(KEY_KP_4)) return '4'; // touche 4 du pave numerique
    if (IsKeyPressed(KEY_KP_5)) return '5'; // touche 5 du pave numerique
    if (IsKeyPressed(KEY_KP_6)) return '6'; // touche 6 du pave numerique
    if (IsKeyPressed(KEY_KP_7)) return '7'; // touche 7 du pave numerique
    if (IsKeyPressed(KEY_KP_8)) return '8'; // touche 8 du pave numerique
    if (IsKeyPressed(KEY_KP_9)) return '9'; // touche 9 du pave numerique

    switch (key) { // convertit les touches du haut dun clavier azerty sans appuyer sur shift
        case '&':  return '1'; // touche & donne 1
        case 0xE9: return '2'; // touche e accent aigu donne 2
        case '"':  return '3'; // touche guillemet donne 3
        case '\'': return '4'; // touche apostrophe donne 4
        case '(':  return '5'; // touche parenthese donne 5
        case '-':  return '6'; // touche tiret donne 6
        case 0xE8: return '7'; // touche e accent grave donne 7
        case '_':  return '8'; // touche underscore donne 8
        case 0xE7: return '9'; // touche c cedille donne 9
        case 0xE0: return '0'; // touche a accent grave donne 0
        case ',':  return '.'; // remplace la virgule par un point decimal
        default:   return 0;   // ignore les autres touches
    } // fin du switch
} // fin de char_depuis_clavier_numerique

static ChampSaisie creer_champ(Rectangle rect, const char *init, int max_len, const char *label, TypeChamp type) { // initialise une case de texte
    ChampSaisie c = {0}; // met tous les champs de la structure a zero
    c.rect = rect; // enregistre la position et taille
    c.max_len = (max_len > 0 && max_len < (int)sizeof(c.texte)) ? max_len : ((int)sizeof(c.texte) - 1); // securise la longueur max
    c.label = label; // garde le texte du titre
    c.type = type; // garde le type de donnees attendu
    c.actif = false; // par defaut la case nest pas selectionnee

    if (init) { // sil y a un texte par defaut
        snprintf(c.texte, sizeof(c.texte), "%s", init); // copie le texte par defaut dedans
        if ((int)strlen(c.texte) > c.max_len) c.texte[c.max_len] = '\0'; // coupe si trop long
        c.longueur = (int)strlen(c.texte); // enregistre la taille actuelle du texte
    } // fin du if
    return c; // retourne le champ pret a lemploi
} // fin de creer_champ

static void gerer_champ(ChampSaisie *champ) { // gere la saisie clavier et le dessin dune case
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { // si on clique quelque part
        champ->actif = CheckCollisionPointRec(GetMousePosition(), champ->rect); // active la case si le clic est dedans
    } // fin du if clic

    if (champ->actif) { // si la case a le focus clavier
        int key = GetCharPressed(); // recupere le caractere tape
        while (key > 0) { // tant quil y a des touches en attente
            int ch = 0; // caractere valide a ajouter
            if (champ->type == TYPE_INT || champ->type == TYPE_FLOAT) { // si on attend un nombre
                ch = char_depuis_clavier_numerique(key); // convertit la touche en chifre
                if (ch == '.' && (champ->type != TYPE_FLOAT || strchr(champ->texte, '.') != NULL)) { // empeche de mettre 2 points ou un point dans un entier
                    ch = 0; // annule le point
                } // fin check point
            } else if (key >= 32 && key <= 126) { // si cest du texte normal imprimable
                ch = key; // garde le caractere tel quel
            } // fin filtre type

            if (ch != 0 && champ->longueur < champ->max_len && champ->longueur < (int)sizeof(champ->texte) - 1) { // verifie quil reste de la place
                champ->texte[champ->longueur++] = (char)ch; // ajoute la lettre a la fin
                champ->texte[champ->longueur] = '\0'; // remet le caractere de fin de chaine
            } // fin ajout caractere
            key = GetCharPressed(); // lit la touche suivante
        } // fin while touches

        if (IsKeyPressed(KEY_BACKSPACE) && champ->longueur > 0) { // si on appuie sur effacer
            champ->texte[--champ->longueur] = '\0'; // recule la longueur et efface la derniere lettre
        } // fin backspace
    } // fin if actif

    DrawText(champ->label, (int)champ->rect.x, (int)champ->rect.y - 19, FONT_SIZE, WHITE); // ecrit le label juste au dessus
    DrawRectangleRec(champ->rect, BLACK); // dessine le fond noir de la case
    DrawRectangleLinesEx(champ->rect, champ->actif ? 2.0f : 1.0f, WHITE); // cadre blanc plus epais si actif
    DrawText(champ->texte, (int)champ->rect.x + 7, (int)champ->rect.y + 7, FONT_SIZE, WHITE); // affiche le texte tape dedans
} // fin de gerer_champ

/* ---------- AJOUT DANS S1 (LISTE), S2 (TABLEAU TRIE) ET S3 (ABR) ---------- */
static void valider_ajout_etudiant(UIState *st) { // appele quand on clique sur Valider dans le formulaire dajout
    if (st->f_nom.longueur == 0 || st->f_prenom.longueur == 0) { // verifie que le nom et prenom sont pas vides
        snprintf(st->statut, sizeof(st->statut), "Erreur : Nom et Prenom obligatoires."); // affiche erreur en bas
        return; // annule lajout
    } // fin verification

    int age = atoi(st->f_age.texte); // convertit lage texte en entier
    if (age < 15 || age > 99) age = 19; // met 19 ans par defaut si lage est absurde

    float notes[NB_MAT]; // tableau pour stocker les 5 notes
    for (int i = 0; i < NB_MAT; i++) { // boucle sur les 5 matieres
        notes[i] = (float)atof(st->f_notes[i].texte); // convertit chaque note en float
    } // fin boucle notes

    Etudiant nouveau = creer_etudiant(st->f_nom.texte, st->f_prenom.texte, age, st->f_sexe, notes); // cree letudient et calcule sa moyenne
    int n = st->nb_total; // sauvegarde lancien nombre detudients

    /* 1. Ajout dans S1 (Liste chainee via listes_chainees.c) */
    clock_t d1 = clock(); // lance le chrono pour S1
    st->s1_liste = ajouter_fin(st->s1_liste, nouveau); // ajoute letudient a la fin de la liste chainee
    double t_s1 = (double)(clock() - d1) / CLOCKS_PER_SEC; // calcule le temps mis par S1

    /* 2. Ajout dans S2 (Tableau trie via tableaux.c) */
    clock_t d2 = clock(); // lance le chrono pour S2
    Etudiant *tmp2 = (Etudiant *)realloc(st->s2_tab, (size_t)(n + 1) * sizeof(Etudiant)); // agrandit le tableau dune case
    if (tmp2) { // si realloc a marche
        st->s2_tab = tmp2; // met a jour le pointeur
        st->s2_tab[n] = nouveau; // met le nouveau a la fin
        tri_insertion(st->s2_tab, n + 1); // le remet a sa bonne place triee
    } // fin if tmp2
    double t_s2 = (double)(clock() - d2) / CLOCKS_PER_SEC; // calcule le temps mis par S2

    /* 3. Ajout dans S3 (ABR via arbre.c) */
    double t_s3 = inserer_abr(&st->s3_abr, nouveau); // insere dans labr et recupere directement le temps

    st->nb_total = n + 1; // incremente le compteur total detudients

    if (st->s_active == STRUCT_S1) st->dernier_temps_ms = t_s1 * 1000.0; // affiche le temps de S1 si S1 est actif
    else if (st->s_active == STRUCT_S2) st->dernier_temps_ms = t_s2 * 1000.0; // sinon temps de S2
    else st->dernier_temps_ms = t_s3 * 1000.0; // sinon temps de S3

    afficher_structure_active(st); // rafraichit le tableau affiche a lecran
    st->scroll = (st->nb_affiches > VISIBLE_ROWS) ? (st->nb_affiches - VISIBLE_ROWS) : 0; // descend le scroll en bas
    snprintf(st->statut, sizeof(st->statut), // ecrit le message de confirmation en bas
             "Ajoute : %s %s (Moy: %.2f) dans %s.",
             nouveau.nom, nouveau.prenom, nouveau.moyenne, nom_structure(st->s_active));
} // fin de valider_ajout_etudiant

static bool correspond_critere(const Etudiant *e, CritereRecherche crit, const char *val) { // teste si un etudient match la recherche
    if (crit == CRIT_MOYENNE) { // si on cherche par moyenne
        return comparer_moyenne(e->moyenne, (float)atof(val)) == 0; // compare avec tolerance epsilon
    } else if (crit == CRIT_AGE) { // si on cherche par age
        return e->age == atoi(val); // compare les entiers
    } else if (crit == CRIT_NOM) { // si on cherche par nom
        return strcmp(e->nom, val) == 0; // compare les chaines de caracteres
    } else if (crit == CRIT_PRENOM) { // si on cherche par prenom
        return strcmp(e->prenom, val) == 0; // compare les prenoms
    } // fin des criteres
    return false; // faux par defaut
} // fin de correspond_critere

/* ---------- RECHERCHE SELON S1, S2 OU S3 ---------- */
static void executer_recherche(UIState *st) { // lance la recherche quand on clique sur Chercher
    if (st->r_valeur.longueur == 0 || st->nb_total == 0) { // si rien nest ecrit ou base vide
        snprintf(st->statut, sizeof(st->statut), "Saisissez une valeur a rechercher."); // previent lutilisateur
        return; // sort de la fonction
    } // fin check

    double temps_sec = 0.0; // variable pour stocker le temps de recherche

    if (st->critere == CRIT_MOYENNE) { // si le critere est la moyenne on utilise les fonctions des structures
        float cible = (float)atof(st->r_valeur.texte); // convertit la moyenne cherchee en float
        if (st->s_active == STRUCT_S1) { // recherche sequentielle dans S1
            temps_sec = recherche_sequentielle_liste(st->s1_liste, cible); // appelle la fonction de listes_chainees.c
        } else if (st->s_active == STRUCT_S2) { // recherche dichotomique dans S2
            temps_sec = recherche_dichotomique(st->s2_tab, 0, st->nb_total - 1, cible); // appelle la fonction de tableaux.c
        } else { // recherche dans labr S3
            int nb_abr = 0; // compteur de resultats
            temps_sec = rechercher_abr(st->s3_abr, cible, &nb_abr); // appelle la fonction de arbre.c
        } // fin choix structure
    } // fin if moyenne

    /* Remplit la liste visuelle avec les etudiants trouves */
    free(st->liste_affichage); // vide lancien affichage
    st->liste_affichage = (Etudiant *)malloc((size_t)st->nb_total * sizeof(Etudiant)); // alloue de quoi mettre les resultats
    st->nb_affiches = 0; // remet le nombre de resultats a 0
    st->scroll = 0; // remet le scroll en haut

    clock_t d_vis = clock(); // chrono au cas ou on cherche par nom/prenom/age
    if (st->liste_affichage) { // si lallocation a reussi
        if (st->s_active == STRUCT_S1) { // si S1 actif on parcourt la liste
            for (T_List p = st->s1_liste; p != NULL; p = p->next) { // boucle sur les maillons
                if (correspond_critere(&p->value, st->critere, st->r_valeur.texte)) { // si ca correspond
                    st->liste_affichage[st->nb_affiches++] = p->value; // ajoute au resultat
                } // fin if match
            } // fin boucle S1
        } else if (st->s2_tab) { // sinon on parcourt le tableau
            for (int i = 0; i < st->nb_total; i++) { // boucle sur le tableau
                if (correspond_critere(&st->s2_tab[i], st->critere, st->r_valeur.texte)) { // si ca correspond
                    st->liste_affichage[st->nb_affiches++] = st->s2_tab[i]; // ajoute au resultat
                } // fin if match
            } // fin boucle tableau
        } // fin else
    } // fin if liste_affichage
    if (st->critere != CRIT_MOYENNE) { // si ce netait pas une recherche par moyenne
        temps_sec = (double)(clock() - d_vis) / CLOCKS_PER_SEC; // on prend le temps de cette boucle
    } // fin if

    st->dernier_temps_ms = temps_sec * 1000.0; // convertit en millisecondes
    snprintf(st->statut, sizeof(st->statut), // affiche le bilan de la recherche en bas
             "Recherche [%s = %s] : %d resultat(s) (%s).",
             nom_critere(st->critere), st->r_valeur.texte, st->nb_affiches, nom_structure(st->s_active));
} // fin de executer_recherche

/* ---------- SUPPRESSION SELON S1, S2 OU S3 ---------- */
static void executer_suppression(UIState *st) { // suprime les etudients qui correspondent au critere
    if (st->r_valeur.longueur == 0 || st->nb_total == 0) { // verifie quil y a quelque chose a suprimer
        snprintf(st->statut, sizeof(st->statut), "Rien a supprimer."); // message en bas
        return; // sort
    } // fin check

    int avant = st->nb_total; // retient combien detudients on avait avant
    double t_s1 = 0.0, t_s2 = 0.0, t_s3 = 0.0; // chronos pour les 3 structures

    /* 1. Suppression dans S1 (Liste chainee) */
    T_List p = st->s1_liste; // commence en tete de S1
    while (p != NULL) { // parcourt toute la liste
        T_List suiv = p->next; // sauvegarde le suivant avant de potentiellement liberer p
        if (correspond_critere(&p->value, st->critere, st->r_valeur.texte)) { // si letudient doit etre suprime
            t_s1 += supprimer_etudiant_liste(&st->s1_liste, p->value); // suprime le maillon et ajoute le temps
        } // fin if match
        p = suiv; // avance au suivant
    } // fin while S1

    /* 2. Suppression dans S2 (Tableau trie) */
    int n_s2 = st->nb_total; // taille courante du tableau
    for (int i = 0; i < n_s2; ) { // parcourt le tableau
        if (correspond_critere(&st->s2_tab[i], st->critere, st->r_valeur.texte)) { // si ca match
            t_s2 += supprimer_etudiant(st->s2_tab, &n_s2, st->s2_tab[i]); // suprime et decale les elements
        } else { // sinon
            i++; // avance seulement si on a pas suprime
        } // fin if
    } // fin for S2
    st->nb_total = n_s2; // met a jour la nouvelle taille totale

    /* 3. Suppression dans S3 (ABR) */
    if (st->critere == CRIT_MOYENNE) { // si suppression par moyenne
        float cible = (float)atof(st->r_valeur.texte); // recupere la moyenne cible
        int nb_cible = 0; // combien ont cette moyenne
        rechercher_abr(st->s3_abr, cible, &nb_cible); // compte les occurrences dans labr
        for (int k = 0; k < nb_cible; k++) { // suprime chaque occurrence
            t_s3 += supprimer_abr(&st->s3_abr, cible); // appelle supprimer_abr (3 cas)
        } // fin for
    } else { // si suppression par nom/prenom/age
        clock_t d3 = clock(); // lance le chrono
        detruit_arbre(&st->s3_abr); // reconstruit labr proprement depuis S1
        for (T_List cur = st->s1_liste; cur != NULL; cur = cur->next) { // parcourt S1 restant
            inserer_abr(&st->s3_abr, cur->value); // reinsere dans labr
        } // fin for
        t_s3 = (double)(clock() - d3) / CLOCKS_PER_SEC; // calcule le temps
    } // fin else

    if (st->s_active == STRUCT_S1) st->dernier_temps_ms = t_s1 * 1000.0; // affiche temps S1
    else if (st->s_active == STRUCT_S2) st->dernier_temps_ms = t_s2 * 1000.0; // affiche temps S2
    else st->dernier_temps_ms = t_s3 * 1000.0; // affiche temps S3

    afficher_structure_active(st); // met a jour laffichage ecran
    snprintf(st->statut, sizeof(st->statut), // affiche combien ont ete suprimes
             "Supprime : %d etudiant(s) avec [%s = %s] (%s).",
             avant - st->nb_total, nom_critere(st->critere), st->r_valeur.texte, nom_structure(st->s_active));
} // fin de executer_suppression

/* ---------- TRI CROISSANT SELON S1, S2 OU S3 ---------- */
static void executer_tri(UIState *st) { // appele quand on clique sur le bouton Trier
    if (st->nb_total <= 0) { // si la base est vide
        snprintf(st->statut, sizeof(st->statut), "Aucun etudiant a trier."); // message en bas
        return; // sort
    } // fin check

    double temps_sec = 0.0; // chrono pour le tri

    if (st->s_active == STRUCT_S1) { // si S1 Liste est active
        /* Trie la liste chainee S1 en place avec tri_rapide_liste */
        clock_t d = clock(); // debut chrono
        st->s1_liste = tri_rapide_liste(st->s1_liste); // trie la liste chainee par moyenne croissante
        temps_sec = (double)(clock() - d) / CLOCKS_PER_SEC; // fin chrono
    } else if (st->s_active == STRUCT_S2) { // si S2 Tableau trie est actif
        /* S2 est deja trie croissant par moyenne */
        clock_t d = clock(); // debut chrono
        tri_insertion(st->s2_tab, st->nb_total); // verifie le tri par insertion
        temps_sec = (double)(clock() - d) / CLOCKS_PER_SEC; // fin chrono
    } else { // si S3 ABR est actif
        /* S3 (ABR) : le parcours infixe est deja dans l'ordre croissant */
        clock_t d = clock(); // debut chrono
        afficher_structure_active(st); // fait le parcours infixe croissant
        temps_sec = (double)(clock() - d) / CLOCKS_PER_SEC; // fin chrono
        st->dernier_temps_ms = temps_sec * 1000.0; // met a jour le temps en ms
        snprintf(st->statut, sizeof(st->statut), "Liste triee affichee (%s).", nom_structure(st->s_active)); // statut
        return; // sort directement
    } // fin if/else

    st->dernier_temps_ms = temps_sec * 1000.0; // convertit en ms
    afficher_structure_active(st); // affiche la liste triee a lecran
    snprintf(st->statut, sizeof(st->statut), "Liste triee affichee (%s).", nom_structure(st->s_active)); // statut
} // fin de executer_tri

/* ---------- TOP-K SELON S1 (LISTE), S2 (TABLEAU TRIE) OU S3 (ABR) ---------- */
static void executer_topk(UIState *st) { // affiche les K meilleurs etudients
    int k = atoi(st->champ_k.texte); // lit la valeur K dans la case
    if (k <= 0) k = 10; // met 10 par defaut si invalide
    if (k > st->nb_total) k = st->nb_total; // limite K au nombre total detudients

    free(st->liste_affichage); // libere lancien affichage
    st->liste_affichage = NULL; // remet a NULL
    st->nb_affiches = 0; // remet a 0
    st->scroll = 0; // scroll en haut

    if (k <= 0) return; // si base vide on sort

    st->liste_affichage = (Etudiant *)malloc((size_t)k * sizeof(Etudiant)); // alloue juste la place pour K etudients
    if (!st->liste_affichage) return; // sort si echec malloc

    double temps_sec = 0.0; // chrono

    if (st->s_active == STRUCT_S1) { // pour S1 on copie la liste et on fait un tri rapide
        /* Copie de S1 pour ne pas modifier son ordre d'insertion, puis tri_rapide_liste */
        T_List copie = NULL, q_copie = NULL; // tete et queue de la copie
        for (T_List p = st->s1_liste; p != NULL; p = p->next) { // parcourt S1
            T_List m = creer_maillon(p->value); // duplique le maillon
            if (!m) break; // stop si plus de ram
            if (!copie) { copie = m; q_copie = m; } // premier element
            else { q_copie->next = m; q_copie = m; } // elements suivants
        } // fin copie

        clock_t d = clock(); // lance le chrono sur le tri et lecture des K derniers
        copie = tri_rapide_liste(copie); // trie la copie par ordre croissant
        T_List p = copie; // pointeur pour avancer jusquaux K derniers
        for (int i = 0; i < st->nb_total - k && p != NULL; i++) { // saute les (n - k) plus faibles
            p = p->next; // avance
        } // fin saut
        /* Remplit les k meilleurs en ordre decroissant */
        for (int i = k - 1; i >= 0 && p != NULL; i--) { // remplit le tableau a lenvers pour avoir le 1er en haut
            st->liste_affichage[i] = p->value; // copie letudient
            p = p->next; // avance
        } // fin remplissage
        temps_sec = (double)(clock() - d) / CLOCKS_PER_SEC; // arrete le chrono
        st->nb_affiches = k; // K etudients affiches
        detruire_liste(copie); // libere la liste temporaire
    } else if (st->s_active == STRUCT_S2) { // pour S2 cest deja trie donc lecture directe des K derniers
        clock_t d = clock(); // lance le chrono
        for (int i = 0; i < k; i++) { // boucle sur les K derniers indices du tableau
            st->liste_affichage[i] = st->s2_tab[st->nb_total - 1 - i]; // prend depuis la fin
        } // fin for
        temps_sec = (double)(clock() - d) / CLOCKS_PER_SEC; // arrete le chrono
        st->nb_affiches = k; // K etudients affiches
    } else { // pour S3 on fait un parcours infixe inverse sur labr
        int nb_trouves = 0; // compteur
        temps_sec = top_k_abr(st->s3_abr, st->liste_affichage, k, &nb_trouves); // appelle top_k_abr de arbre.c
        st->nb_affiches = nb_trouves; // nombre daffiches
    } // fin if/else

    st->dernier_temps_ms = temps_sec * 1000.0; // convertit en ms
    snprintf(st->statut, sizeof(st->statut), "Top-%d affiche (%s).", st->nb_affiches, nom_structure(st->s_active)); // statut
} // fin de executer_topk

static void dessiner_panneau_ajout(UIState *st, Rectangle box) { // dessine le formulaire pour ajouter un etudient
    DrawRectangleLinesEx(box, 1.0f, WHITE); // dessine le cadre blanc autour du formulaire
    int x = (int)box.x + 12; // marge gauche
    int y = (int)box.y + 24; // marge haute pour laisser la place aux labels

    st->f_nom.rect    = (Rectangle){(float)x, (float)y, 135, 30}; // position de la case Nom
    st->f_prenom.rect = (Rectangle){(float)(x + 145), (float)y, 135, 30}; // position de la case Prenom
    st->f_age.rect    = (Rectangle){(float)(x + 290), (float)y, 55, 30}; // position de la case Age

    gerer_champ(&st->f_nom); // dessine et gere la saisie du Nom
    gerer_champ(&st->f_prenom); // dessine et gere la saisie du Prenom
    gerer_champ(&st->f_age); // dessine et gere la saisie de lAge

    DrawText("Sexe", x + 355, y - 19, FONT_SIZE, WHITE); // ecrit le titre Sexe
    if (dessiner_bouton((Rectangle){(float)(x + 355), (float)y, 45, 30}, // bouton qui alterne M et F au clic
                        st->f_sexe == 'M' ? "M" : "F", false)) {
        st->f_sexe = (st->f_sexe == 'M') ? 'F' : 'M'; // inverse le sexe
    } // fin bouton sexe

    for (int i = 0; i < NB_MAT; i++) { // dessine les 5 cases de notes cote a cote
        st->f_notes[i].rect = (Rectangle){(float)(x + 415 + i * 62), (float)y, 54, 30}; // decale chaque case de 62px
        gerer_champ(&st->f_notes[i]); // gere la saisie de la note i
    } // fin boucle notes

    if (dessiner_bouton((Rectangle){(float)(x + 735), (float)y, 105, 30}, "Valider", true)) { // bouton Valider en blanc
        valider_ajout_etudiant(st); // ajoute letudient aux 3 structures
    } // fin bouton valider
    if (dessiner_bouton((Rectangle){(float)(x + 850), (float)y, 85, 30}, "Fermer", false)) { // bouton Fermer
        st->mode_ui = MODE_UI_NORMAL; // referme le panneau dajout
    } // fin bouton fermer
} // fin de dessiner_panneau_ajout

static void dessiner_panneau_recherche(UIState *st, Rectangle box) { // dessine le panneau de recherche et suppression
    DrawRectangleLinesEx(box, 1.0f, WHITE); // cadre blanc du panneau
    int x = (int)box.x + 12; // marge gauche
    int y = (int)box.y + 22; // marge haute

    DrawText("Critere :", x, y + 6, FONT_SIZE, WHITE); // texte Critere :
    for (int i = 0; i < 4; i++) { // boucle pour dessiner les 4 boutons (Moyenne, Nom, Prenom, Age)
        Rectangle r = {(float)(x + 85 + i * 95), (float)y, 88, 30}; // rectangle du bouton i
        if (dessiner_bouton(r, nom_critere((CritereRecherche)i), (int)st->critere == i)) { // si on clique sur un critere
            st->critere = (CritereRecherche)i; // change le critere actif
            st->r_valeur.type = (st->critere == CRIT_MOYENNE) ? TYPE_FLOAT : // adapte le filtre clavier (float, int ou texte)
                                (st->critere == CRIT_AGE)     ? TYPE_INT : TYPE_TEXT;
            st->r_valeur.texte[0] = '\0'; // vide la case de saisie
            st->r_valeur.longueur = 0; // remet la longueur a zero
        } // fin if clic critere
    } // fin boucle criteres

    st->r_valeur.rect = (Rectangle){(float)(x + 480), (float)y, 160, 30}; // position de la case Valeur
    st->r_valeur.label = "Valeur :"; // titre de la case
    gerer_champ(&st->r_valeur); // dessine et gere la case Valeur

    if (dessiner_bouton((Rectangle){(float)(x + 650), (float)y, 105, 30}, "Chercher", true)) { // bouton Chercher
        executer_recherche(st); // lance la recherche
    } // fin bouton chercher
    if (dessiner_bouton((Rectangle){(float)(x + 765), (float)y, 105, 30}, "Supprimer", false)) { // bouton Supprimer
        executer_suppression(st); // lance la suppression
    } // fin bouton supprimer
    if (dessiner_bouton((Rectangle){(float)(x + 880), (float)y, 65, 30}, "Tout", false)) { // bouton Tout pour enlever le filtre
        afficher_structure_active(st); // reaffiche toute la base
        snprintf(st->statut, sizeof(st->statut), "Affichage complet (%d etudiants).", st->nb_affiches); // message en bas
    } // fin bouton tout
} // fin de dessiner_panneau_recherche

static void dessiner_vue_liste(const UIState *st, Rectangle zone) { // dessine le tableau des etudients au centre
    int x0 = (int)zone.x + 15; // marge gauche interieure
    int y0 = (int)zone.y + 10; // marge haute interieure

    DrawText(TextFormat("Affiches : %d / %d  |  Ligne : %d", // affiche le compteur en haut du tableau
                        st->nb_affiches, st->nb_total, st->nb_affiches > 0 ? st->scroll + 1 : 0),
             x0, y0, FONT_SIZE, WHITE);

    int y_hdr = y0 + 26; // position verticale des titres de colonnes
    DrawLine((int)zone.x, y_hdr + 22, (int)(zone.x + zone.width), y_hdr + 22, WHITE); // ligne horizontale sous lentete

    int c_idx   = x0;       // colonne numero de ligne
    int c_nom   = x0 + 65;  // colonne Nom
    int c_pren  = x0 + 235; // colonne Prenom
    int c_age   = x0 + 405; // colonne Age
    int c_sexe  = x0 + 475; // colonne Sexe
    int c_notes = x0 + 545; // colonne des 5 notes
    int c_moy   = x0 + 835; // colonne Moyenne

    DrawText("#", c_idx, y_hdr, FONT_SIZE, WHITE); // ecrit #
    DrawText("Nom", c_nom, y_hdr, FONT_SIZE, WHITE); // ecrit Nom
    DrawText("Prenom", c_pren, y_hdr, FONT_SIZE, WHITE); // ecrit Prenom
    DrawText("Age", c_age, y_hdr, FONT_SIZE, WHITE); // ecrit Age
    DrawText("Sexe", c_sexe, y_hdr, FONT_SIZE, WHITE); // ecrit Sexe
    DrawText("Notes (N1..N5)", c_notes, y_hdr, FONT_SIZE, WHITE); // ecrit Notes
    DrawText("Moyenne", c_moy, y_hdr, FONT_SIZE, WHITE); // ecrit Moyenne

    int y_rows = y_hdr + 30; // position Y de la premiere ligne detudient
    int max_rows = (int)((zone.height - 75) / 28); // calcule combien de lignes tiennent dans la hauteur du cadre
    for (int i = 0; i < max_rows && (st->scroll + i) < st->nb_affiches; i++) { // boucle uniquement sur les lignes visibles
        int idx = st->scroll + i; // indice reel de letudient avec le scroll
        int y = y_rows + i * 28; // position Y de cette ligne
        const Etudiant *e = &st->liste_affichage[idx]; // pointeur vers letudient a dessiner

        DrawText(TextFormat("%d", idx + 1), c_idx, y, FONT_SIZE, WHITE); // dessine son numero
        DrawText(e->nom, c_nom, y, FONT_SIZE, WHITE); // dessine son nom
        DrawText(e->prenom, c_pren, y, FONT_SIZE, WHITE); // dessine son prenom
        DrawText(TextFormat("%d", e->age), c_age, y, FONT_SIZE, WHITE); // dessine son age
        DrawText(TextFormat("%c", e->sexe), c_sexe, y, FONT_SIZE, WHITE); // dessine son sexe
        DrawText(TextFormat("%.1f  %.1f  %.1f  %.1f  %.1f", // dessine les 5 notes alignees
                            e->notes[0], e->notes[1], e->notes[2], e->notes[3], e->notes[4]),
                 c_notes, y, FONT_SIZE, WHITE);
        DrawText(TextFormat("%.2f", e->moyenne), c_moy, y, FONT_SIZE, WHITE); // dessine sa moyenne
    } // fin boucle lignes
} // fin de dessiner_vue_liste

static const char *FICHIERS_GRAPHES[6] = { // liste des 6 images png generees par gnuplot
    "courbe_ajout.png",             // image 1 : ajout
    "courbe_recherche.png",         // image 2 : recherche
    "courbe_suppression.png",       // image 3 : suppression
    "courbe_affichage_trie.png",    // image 4 : affichage trie
    "courbe_topk.png",              // image 5 : top-k et tas max
    "courbe_meilleur_pire_cas.png"  // image 6 : meilleur vs pire cas
}; // fin tableau fichiers

static const char *TITRES_GRAPHES[6] = { // titres affiches au dessus de chaque courbe dans lui
    "1/6 : Ajout",                  // titre 1
    "2/6 : Recherche",              // titre 2
    "3/6 : Suppression",            // titre 3
    "4/6 : Affichage trie",         // titre 4
    "5/6 : Top-K + Tas Max",        // titre 5
    "6/6 : Meilleur vs Pire cas"    // titre 6
}; // fin tableau titres

static void charger_graphe_index(UIState *st, int idx) { // charge en memoire graphique la courbe numero idx
    st->graphe_index = (idx + 6) % 6; // boucle entre 0 et 5 meme si idx est negatif
    if (st->graphe_charge) { // si une texture etait deja chargee
        UnloadTexture(st->tex_graphe); // on la libere avant den charger une autre
        st->graphe_charge = false; // remet le flag a faux
    } // fin dechargement
    if (FileExists(FICHIERS_GRAPHES[st->graphe_index])) { // verifie que le fichier png existe sur le disque
        st->tex_graphe = LoadTexture(FICHIERS_GRAPHES[st->graphe_index]); // charge limage png
        st->graphe_charge = true; // indique que limage est prete a etre dessinee
    } // fin chargement
} // fin de charger_graphe_index

void lancer_interface_graphique(void) { // fonction principale de linterface graphique
    const int W = 1240; // largeur de la fenetre en pixels
    const int H = 720;  // hauteur de la fenetre en pixels

    InitWindow(W, H, "Gestion Etudiants - S1 / S2 / S3"); // ouvre la fenetre raylib
    SetTargetFPS(60); // bloque a 60 images par seconde pour pas surcharger le cpu

    UIState st = {0}; // initialise toute la structure detat a zero
    st.s_active = STRUCT_S1; // commence sur S1 Liste par defaut
    st.v_active = VUE_LISTE; // commence sur la vue Liste
    st.mode_gen = GEN_ALEATOIRE; // mode de generation aleatoire par defaut
    st.mode_ui  = MODE_UI_NORMAL; // aucun panneau ouvert au demarage
    st.critere  = CRIT_MOYENNE; // critere de recherche sur Moyenne par defaut
    st.f_sexe   = 'M'; // sexe M par defaut dans le formulaire

    st.champ_n  = creer_champ((Rectangle){250, 76, 95, 30}, "1000", 6, "N :", TYPE_INT); // cree la case N avec 1000 par defaut
    st.champ_k  = creer_champ((Rectangle){470, 76, 65, 30}, "10", 4, "K :", TYPE_INT); // cree la case K avec 10 par defaut

    st.f_nom    = creer_champ((Rectangle){0}, "Benali", 30, "Nom", TYPE_TEXT); // champ Nom pre-rempli
    st.f_prenom = creer_champ((Rectangle){0}, "Ilyes", 30, "Prenom", TYPE_TEXT); // champ Prenom pre-rempli
    st.f_age    = creer_champ((Rectangle){0}, "20", 2, "Age", TYPE_INT); // champ Age pre-rempli

    const char *lbl_notes[NB_MAT] = {"N1", "N2", "N3", "N4", "N5"}; // labels des 5 matieres
    for (int i = 0; i < NB_MAT; i++) { // initialise les 5 cases de notes a 14.0
        st.f_notes[i] = creer_champ((Rectangle){0}, "14.0", 5, lbl_notes[i], TYPE_FLOAT); // cree chaque case note
    } // fin init notes

    st.r_valeur = creer_champ((Rectangle){0}, "12.50", 20, "Valeur :", TYPE_FLOAT); // case valeur recherche pre-remplie

    int n_init = 0; // nombre detudients lus depuis le fichier binaire
    Etudiant *init_tab = charger_base_binaire(FICHIER_BIN_ETUDIANTS, &n_init); // tente de charger etudiants.bin au lancement
    if (init_tab != NULL && n_init > 0) { // si le fichier contenait des etudients sauvegardes
        charger_dans_les_3_structures(&st, init_tab, n_init); // remplit S1, S2 et S3 avec
        free(init_tab); // libere le tableau temporaire
        afficher_structure_active(&st); // affiche les etudients recuperes
        snprintf(st.statut, sizeof(st.statut), // affiche message de recuperation
                 "Recupere %d etudiant(s) depuis %s.", st.nb_total, FICHIER_BIN_ETUDIANTS);
    } else { // si le fichier etait vide ou inexistant
        snprintf(st.statut, sizeof(st.statut), "Pret. Cliquez sur Generer, Ajouter ou Rechercher."); // message daccueil
    } // fin chargement initial

    while (!WindowShouldClose() && !st.demander_quitter) { // boucle infinie tant quon ferme pas la fenetre
        int wheel = (int)GetMouseWheelMove(); // lit le mouvement de la molette souris
        if (wheel != 0 && st.v_active == VUE_LISTE) { // si on tourne la molette sur la liste
            st.scroll -= wheel * 4; // decale de 4 lignes par cran de molette
            borner_scroll(&st); // empeche de depasser les limites
        } // fin gestion molette

        BeginDrawing(); // commence le dessin de la frame
        ClearBackground(BLACK); // efface lecran en noir

        DrawText("GESTION ANNUAIRE ETUDIANTS", 20, 14, FONT_SIZE, WHITE); // titre principal en haut a gauche
        DrawLine(0, 44, W, 44, WHITE); // ligne de separation sous le titre
        DrawLine(230, 44, 230, H - 30, WHITE); // ligne verticale qui separe le menu de gauche

        /* Boutons S1 (Liste chainee), S2 (Tableau trie), S3 (ABR) */
        DrawText("Structure :", 20, 58, FONT_SIZE, WHITE); // titre de la section structures
        for (int i = 0; i < 3; i++) { // dessine les 3 boutons S1, S2, S3
            Rectangle r = {20, 82 + i * 40, 190, 32}; // position de chaque bouton
            if (dessiner_bouton(r, nom_structure((StructureActive)i), (int)st.s_active == i)) { // si on clique sur lun deux
                st.s_active = (StructureActive)i; // change la structure active
                afficher_structure_active(&st); // met a jour laffichage selon la structure choisie
                snprintf(st.statut, sizeof(st.statut), "Structure active : %s", nom_structure(st.s_active)); // affiche en bas
            } // fin clic structure
        } // fin boucle structures

        DrawText("Generation :", 20, 220, FONT_SIZE, WHITE); // titre section mode de generation
        if (dessiner_bouton((Rectangle){20, 245, 190, 32}, nom_mode_gen(st.mode_gen), false)) { // bouton qui cycle entre les 5 modes
            st.mode_gen = (ModeGeneration)(((int)st.mode_gen + 1) % 5); // passe au mode suivant
        } // fin bouton mode

        DrawText("Vue :", 20, 300, FONT_SIZE, WHITE); // titre section vue
        if (dessiner_bouton((Rectangle){20, 325, 190, 32}, "Liste", st.v_active == VUE_LISTE)) { // bouton vue Liste
            st.v_active = VUE_LISTE; // passe en affichage tableau
        } // fin bouton Liste
        if (dessiner_bouton((Rectangle){20, 365, 190, 32}, "Courbes", st.v_active == VUE_GRAPHES)) { // bouton vue Courbes
            st.v_active = VUE_GRAPHES; // passe en affichage courbes
            if (!FileExists(FICHIERS_GRAPHES[0])) { // si les courbes sont pas encore generees
                generer_courbes_gnuplot(); // lance le benchmark et gnuplot
            } // fin generation courbes
            charger_graphe_index(&st, st.graphe_index); // charge la courbe actuelle
        } // fin bouton Courbes

        gerer_champ(&st.champ_n); // dessine et gere la case N
        if (dessiner_bouton((Rectangle){355, 76, 100, 30}, "Generer", false)) { // bouton Generer
            int n = atoi(st.champ_n.texte); // lit le nombre N tape
            if (n > 0 && n <= MAX_AFFICHAGE) { // verifie que N est valide (entre 1 et 20000)
                clock_t d = clock(); // lance le chrono
                Etudiant *base = generer_base(n, st.mode_gen); // genere N etudients selon le mode choisi
                charger_dans_les_3_structures(&st, base, n); // remplit S1, S2 et S3
                free(base); // libere le tableau temporaire
                st.dernier_temps_ms = ((double)(clock() - d) / CLOCKS_PER_SEC) * 1000.0; // calcule le temps total
                afficher_structure_active(&st); // affiche la structure active
                snprintf(st.statut, sizeof(st.statut), "%d etudiants generes (%s).", n, nom_mode_gen(st.mode_gen)); // statut
            } else { // si N est hors limite
                snprintf(st.statut, sizeof(st.statut), "N invalide (1..%d).", MAX_AFFICHAGE); // message derreur
            } // fin check N
        } // fin bouton Generer

        gerer_champ(&st.champ_k); // dessine et gere la case K
        if (dessiner_bouton((Rectangle){545, 76, 95, 30}, "Top-K", false)) { // bouton Top-K
            executer_topk(&st); // lance le classement des K meilleurs
        } // fin bouton Top-K

        if (dessiner_bouton((Rectangle){650, 76, 85, 30}, "Trier", false)) { // bouton Trier
            executer_tri(&st); // trie et affiche la structure active
        } // fin bouton Trier

        if (dessiner_bouton((Rectangle){745, 76, 130, 30}, "+ Ajouter...", st.mode_ui == MODE_UI_AJOUT)) { // bouton + Ajouter
            st.mode_ui = (st.mode_ui == MODE_UI_AJOUT) ? MODE_UI_NORMAL : MODE_UI_AJOUT; // ouvre ou ferme le formulaire dajout
        } // fin bouton Ajouter

        if (dessiner_bouton((Rectangle){885, 76, 165, 30}, "Rechercher / Suppr", st.mode_ui == MODE_UI_RECHERCHE)) { // bouton Rechercher/Suppr
            st.mode_ui = (st.mode_ui == MODE_UI_RECHERCHE) ? MODE_UI_NORMAL : MODE_UI_RECHERCHE; // ouvre ou ferme le panneau recherche
        } // fin bouton Recherche

        int top_zone = 120; // position Y haute du cadre principal
        if (st.mode_ui == MODE_UI_AJOUT) { // si le formulaire dajout est ouvert
            dessiner_panneau_ajout(&st, (Rectangle){250, 118, 965, 64}); // dessine le formulaire
            top_zone = 192; // decale le cadre principal vers le bas
        } else if (st.mode_ui == MODE_UI_RECHERCHE) { // si le panneau recherche est ouvert
            dessiner_panneau_recherche(&st, (Rectangle){250, 118, 965, 64}); // dessine le panneau recherche
            top_zone = 192; // decale le cadre principal vers le bas
        } // fin panneaux

        Rectangle zone = {250, (float)top_zone, 965, (float)(H - 78 - top_zone)}; // rectangle du grand cadre central
        DrawRectangleLinesEx(zone, 1.0f, WHITE); // dessine le contour blanc du cadre central

        if (st.v_active == VUE_LISTE) { // si on est en mode Liste
            dessiner_vue_liste(&st, zone); // dessine le tableau des etudients
        } else { // sinon on est en mode Courbes
            /* Barre de navigation entre les 6 courbes */
            DrawText(TITRES_GRAPHES[st.graphe_index], 270, top_zone + 14, FONT_SIZE, WHITE); // affiche le titre de la courbe (ex: 1/6 : Ajout)

            if (dessiner_bouton((Rectangle){680, (float)(top_zone + 8), 110, 28}, "< Precedent", false)) { // bouton courbe precedente
                charger_graphe_index(&st, st.graphe_index - 1); // charge la courbe davant
            } // fin precedent
            if (dessiner_bouton((Rectangle){800, (float)(top_zone + 8), 110, 28}, "Suivant >", false)) { // bouton courbe suivante
                charger_graphe_index(&st, st.graphe_index + 1); // charge la courbe dapres
            } // fin suivant
            if (dessiner_bouton((Rectangle){920, (float)(top_zone + 8), 130, 28}, "Recalculer", false)) { // bouton pour relancer les mesures
                generer_courbes_gnuplot(); // recalcule tout avec gnuplot
                charger_graphe_index(&st, st.graphe_index); // recharge limage
                snprintf(st.statut, sizeof(st.statut), "Courbes recalculees avec gnuplot."); // message en bas
            } // fin recalculer

            if (st.graphe_charge) { // si limage de la courbe est bien chargee
                /* Adapte automatiquement la taille de l'image au cadre */
                Rectangle src = {0, 0, (float)st.tex_graphe.width, (float)st.tex_graphe.height}; // taille originale de limage
                Rectangle dst = {265, (float)(top_zone + 44), zone.width - 20, zone.height - 52}; // taille cible dans le cadre
                DrawTexturePro(st.tex_graphe, src, dst, (Vector2){0, 0}, 0.0f, WHITE); // dessine limage redimensionnee proprement
            } else { // si gnuplot na pas pu generer limage
                DrawText("Courbe introuvable (verifiez que gnuplot est installe).", // message derreur
                         270, top_zone + 60, FONT_SIZE, WHITE);
            } // fin affichage image
        } // fin vue courbes

        DrawText("Fichier binaire :", 250, H - 64, FONT_SIZE, WHITE); // label pour les boutons de sauvegarde en bas
        if (dessiner_bouton((Rectangle){395, (float)(H - 70), 255, 30}, // bouton sauvegarder et quitter
                            "Enregistrer .bin & Quitter", false)) {
            /* Recupere les etudiants de S1 pour les sauvegarder dans .bin */
            Etudiant *a_sauver = (st.nb_total > 0) ? (Etudiant *)malloc((size_t)st.nb_total * sizeof(Etudiant)) : NULL; // alloue un tableau temporaire
            int idx = 0; // compteur
            for (T_List p = st.s1_liste; p != NULL && a_sauver != NULL; p = p->next) { // copie S1 dans le tableau
                a_sauver[idx++] = p->value; // copie chaque etudient
            } // fin copie
            sauvegarder_base_binaire(FICHIER_BIN_ETUDIANTS, a_sauver, idx); // ecrit dans etudiants.bin
            free(a_sauver); // libere le tableau temporaire
            st.demander_quitter = true; // demande a fermer la boucle principale
        } // fin bouton sauvegarder
        if (dessiner_bouton((Rectangle){665, (float)(H - 70), 275, 30}, // bouton quitter sans garder les donnees
                            "Quitter (Laisser .bin vide)", false)) {
            vider_fichier_binaire(FICHIER_BIN_ETUDIANTS); // vide etudiants.bin
            st.demander_quitter = true; // ferme la boucle principale
        } // fin bouton quitter vide

        DrawLine(0, H - 30, W, H - 30, WHITE); // ligne au dessus de la barre detat
        DrawText(TextFormat("%s  |  Temps : %.3f ms", st.statut, st.dernier_temps_ms), // affiche le statut et le chrono tout en bas
                 20, H - 23, FONT_SIZE, WHITE);

        EndDrawing(); // termine le dessin de la frame et laffiche a lecran
    } // fin de la boucle while principale

    if (st.graphe_charge) UnloadTexture(st.tex_graphe); // libere la texture de la courbe en memoire GPU
    nettoyer_fichiers_courbes(); // suprime automatiquement tous les fichiers .png, .dat et .gp a la fermeture
    detruire_liste(st.s1_liste); // libere tous les maillons de S1
    detruit_arbre(&st.s3_abr); // libere tous les noeuds de S3
    free(st.s2_tab);
    free(st.liste_affichage); 
    CloseWindow(); 
} 