#include "arbre.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

Noeud *creer_noeud(Etudiant e)
{
    Noeud *nouveau = (Noeud *)malloc(sizeof(Noeud));
    if (nouveau == NULL) return NULL;
    nouveau->etudiant = e;
    nouveau->gauche = NULL;
    nouveau->droite = NULL;
    return nouveau;
}

/* ---------- INSERTION  ---------- */
double inserer_abr(Noeud **racine, Etudiant e)
{
    clock_t d, f;
    d = clock();

    Noeud **p = racine;
    while (*p != NULL) {
        if (comparer_moyenne(e.moyenne, (*p)->etudiant.moyenne) < 0)
            p = &(*p)->gauche;
        else
            p = &(*p)->droite;
    }
    *p = creer_noeud(e);

    f = clock();
    return (double)(f - d) / CLOCKS_PER_SEC;
}

/* ---------- RECHERCHE (boucle) : *nb = nombre d'etudiants ---------- */
double rechercher_abr(Noeud *racine, float moyenne, int *nb)
{
    clock_t d, f;
    int cpt = 0;
    d = clock();

    while (racine != NULL) {
        int c = comparer_moyenne(moyenne, racine->etudiant.moyenne);
        if (c < 0) {
            racine = racine->gauche;
        } else {
            if (c == 0) cpt++;
            racine = racine->droite;
        }
    }

    f = clock();
    if (nb != NULL) *nb = cpt;
    return (double)(f - d) / CLOCKS_PER_SEC;
}

/* ---------- SUPPRESSION ---------- */
static Noeud *minimum_abr(Noeud *racine)
{
    while (racine != NULL && racine->gauche != NULL)
        racine = racine->gauche;
    return racine;
}


static Noeud *supprimer_rec(Noeud *racine, float moyenne)
{
    if (racine == NULL) return NULL;

    int comparaison = comparer_moyenne(moyenne, racine->etudiant.moyenne);
    if (comparaison < 0) {
        racine->gauche = supprimer_rec(racine->gauche, moyenne);
    }
    else if (comparaison > 0) {
        racine->droite = supprimer_rec(racine->droite, moyenne);
    }
    else {
        if (racine->gauche == NULL && racine->droite == NULL) {   /* cas 1 */
            free(racine);
            return NULL;
        }
        if (racine->gauche == NULL) {                             /* cas 2 */
            Noeud *temp = racine->droite;
            free(racine);
            return temp;
        }
        if (racine->droite == NULL) {
            Noeud *temp = racine->gauche;
            free(racine);
            return temp;
        }
        Noeud *successeur = minimum_abr(racine->droite);          /* cas 3 */
        racine->etudiant = successeur->etudiant;
        racine->droite = supprimer_rec(racine->droite,
                                       successeur->etudiant.moyenne);
    }
    return racine;
}

double supprimer_abr(Noeud **racine, float moyenne)
{
    clock_t d, f;
    d = clock();
    *racine = supprimer_rec(*racine, moyenne);
    f = clock();
    return (double)(f - d) / CLOCKS_PER_SEC;
}

/* ---------- PARCOURS CROISSANT (avec affichage) ---------- */
static void afficher_etudiant(Etudiant e)
{
    printf("Nom : %s\n", e.nom);
    printf("Prenom : %s\n", e.prenom);
    printf("Age : %d\n", e.age);
    printf("Sexe : %c\n", e.sexe);
    printf("Notes : ");
    for (int i = 0; i < NB_MAT; i++) printf("%.2f ", e.notes[i]);
    printf("\nMoyenne : %.2f\n", e.moyenne);
    printf("-------------------------\n");
}

static void parcours_rec(Noeud *racine)
{
    if (racine == NULL) return;
    parcours_rec(racine->gauche);
    afficher_etudiant(racine->etudiant);
    parcours_rec(racine->droite);
}

double parcours_croissant(Noeud *racine)
{
    clock_t d, f;
    d = clock();
    parcours_rec(racine);
    f = clock();
    return (double)(f - d) / CLOCKS_PER_SEC;
}

/* ---------- TOP K ---------- */

static int parcours_top_k(Noeud *racine, Etudiant resultat[], int k, int *compteur)
{
    if (racine == NULL || *compteur >= k) return *compteur;

    parcours_top_k(racine->droite, resultat, k, compteur);
    if (*compteur < k) {
        resultat[*compteur] = racine->etudiant;
        (*compteur)++;
    }
    if (*compteur < k)
        parcours_top_k(racine->gauche, resultat, k, compteur);
    return *compteur;
}

double top_k_abr(Noeud *racine, Etudiant resultat[], int k, int *nb)
{
    clock_t d, f;
    int compteur = 0;
    d = clock();

    if (racine != NULL && resultat != NULL && k > 0)
        parcours_top_k(racine, resultat, k, &compteur);

    f = clock();
    if (nb != NULL) *nb = compteur;
    return (double)(f - d) / CLOCKS_PER_SEC;
}

/* ---------- DESTRUCTION ---------- */
static void detruit_rec(Noeud *racine)
{
    if (racine == NULL) return;
    detruit_rec(racine->gauche);
    detruit_rec(racine->droite);
    free(racine);
}

double detruit_arbre(Noeud **racine)
{
    clock_t d, f;
    d = clock();
    detruit_rec(*racine);
    *racine = NULL;
    f = clock();
    return (double)(f - d) / CLOCKS_PER_SEC;
}
