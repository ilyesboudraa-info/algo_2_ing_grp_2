#ifndef UI_H
#define UI_H

#include "etudiant.h"

typedef enum {
    STRUCT_S1 = 0,
    STRUCT_S2 = 1,
    STRUCT_S3 = 2
} StructureActive;

typedef enum {
    VUE_LISTE = 0,
    VUE_GRAPHES = 1
} VueActive;

void lancer_interface_graphique(void);

#endif