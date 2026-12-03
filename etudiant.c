#include "etudiant.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const float COEFFICIENTS[NB_MAT] = {3.0f, 2.0f, 4.0f, 2.0f, 1.0f};


static const char *NOMS_POOL[] = {
    "Benali", "Khelifi", "Mansouri", "Bouzid", "Haddad",
    "Brahimi", "Ziani", "Saidi", "Amrani", "Boudjemaa",
    "Toumi", "Belkacem", "Chikh", "Meziani", "Ouali",
    "Rahmani", "Hamidi", "Ferhat", "Ait-Ali", "Cherif",
    "Mebarki", "Kadi", "Lounis", "Naceri", "Slimani"
};

static const char *PRENOMS_M_POOL[] = {
    "Ilyes", "Yanis", "Karim", "Amine", "Walid",
    "Nabil", "Rayan", "Sofiane", "Mehdi", "Adel",
    "Sami", "Massinissa", "Jugurtha", "Bilal", "Fares"
};

static const char *PRENOMS_F_POOL[] = {
    "Sara", "Lina", "Yasmine", "Amira", "Meriem",
    "Ines", "Kenza", "Nour", "Melissa", "Celia",
    "Dihya", "Samira", "Rania", "Salma", "Amina"
};
float calculer_moyenne(const Etudiant *e) {
    if (!e) return 0.0f;// the defealt of float is 0.0f  
    float somme = 0.0f;
    for (int i = 0; i < NB_MAT; i++) {
        somme += e->notes[i]*COEFFICIENTS[i];
    }
    return somme / coefficients_nb;
}
Etudiant creer_etudiant(const char *nom, const char *prenom, int age, char sexe, const float notes[NB_MAT]) {
    Etudiant e;
    memset(&e, 0, sizeof(e));//allocte the memory space for etudiant and and intialize start clean with no garbage value
    if (nom) {
        snprintf(e.nom, sizeof(e.nom), "%s", nom);
    }
    if (prenom) {
        snprintf(e.prenom, sizeof(e.prenom), "%s", prenom);

    }//instead of using strcpy we use it like a safe way to avoid buffer overflow
    //if name is bigger than max_nom et max_prenom and corrept memory so
    //we just replace a max_nom carectere and stop
    e.age = age;
    e.sexe = (sexe == 'F' || sexe == 'f') ? 'F' : 'M';//if f or F is female
    //anythink else willl set male.i will try to make this chose for user without typing so don''t worry

    for (int i = 0; i < NB_MAT; i++) {
        float n = notes ? notes[i] : 0.0f;//see if notes are not null
        //to make program safe and don crache than pick the grade
        if (n < 0.0f) n = 0.0f;
        if (n > 20.0f) n = 20.0f;
        e.notes[i] = n;
    }
    e.moyenne = calculer_moyenne(&e);
    return e;
}



int comparer_moyenne(float a, float b) {
    float diff = a - b;
    if (fabsf(diff) <= MOY_EPS) return 0;//take absolute value of them to see if the 
    //deffrence is a small numbre to calcul them like equal
    return (diff < 0.0f) ? -1 : 1; //return -1 when a smaller than b and 1 when b smaller than a
}

int egal_etudiant(const Etudiant *a, const Etudiant *b) {
    if (!a || !b) return 0;
    return strcmp(a->nom, b->nom) == 0 &&
           strcmp(a->prenom, b->prenom) == 0 &&
           a->age == b->age &&
           a->sexe == b->sexe &&
           comparer_moyenne(a->moyenne, b->moyenne) == 0;
}

Etudiant generer_etudiant_aleatoire(void) {
    Etudiant e;
    memset(&e, 0, sizeof(e));

    int n_noms = (int)(sizeof(NOMS_POOL) / sizeof(NOMS_POOL[0]));//divede the complet size of array by size of one string to get the numbre of element
    int n_pm = (int)(sizeof(PRENOMS_M_POOL) / sizeof(PRENOMS_M_POOL[0]));
    int n_pf = (int)(sizeof(PRENOMS_F_POOL) / sizeof(PRENOMS_F_POOL[0]));

    e.sexe = (rand() % 2 == 0) ? 'M' : 'F';//if it 0 male,if 1 women
    snprintf(e.nom, sizeof(e.nom), "%s", NOMS_POOL[rand() % n_noms]);
    if (e.sexe == 'M') {
        snprintf(e.prenom, sizeof(e.prenom), "%s", PRENOMS_M_POOL[rand() % n_pm]);
    } else {
        snprintf(e.prenom, sizeof(e.prenom), "%s", PRENOMS_F_POOL[rand() % n_pf]);
    }
    e.age = 18 + (rand() % 8); /* 18 a 25 ans we can meke it 17 but we prefer to make it like that */

    /* Notes par pas de 0.25 dans [0.00, 20.00] */
    for (int i = 0; i < NB_MAT; i++) {
        e.notes[i] = (float)(rand() % 81) * 0.25f;//produce nb between 0 to 80 multplie by 0.25 to get [0,20]
    }
    e.moyenne = calculer_moyenne(&e);
    return e;
}



