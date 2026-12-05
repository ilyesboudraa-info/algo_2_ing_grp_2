#ifndef ETUDIANT_H
#define ETUDIANT_H


#include <stdbool.h>
#define MAX_NOM    50
#define MAX_PRENOM 50
#define NB_MAT     5
#define coefficients_nb 12.0f
#define MOY_EPS 0.001f
#define MAX_AFFICHAGE         20000
#define FICHIER_BIN_ETUDIANTS "etudiants.bin"
//enum (abréviation d'enumeration, énumération) est 
   // un type qui permet de donner des noms lisibles à une liste de constantes entières
typedef enum {
    GEN_ALEATOIRE = 0,      //* Moyennes aleatoires (cas moyen)
    GEN_CROISSANT,          //* Moyennes triees croissantes (pire cas ABR classique) */
    GEN_DECROISSANT,        //* Moyennes triees decroissantes (pire cas insertion S2) */
    GEN_CONSTANTE,          //* Toutes les moyennes identiques (test doublons) */
    GEN_EQUILIBRE           //* Ordre median recursif (meilleur cas ABR) */
} ModeGeneration;



extern const float COEFFICIENTS[NB_MAT];
typedef struct {
    char  nom[MAX_NOM];
    char  prenom[MAX_PRENOM];
    int   age;
    char  sexe;             /* 'M' ou 'F' */
    float notes[NB_MAT];
    float moyenne;         
} Etudiant;

float calculer_moyenne(const Etudiant *e);
Etudiant creer_etudiant(const char *nom, const char *prenom, int age, char sexe, const float notes[NB_MAT]);
int comparer_moyenne(float a, float b);
int egal_etudiant(const Etudiant *a, const Etudiant *b);

Etudiant generer_etudiant_aleatoire(void);
Etudiant *generer_base(int n, ModeGeneration mode);

void remplir_ordre_equilibre(const Etudiant *trie, Etudiant *dest, int debut, int fin, int *pos) ;

bool vider_fichier_binaire(const char *chemin);
Etudiant *charger_base_binaire(const char *chemin, int *nb_out);
bool sauvegarder_base_binaire(const char *chemin, const Etudiant *base, int nb);
#endif 