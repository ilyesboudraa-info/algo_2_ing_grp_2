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
    "Mebarki", "Kadi", "Lounis", "Naceri", "Slimani","Amara",
};

static const char *PRENOMS_M_POOL[] = {
    "Ilyes", "Yanis", "Karim", "Amine", "Walid",
    "Nabil", "Rayan", "Sofiane", "Mehdi", "Adel","Redouane",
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




void remplir_ordre_equilibre(const Etudiant *trie, Etudiant *dest, int debut, int fin, int *pos) {
    if (!trie || !dest || !pos || debut > fin) return;
    int mid = debut + (fin - debut) / 2;
    dest[(*pos)++] = trie[mid];
    remplir_ordre_equilibre(trie, dest, debut, mid - 1, pos);
    remplir_ordre_equilibre(trie, dest, mid + 1, fin, pos);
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

//mettre tout les note la meme moyenne pour avoir une mayenne préciser
static void remplir_notes_pour_moyenne(Etudiant *e, float moy) {
    if (!e) return;
    if (moy < 0.0f) moy = 0.0f;
    if (moy > 20.0f) moy = 20.0f;
    for (int i = 0; i < NB_MAT; i++) {
        e->notes[i] = moy;
    }
    e->moyenne = calculer_moyenne(e);
}


Etudiant *generer_base(int n, ModeGeneration mode) {
    if (n <= 0) return NULL;
    Etudiant *tab = (Etudiant *)malloc((size_t)n * sizeof(Etudiant));
    if (!tab) return NULL;

    for (int i = 0; i < n; i++) {
        tab[i] = generer_etudiant_aleatoire();
    }

    if (mode == GEN_CROISSANT || mode == GEN_DECROISSANT || mode == GEN_EQUILIBRE) {
        for (int i = 0; i < n; i++) {
            float t = (n > 1) ? ((float)i / (float)(n - 1)) : 0.5f;//calcule une base relative entre 0 et 1 pour chaque un pour avoir l'odrer
            
            //
            float moy = (mode == GEN_DECROISSANT) ? (20.0f * (1.0f - t)) : (20.0f * t);
            
            moy = roundf(moy * 1000.0f) / 1000.0f;
            //around les chiffre apres la virgule
            remplir_notes_pour_moyenne(&tab[i], moy);
        }

        if (mode == GEN_EQUILIBRE) {
            Etudiant *eq = (Etudiant *)malloc((size_t)n * sizeof(Etudiant));
            if (eq) {
                int pos = 0;
                remplir_ordre_equilibre(tab, eq, 0, n - 1, &pos);
                memcpy(tab, eq, (size_t)n * sizeof(Etudiant));
                //
                free(eq);
            }
        }
    } else if (mode == GEN_CONSTANTE) {
        for (int i = 0; i < n; i++) {
            remplir_notes_pour_moyenne(&tab[i], 12.50f);
        }
    }

    return tab;
}





// enregestre tout le tableau des etudient dans le fichier binaire
bool sauvegarder_base_binaire(const char *chemin, const Etudiant *base, int nb) {
    FILE *f = fopen(chemin, "wb");
    if (!f) return false;

    int count = (base != NULL && nb > 0) ? nb : 0;
    if (fwrite(&count, sizeof(int), 1, f) != 1) {
        fclose(f);
        return false;
    }

    if (count > 0) {
        if (fwrite(base, sizeof(Etudiant), (size_t)count, f) != (size_t)count) {
            fclose(f);
            return false;
        }
    }

    fclose(f);
    return true;
}

// recupere les etudient depuis le fichier binaire (renvoie NULL si vide ou absent)
Etudiant *charger_base_binaire(const char *chemin, int *nb_out) {
    if (nb_out) *nb_out = 0;

    FILE *f = fopen(chemin, "rb");
    if (!f) return NULL;

    int count = 0;
    if (fread(&count, sizeof(int), 1, f) != 1 || count <= 0 || count > MAX_AFFICHAGE) {
        fclose(f);
        return NULL;
    }

    Etudiant *tab = (Etudiant *)malloc((size_t)count * sizeof(Etudiant));
    if (!tab) {
        fclose(f);
        return NULL;
    }

    if (fread(tab, sizeof(Etudiant), (size_t)count, f) != (size_t)count) {
        free(tab);
        fclose(f);
        return NULL;
    }

    fclose(f);
    if (nb_out) *nb_out = count;
    return tab;
}

// laisse le fichier binaire vide (0 etudient)
bool vider_fichier_binaire(const char *chemin) {
    FILE *f = fopen(chemin, "wb");
    if (!f) return false;

    int zero = 0;
    fwrite(&zero, sizeof(int), 1, f);
    fclose(f);
    return true;
}