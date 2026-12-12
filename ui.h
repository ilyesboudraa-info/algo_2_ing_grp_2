#ifndef UI_H
#define UI_H

#include "listes_chainees.h" // on ramene les fonctions pour la liste chainee S1
#include "tableaux.h"        // on ramene les fonctions pour le tableau trie S2
#include "arbre.h"           // on ramene les fonctions pour labr S3
#include "benchmark.h"       // on ramene le benchmark pour tracer les courbes gnuplot
#include <stdio.h>           // pour snprintf, fopen et les entrees sorties
#include <stdlib.h>          // pour malloc, realloc, free, atoi et atof
#include <string.h>          // pour memcpy, strcmp, strlen et strchr
#include <time.h> //mesurer le temps
#include "etudiant.h"
#include "raylib.h" 


extern const char *NOMS_MODES[];
extern const char *NOMS_STRUCTS[];
extern const char *NOMS_CRITERES[];
extern const char *FICHIERS_PNG[];
extern const char *TITRES_PNG[];

typedef enum {
    STRUCT_S1 = 0,
    STRUCT_S2 = 1,
    STRUCT_S3 = 2
} StructureActive;

typedef enum {
    VUE_LISTE = 0,
    VUE_GRAPHES = 1
} VueActive;

#define MAX_AFFICHAGE         20000 // nombre maximum detudients quon peut generer dun coup
#define FONT_SIZE             16    // taille du texte dans toute lapplication
#define VISIBLE_ROWS          12    // nombre de lignes visibles en meme temps dans le tableau
#define FICHIER_BIN_ETUDIANTS "etudiants.bin" // nom du fichier binaire pour sauvegarder la base

typedef enum { MODE_NORMAL = 0, MODE_AJOUT, MODE_RECHERCHE } ModeUI; // etats de la barre du haut (aucun panneau, ajout, ou recherche)
typedef enum { CRIT_MOYENNE = 0, CRIT_NOM, CRIT_PRENOM, CRIT_AGE } Critere; // criteres possibles pour chercher ou suprimer
typedef enum { TYPE_INT = 0, TYPE_FLOAT, TYPE_TEXT } TypeChamp; // type de caractere autorise dans une case de saisie

typedef struct { 
    Rectangle rect;    // position x, y et largeur, hauteur a lecran
    char texte[50];    // ce que lutilisateur a tape dedans
    int len, max_len;  // longueur actuelle et limite max de caracteres
    bool actif;        // vrai si on a cliquer dedans et quelle a le focus clavier
    const char *label; // petit titre ecrit juste au dessus de la case
    TypeChamp type;    // filtre clavier (entier, decimal ou texte)
} Champ; 

typedef struct { // structure principale qui garde tout letat de linterface
    StructureActive s_active; // quelle structure est selectionner (S1, S2 ou S3)
    VueActive v_active;       // si on affiche la liste ou les courbes gnuplot
    ModeGeneration mode_gen;  // mode de generation (aleatoire, croissant, equilibre...)
    ModeUI mode_ui;           // quel panneau est ouvert en haut
    Critere critere;          // critere actif dans le panneau recherche

    Champ champ_n, champ_k; // cases de saisie pour N (generation) et K (Top-K)
    Champ f_nom, f_prenom, f_age, f_notes[NB_MAT]; // cases du formulaire dajout (nom, prenom, age et 5 notes)
    char f_sexe; // caractere 'M' ou 'F' pour le sexe dans le formulaire
    Champ r_valeur; // case pour taper la valeur a chercher ou suprimer

    T_List s1_liste;  // S1 : notre liste chainee
    Etudiant *s2_tab; // S2 : notre tableau dynamique trie par moyenne
    Noeud *s3_abr;    // S3 : la racine de notre arbre binaire de recherche
    int nb_total;     // nombre total detudients actuellement en memoire

    Etudiant *affichage; // tableau temporaire qui contient ce quon affiche a lecran
    int nb_affiches, scroll; // nombre detudients affiches et decalage de la molette

    double temps_ms;  // temps en milliseconde de la derniere operation faite
    char statut[220]; // message dinformation afficher tout en bas
    bool quitter;     // passe a true quand on clique sur un bouton quitter

    Texture2D tex_graphe; // image chargee en memoire graphique pour afficher une courbe
    bool graphe_charge;   // vrai si une image png est bien chargee
    int graphe_idx;       // numero de la courbe afficher (de 0 a 5)
} UIState; // nom de letat global de linterface

void remplir_depuis_abr(Noeud *r, Etudiant *dest, int *idx);
void synchroniser_structures(UIState *st, const Etudiant *src, int n);
void rafraichir_affichage(UIState *st);
bool bouton(Rectangle r, const char *txt, bool actif);
int filtre_numerique(int key);
Champ creer_champ(Rectangle r, const char *init, int max_len, const char *label, TypeChamp type);
void gerer_champ(Champ *c);
bool match_critere(const Etudiant *e, Critere crit, const char *val);
void action_ajouter(UIState *st);
void action_rechercher(UIState *st);
void action_supprimer(UIState *st);
void action_trier(UIState *st);
void action_topk(UIState *st);
void charger_graphe(UIState *st, int idx);
void dessiner_panneaux_et_liste(UIState *st);
double ms_depuis(clock_t d);

#endif