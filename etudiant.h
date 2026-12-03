#ifndef ETUDIANT_H
#define ETUDIANT_H



#define MAX_NOM    50
#define MAX_PRENOM 50
#define NB_MAT     5


typedef struct {
    char  nom[MAX_NOM];
    char  prenom[MAX_PRENOM];
    int   age;
    char  sexe;             /* 'M' ou 'F' */
    float notes[NB_MAT];
    float moyenne;         
} Etudiant;





#endif 