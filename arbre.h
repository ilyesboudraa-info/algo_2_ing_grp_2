#ifndef ARBRE_H
#define ARBRE_H

#include "etudiant.h"

typedef struct Noeud {
    Etudiant etudiant;
    struct Noeud *gauche;
    struct Noeud *droite;
} Noeud;

Noeud *creer_noeud(Etudiant e);


double inserer_abr(Noeud **racine, Etudiant e);
double rechercher_abr(Noeud *racine, float moyenne, int *nb);   /* nb = nombre trouve */
double supprimer_abr(Noeud **racine, float moyenne);
double parcours_croissant(Noeud *racine);                       /* affiche */
double top_k_abr(Noeud *racine, Etudiant resultat[], int k, int *nb);
double detruit_arbre(Noeud **racine);

#endif

