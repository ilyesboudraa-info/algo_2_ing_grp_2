#ifndef ETUDIANT_H
#define ETUDIANT_H



#define MAX_NOM    50
#define MAX_PRENOM 50
#define NB_MAT     5
#define coefficients_nb 12.0f

extern const float COEFFICIENTS[NB_MAT] = {3.0f, 2.0f, 4.0f, 2.0f, 1.0f};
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





#endif 