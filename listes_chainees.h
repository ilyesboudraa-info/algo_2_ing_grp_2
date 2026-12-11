
#ifndef LISTES_CHAINEES_H
#define LISTES_CHAINEES_H

#include "etudiant.h"

typedef struct T_Node{
    Etudiant value;
    struct T_Node *next;
}T_Node;
typedef T_Node* T_List;

/* Base */
T_List creer_maillon(Etudiant e);
T_List ajouter_tete(T_List l, Etudiant e);
T_List ajouter_fin(T_List l, Etudiant e);
int longueur_liste(T_List l);
void detruire_liste(T_List l);

/* Tri */
T_List tri_rapide_liste(T_List l);
T_List tri_insertion_liste(T_List l);

/* Remplissage */
double remplir_liste(T_List *l, int n);

/* Affichage */
double afficher_liste(T_List l);

/* Recherche */
double recherche_sequentielle_liste(T_List l, float m);

/* Suppression */
double supprimer_etudiant_liste(T_List *l, Etudiant e);

/* Recherche du k-eme étudiant */
double keme_etudiant_liste(T_List *l, int k);

#endif
