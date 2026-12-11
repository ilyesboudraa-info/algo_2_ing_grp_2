
#ifndef TABLEAUX_H
#define TABLEAUX_H

#include "etudiant.h"

/* Tri */
int partition(Etudiant t[], int deb, int fin);
void tri_rapide(Etudiant t[], int deb, int fin);
void tri_insertion(Etudiant t[], int n);

/* Remplissage et copie des tableaux */
double tableau_s1(Etudiant t[], int n);
double tableau_S2_trie(Etudiant t1[], Etudiant t2[], int n);

/* Affichage */
double afficher_tableau(Etudiant t[], int n);

/* Recherche */
double recherche_dichotomique(Etudiant t[], int deb, int fin, float m);
double recherche_sequentielle(Etudiant t[], int n, float m);

/* Suppression */
double supprimer_etudiant(Etudiant t[], int *n, Etudiant e);

/* Recherche du k-eme étudiant */
double keme_etudiant(Etudiant t[], int n, int k);
double keme_etudiant_trie(Etudiant t[], int n, int k);

#endif
