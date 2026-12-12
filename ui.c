#include "ui.h" // on inclu le header de notre interface graphique
const char *NOMS_MODES[]    = {"Aleatoire", "Croissant", "Decroissant", "Constant", "Equilibre"}; // textes des 5 modes de generation
const char *NOMS_STRUCTS[]  = {"S1 : Liste", "S2 : Tableau trie", "S3 : ABR"}; // textes des 3 boutons de structures
const char *NOMS_CRITERES[] = {"Moyenne", "Nom", "Prenom", "Age"}; // textes des 4 boutons de criteres
const char *FICHIERS_PNG[]  = { // liste des 6 fichiers images generes par gnuplot
    "courbe_ajout.png", "courbe_recherche.png", "courbe_suppression.png", // images 1, 2 et 3
    "courbe_affichage_trie.png", "courbe_topk.png", "courbe_meilleur_pire_cas.png" // images 4, 5 et 6
}; 
const char *TITRES_PNG[]    = { // titres affiches au dessus de chaque courbe
    "1/6 : Ajout", "2/6 : Recherche", "3/6 : Suppression", // titres 1, 2 et 3
    "4/6 : Affichage trie", "5/6 : Top-K + Tas Max", "6/6 : Meilleur vs Pire cas" // titres 4, 5 et 6
}; 

double ms_depuis(clock_t d) { // petite fonction utilitaire pour convertir le temps ecoule en millisecondes
    return ((double)(clock() - d) / CLOCKS_PER_SEC) * 1000.0; // calcule la difference depuis d et multiplie par 1000
} 

void remplir_depuis_abr(Noeud *r, Etudiant *dest, int *idx) { // parcours infixe pour copier labr dans lordre croissant
    if (!r) return; // condition darret si le noeud est vide
    remplir_depuis_abr(r->gauche, dest, idx); // visite dabord tout le sous arbre gauche (plus petit)
    dest[(*idx)++] = r->etudiant; // copie letudient du noeud courant et avance lindice
    remplir_depuis_abr(r->droite, dest, idx); // visite ensuite tout le sous arbre droit (plus grand)
} 

void synchroniser_structures(UIState *st, const Etudiant *src, int n) { // reconstruit S1, S2 et S3 depuis un tableau source
    detruire_liste(st->s1_liste); st->s1_liste = NULL; // vide lancienne liste S1 et remet a NULL
    free(st->s2_tab);             st->s2_tab = NULL;   // libere lancien tableau S2 et remet a NULL
    detruit_arbre(&st->s3_abr); // libere tous les noeuds de lancien abr S3
    st->nb_total = 0; // remet le compteur detudients a zero
    if (!src || n <= 0) return; // si la source est vide on sarrete la

    T_List queue = NULL; // pointeur vers la fin de la liste pour inserer en O(1)
    for (int i = 0; i < n; i++) { // parcourt tous les etudients sources
        T_List m = creer_maillon(src[i]); // cree un nouveau maillon pour letudient i
        if (!m) break; // stop si plus de memoire RAM
        if (!st->s1_liste) st->s1_liste = queue = m; // si cest le premier il devient tete et queue
        else { queue->next = m; queue = m; } // sinon on laccroche a la suite
        st->nb_total++; // incremente le nombre total detudients
    } 

    st->s2_tab = malloc((size_t)st->nb_total * sizeof(Etudiant)); // alloue le tableau S2
    if (st->s2_tab) { // si malloc a reussi
        memcpy(st->s2_tab, src, (size_t)st->nb_total * sizeof(Etudiant)); // copie les etudients dans S2
        tri_insertion(st->s2_tab, st->nb_total); // trie S2 par moyenne croissante
    } // fin construction S2

    for (int i = 0; i < st->nb_total; i++) inserer_abr(&st->s3_abr, src[i]); // insere chaque etudient dans labr S3
} 

void rafraichir_affichage(UIState *st) { // remplit le tableau affichage selon la structure active
    free(st->affichage); // libere lancien tableau daffichage
    st->affichage = NULL; // remet le pointeur a NULL
    st->nb_affiches = st->scroll = 0; // remet le compteur et le scroll a zero
    if (st->nb_total <= 0) return; // rien a afficher si la base est vide

    st->affichage = malloc((size_t)st->nb_total * sizeof(Etudiant)); // alloue la memoire pour laffichage ecran
    if (!st->affichage) return; // sort si echec malloc

    if (st->s_active == STRUCT_S1) { // si S1 Liste est selectionnee
        int i = 0; // indice de remplissage
        for (T_List p = st->s1_liste; p && i < st->nb_total; p = p->next) st->affichage[i++] = p->value; // copie chaque maillon
        st->nb_affiches = i; // met a jour le nombre daffiches
        //      verifie st et tableau n''est pas vide
    } else if (st->s_active == STRUCT_S2 && st->s2_tab) { // si S2 Tableau trie est selectionne
        memcpy(st->affichage, st->s2_tab, (size_t)st->nb_total * sizeof(Etudiant)); // copie directement le tableau trie
        st->nb_affiches = st->nb_total; // tous les etudients sont affiches
    } else if (st->s_active == STRUCT_S3 && st->s3_abr) { // si S3 ABR est selectionne
        remplir_depuis_abr(st->s3_abr, st->affichage, &st->nb_affiches); // remplit dans lordre croissant avec parcours infixe
    } 
} 

bool bouton(Rectangle r, const char *txt, bool actif) { // dessine un bouton et renvoie vrai si cliquer
    bool survol = CheckCollisionPointRec(GetMousePosition(), r); // verifie si la souris est sur le bouton
    DrawRectangleRec(r, actif ? WHITE : BLACK); // fond blanc si bouton actif sinon noir
    DrawRectangleLinesEx(r, survol ? 2.0f : 1.0f, WHITE); // bordure plus epaisse au survol
    //effit vesuel quand le''utulise
    int tw = MeasureText(txt, FONT_SIZE); // mesure la largeur du texte en pixels
    DrawText(txt, (int)(r.x + (r.width - tw) / 2), (int)(r.y + (r.height - FONT_SIZE) / 2), FONT_SIZE, actif ? BLACK : WHITE); // centre le texte
    return survol && IsMouseButtonPressed(MOUSE_LEFT_BUTTON); // retourne vrai si clic gauche sur le bouton
} 

int filtre_numerique(int key) { // convertit les touches du clavier en chifres
    if (key >= '0' && key <= '9') return key; // garde les chifres normaux

    for (int i = 0; i < 10; i++) { // boucle sur les 10 touches du pave numerique
        if (IsKeyPressed(KEY_KP_0 + i)) return '0' + i; // renvoie le chifre de 0 a 9
    } // fin boucle pave numerique

    switch (key) {
        case '&':  return '1'; 
        case 0xE9: return '2'; 
        case '"':  return '3'; 
        case '\'': return '4'; 
        case '(':  return '5'; 
        case '-':  return '6'; 
        case 0xE8: return '7'; 
        case '_':  return '8'; 
        case 0xE7: return '9'; 
        case 0xE0: return '0'; 
        case ',':  return '.'; 
        case '.':  return '.'; 
        default:   return 0;   // ignore toutes les autres touches
    } 
} 

Champ creer_champ(Rectangle r, const char *init, int max_len, const char *label, TypeChamp type) { // initialise une case de saisie
    Champ c = {r, "", 0, max_len, false, label, type}; // remplit la structure avec les valeurs de depart
    if (init) { // sil y a un texte par defaut
        snprintf(c.texte, sizeof(c.texte), "%.*s", max_len, init); // copie le texte sans depasser max_len
        c.len = (int)strlen(c.texte); // enregistre la longueur actuelle
    } 
    return c; 
} 

void gerer_champ(Champ *c) { // gere les clics, la saisie clavier et le dessin dune case
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) // si on clique avec la souris
        c->actif = CheckCollisionPointRec(GetMousePosition(), c->rect); // active la case si on a cliquer dedans

    if (c->actif) { // si la case est selectionnee
        for (int k = GetCharPressed(); k > 0; k = GetCharPressed()) { // lit chaque touche tapee au clavier
            int ch = (c->type == TYPE_TEXT) ? (k >= 32 && k <= 126 ? k : 0) : filtre_numerique(k); // filtre selon texte ou nombre
            if (ch == '.' && (c->type != TYPE_FLOAT || strchr(c->texte, '.'))) ch = 0; // empeche deux points ou un point dans un entier
            if (ch && c->len < c->max_len && c->len < 49) { // sil reste de la place dans la case
                c->texte[c->len++] = (char)ch; // ajoute le caractere a la fin
                c->texte[c->len] = '\0'; // ferme la chaine de caracteres
            } // fin ajout lettre
        } 
        if (IsKeyPressed(KEY_BACKSPACE) && c->len > 0) c->texte[--c->len] = '\0'; // efface le dernier caractere avec Backspace
    } // fin if actif

    DrawText(c->label, (int)c->rect.x, (int)c->rect.y - 19, FONT_SIZE, WHITE); // ecrit le titre au dessus de la case
    DrawRectangleRec(c->rect, BLACK); // dessine le fond noir
    DrawRectangleLinesEx(c->rect, c->actif ? 2.0f : 1.0f, WHITE); // dessine le contour blanc
    DrawText(c->texte, (int)c->rect.x + 7, (int)c->rect.y + 7, FONT_SIZE, WHITE); // affiche le texte a linterieur
} 

bool match_critere(const Etudiant *e, Critere crit, const char *val) { // verifie si un etudient correspond au critere
    if (crit == CRIT_MOYENNE) return comparer_moyenne(e->moyenne, (float)atof(val)) == 0; // compare la moyenne avec tolerance
    if (crit == CRIT_AGE)     return e->age == atoi(val); // compare lage en entier
    if (crit == CRIT_NOM)     return strcmp(e->nom, val) == 0; // compare le nom exact
    return strcmp(e->prenom, val) == 0; // sinon compare le prenom exact
} 

void action_ajouter(UIState *st) { // ajoute un nouvel etudient dans S1, S2 et S3
    if (st->f_nom.len == 0 || st->f_prenom.len == 0) { // verifie que nom et prenom ne sont pas vides
        snprintf(st->statut, sizeof(st->statut), "Erreur : Nom et Prenom obligatoires."); // affiche erreur en bas
        return; // annule lajout
    } 
    int age = atoi(st->f_age.texte); // convertit lage en entier
    if (age < 15 || age > 99) age = 19; // met 19 ans par defaut si lage est invalide

    float notes[NB_MAT]; // tableau pour stocker les 5 notes
    for (int i = 0; i < NB_MAT; i++) notes[i] = (float)atof(st->f_notes[i].texte); // convertit chaque note en float
    Etudiant e = creer_etudiant(st->f_nom.texte, st->f_prenom.texte, age, st->f_sexe, notes); // cree letudient et calcule sa moyenne
    int n = st->nb_total; // garde lancien nombre total

    clock_t d1 = clock(); // lance chrono S1
    st->s1_liste = ajouter_fin(st->s1_liste, e); // ajoute a la fin de la liste chainee S1
    double t1 = ms_depuis(d1); // temps mis par S1 en ms

    clock_t d2 = clock(); // lance chrono S2
    Etudiant *tmp = realloc(st->s2_tab, (size_t)(n + 1) * sizeof(Etudiant)); // agrandit le tableau S2 dune case
    if (tmp) { st->s2_tab = tmp; st->s2_tab[n] = e; tri_insertion(st->s2_tab, n + 1); } // insere et trie S2
    double t2 = ms_depuis(d2); // temps mis par S2 en ms

    double t3 = inserer_abr(&st->s3_abr, e) * 1000.0; // insere dans labr S3 et recupere son temps en ms

    st->nb_total = n + 1; // met a jour le nombre total detudients
    st->temps_ms = (st->s_active == STRUCT_S1) ? t1 : (st->s_active == STRUCT_S2) ? t2 : t3; // affiche le temps de la structure active

    rafraichir_affichage(st); // met a jour le tableau a lecran
    st->scroll = (st->nb_affiches > VISIBLE_ROWS) ? (st->nb_affiches - VISIBLE_ROWS) : 0; // descend le scroll tout en bas
    snprintf(st->statut, sizeof(st->statut), "Ajoute : %s %s (Moy: %.2f) dans %s.", // message de confirmation en bas
             e.nom, e.prenom, e.moyenne, NOMS_STRUCTS[st->s_active]);
} 

void action_rechercher(UIState *st) { // cherche les etudients selon le critere et la structure active
    if (st->r_valeur.len == 0 || st->nb_total == 0) { // verifie quil y a une valeur et des etudients
        snprintf(st->statut, sizeof(st->statut), "Saisissez une valeur a rechercher."); // message en bas
        return; // sort
    } 

    double t_sec = 0.0; // variable pour le temps en secondes
    if (st->critere == CRIT_MOYENNE) { // si on cherche par moyenne on appelle lalgo dedie a la structure active
        float cible = (float)atof(st->r_valeur.texte); // convertit la moyenne cherchee
        int nb_abr = 0; // compteur pour labr
        if (st->s_active == STRUCT_S1)      t_sec = recherche_sequentielle_liste(st->s1_liste, cible); // recherche sequentielle O(n)
        else if (st->s_active == STRUCT_S2) t_sec = recherche_dichotomique(st->s2_tab, 0, st->nb_total - 1, cible); // dichotomie O(log n)
        else                                t_sec = rechercher_abr(st->s3_abr, cible, &nb_abr); // recherche abr O(log n)
    } // fin if moyenne

    free(st->affichage); // libere lancien tableau daffichage
    st->affichage = malloc((size_t)st->nb_total * sizeof(Etudiant)); // alloue de la place pour les resultats
    st->nb_affiches = st->scroll = 0; // remet a zero

    clock_t d = clock(); // chrono au cas ou on filtre par nom, prenom ou age
    if (st->affichage && st->s2_tab) { // si les tableaux sont valides
        for (int i = 0; i < st->nb_total; i++) // parcourt tous les etudients
            if (match_critere(&st->s2_tab[i], st->critere, st->r_valeur.texte)) // si letudient correspond
                st->affichage[st->nb_affiches++] = st->s2_tab[i]; // on lajoute aux resultats affiches
    } // fin remplissage resultats
    st->temps_ms = (st->critere == CRIT_MOYENNE) ? (t_sec * 1000.0) : ms_depuis(d); // garde le bon temps en ms
    snprintf(st->statut, sizeof(st->statut), "Recherche [%s = %s] : %d resultat(s) (%s).", // affiche le nombre de trouves
             NOMS_CRITERES[st->critere], st->r_valeur.texte, st->nb_affiches, NOMS_STRUCTS[st->s_active]);
} 

void action_supprimer(UIState *st) { // suprime les etudients qui correspondent dans S1, S2 et S3
    if (st->r_valeur.len == 0 || st->nb_total == 0) { // verifie quil y a quelque chose a suprimer
        snprintf(st->statut, sizeof(st->statut), "Rien a supprimer."); // message en bas
        return; // sort
    } // fin check

    int avant = st->nb_total; // retient le nombre detudients avant suppression
    double t1 = 0, t2 = 0, t3 = 0; // temps cumules pour chaque structure

    for (T_List p = st->s1_liste, suiv; p; p = suiv) { // parcourt S1 en sauvegardant le suivant
        suiv = p->next; // garde ladresse du maillon suivant
        if (match_critere(&p->value, st->critere, st->r_valeur.texte)) // si ca match
            t1 += supprimer_etudiant_liste(&st->s1_liste, p->value) * 1000.0; // suprime de S1 et ajoute le temps
    } // fin suppression S1

    for (int i = 0; i < st->nb_total; ) { // parcourt le tableau S2
        if (match_critere(&st->s2_tab[i], st->critere, st->r_valeur.texte)) // si ca match
            t2 += supprimer_etudiant(st->s2_tab, &st->nb_total, st->s2_tab[i]) * 1000.0; // suprime et decale les cases
        else i++; // avance seulement si rien na ete suprime a lindice i
    } // fin suppression S2

    if (st->critere == CRIT_MOYENNE) { // si suppression par moyenne dans S3
        float cible = (float)atof(st->r_valeur.texte); // moyenne a suprimer
        int nb = 0; // nombre doccurrences
        rechercher_abr(st->s3_abr, cible, &nb); // compte combien ont cette moyenne
        for (int k = 0; k < nb; k++) t3 += supprimer_abr(&st->s3_abr, cible) * 1000.0; // suprime chaque noeud
    } else { // si suppression par nom, prenom ou age
        clock_t d = clock(); // lance chrono
        detruit_arbre(&st->s3_abr); // reconstruit labr proprement depuis S1
        for (T_List p = st->s1_liste; p; p = p->next) inserer_abr(&st->s3_abr, p->value); // reinsere les survivants
        t3 = ms_depuis(d); // temps mis
    } // fin suppression S3

    st->temps_ms = (st->s_active == STRUCT_S1) ? t1 : (st->s_active == STRUCT_S2) ? t2 : t3; // affiche le temps de la structure active
    rafraichir_affichage(st); // met a jour laffichage ecran
    snprintf(st->statut, sizeof(st->statut), "Supprime : %d etudiant(s) avec [%s = %s] (%s).", // affiche combien ont ete suprimes
             avant - st->nb_total, NOMS_CRITERES[st->critere], st->r_valeur.texte, NOMS_STRUCTS[st->s_active]);
} 

void action_trier(UIState *st) { // trie et affiche la structure active par moyenne croissante
    if (st->nb_total <= 0) { snprintf(st->statut, sizeof(st->statut), "Aucun etudiant a trier."); return; } // verifie que cest pas vide

    clock_t d = clock(); // lance chrono
    if (st->s_active == STRUCT_S1)      st->s1_liste = tri_rapide_liste(st->s1_liste); // trie la liste chainee S1 en place
    else if (st->s_active == STRUCT_S2) tri_insertion(st->s2_tab, st->nb_total); // trie le tableau S2
    st->temps_ms = ms_depuis(d); // calcule le temps en ms (pour S3 le parcours infixe est deja trie)

    rafraichir_affichage(st); // affiche la liste triee
    snprintf(st->statut, sizeof(st->statut), "Liste triee affichee (%s).", NOMS_STRUCTS[st->s_active]); // statut en bas
} 

void action_topk(UIState *st) { // extrait et affiche les K meilleurs etudients
    int k = atoi(st->champ_k.texte); // lit le nombre K dans la case
    if (k <= 0) k = 10; // met 10 par defaut si invalide
    if (k > st->nb_total) k = st->nb_total; // limite K au nombre total detudients

    free(st->affichage); // libere lancien affichage
    st->affichage = (k > 0) ? malloc((size_t)k * sizeof(Etudiant)) : NULL; // alloue juste K places
    st->nb_affiches = st->scroll = 0; // remet a zero
    if (!st->affichage) return; // sort si vide

    if (st->s_active == STRUCT_S1) { // pour S1 on duplique la liste et on utilise tri_rapide_liste
        T_List copie = NULL, q = NULL; // tete et queue de la copie
        for (T_List p = st->s1_liste; p; p = p->next) { // parcourt S1
            T_List m = creer_maillon(p->value); // copie le maillon
            if (!m) break; // stop si plus de ram
            if (!copie) copie = q = m; else { q->next = m; q = m; } // chaine la copie
        } // fin copie
        clock_t d = clock(); // lance chrono
        copie = tri_rapide_liste(copie); // trie la copie
        T_List p = copie; // pointeur de parcours
        for (int i = 0; i < st->nb_total - k && p; i++) p = p->next; // avance jusquaux K derniers
        for (int i = k - 1; i >= 0 && p; i--, p = p->next) st->affichage[i] = p->value; // copie les K meilleurs en ordre decroissant
        st->temps_ms = ms_depuis(d); // temps mis
        st->nb_affiches = k; // K etudients affiches
        detruire_liste(copie); // libere la copie temporaire
    } else if (st->s_active == STRUCT_S2) { // pour S2 lecture directe des K derniers du tableau trie
        clock_t d = clock(); // lance chrono
        for (int i = 0; i < k; i++) st->affichage[i] = st->s2_tab[st->nb_total - 1 - i]; // prend depuis la fin
        st->temps_ms = ms_depuis(d); // temps mis
        st->nb_affiches = k; // K etudients affiches
    } else { // pour S3 parcours infixe inverse sur labr
        st->temps_ms = top_k_abr(st->s3_abr, st->affichage, k, &st->nb_affiches) * 1000.0; // appelle top_k_abr
    } // fin choix structure
    snprintf(st->statut, sizeof(st->statut), "Top-%d affiche (%s).", st->nb_affiches, NOMS_STRUCTS[st->s_active]); // statut en bas
}

void charger_graphe(UIState *st, int idx) { // charge limage png dune courbe gnuplot
    st->graphe_idx = (idx + 6) % 6; // garde lindice entre 0 et 5 en boucle
    if (st->graphe_charge) { UnloadTexture(st->tex_graphe); st->graphe_charge = false; } // decharge lancienne image
    if (FileExists(FICHIERS_PNG[st->graphe_idx])) { // verifie que le fichier image existe
        st->tex_graphe = LoadTexture(FICHIERS_PNG[st->graphe_idx]); // charge limage en carte graphique
        st->graphe_charge = true; // indique que limage est prete
    } // fin chargement
} 

void dessiner_panneaux_et_liste(UIState *st) { // dessine les formulaires du haut et la zone centrale
    int top = 120; // position Y du cadre principal quand aucun panneau est ouvert
    if (st->mode_ui == MODE_AJOUT) { // si le formulaire dajout est ouvert
        DrawRectangleLinesEx((Rectangle){250, 118, 965, 64}, 1.0f, WHITE); // cadre blanc du formulaire
        int x = 262, y = 142; // coordonnees de depart des champs
        st->f_nom.rect = (Rectangle){(float)x, (float)y, 135, 30}; // position case Nom
        st->f_prenom.rect = (Rectangle){(float)(x + 145), (float)y, 135, 30}; // position case Prenom
        st->f_age.rect = (Rectangle){(float)(x + 290), (float)y, 55, 30}; // position case Age
        gerer_champ(&st->f_nom); gerer_champ(&st->f_prenom); gerer_champ(&st->f_age); // affiche et gere les 3 cases

        DrawText("Sexe", x + 355, y - 19, FONT_SIZE, WHITE); // label Sexe
        if (bouton((Rectangle){(float)(x + 355), (float)y, 45, 30}, st->f_sexe == 'M' ? "M" : "F", false)) // bouton M/F
            st->f_sexe = (st->f_sexe == 'M') ? 'F' : 'M'; // alterne entre M et F au clic

        for (int i = 0; i < NB_MAT; i++) { // boucle pour les 5 cases de notes
            st->f_notes[i].rect = (Rectangle){(float)(x + 415 + i * 62), (float)y, 54, 30}; // position de la note i
            gerer_champ(&st->f_notes[i]); // affiche et gere la note i
        } // fin boucle notes
        if (bouton((Rectangle){(float)(x + 735), (float)y, 105, 30}, "Valider", true)) action_ajouter(st); // bouton Valider
        if (bouton((Rectangle){(float)(x + 850), (float)y, 85, 30}, "Fermer", false)) st->mode_ui = MODE_NORMAL; // bouton Fermer
        top = 192; // decale le cadre principal vers le bas
    } else if (st->mode_ui == MODE_RECHERCHE) { // si le panneau recherche/suppression est ouvert
        DrawRectangleLinesEx((Rectangle){250, 118, 965, 64}, 1.0f, WHITE); // cadre blanc du panneau
        int x = 262, y = 140; // coordonnees de depart
        DrawText("Critere :", x, y + 6, FONT_SIZE, WHITE); // texte Critere :
        for (int i = 0; i < 4; i++) { // dessine les 4 boutons de criteres
            if (bouton((Rectangle){(float)(x + 85 + i * 95), (float)y, 88, 30}, NOMS_CRITERES[i], (int)st->critere == i)) { // clic critere
                st->critere = (Critere)i; // change le critere actif
                st->r_valeur.type = (i == CRIT_MOYENNE) ? TYPE_FLOAT : (i == CRIT_AGE) ? TYPE_INT : TYPE_TEXT; // adapte le filtre clavier
                st->r_valeur.texte[0] = '\0'; st->r_valeur.len = 0; // vide la case valeur
            } // fin clic critere
        } 
        st->r_valeur.rect = (Rectangle){(float)(x + 480), (float)y, 160, 30}; // position de la case Valeur
        gerer_champ(&st->r_valeur); // affiche et gere la case Valeur
        if (bouton((Rectangle){(float)(x + 650), (float)y, 105, 30}, "Chercher", true))  action_rechercher(st); // bouton Chercher
        if (bouton((Rectangle){(float)(x + 765), (float)y, 105, 30}, "Supprimer", false)) action_supprimer(st); // bouton Supprimer
        if (bouton((Rectangle){(float)(x + 880), (float)y, 65, 30}, "Tout", false)) { // bouton Tout
            rafraichir_affichage(st); // reaffiche toute la liste sans filtre
            snprintf(st->statut, sizeof(st->statut), "Affichage complet (%d etudiants).", st->nb_affiches); // message en bas
        } 
        top = 192; // decale le cadre principal vers le bas
    }

    Rectangle zone = {250, (float)top, 965, (float)(720 - 78 - top)}; // grand cadre central
    DrawRectangleLinesEx(zone, 1.0f, WHITE); // contour blanc du cadre central

    if (st->v_active == VUE_LISTE) { // si on affiche le tableau des etudients
        int x0 = 265, y0 = top + 10, yh = y0 + 26; // coordonnees des entetes de colonnes
        DrawText(TextFormat("Affiches : %d / %d  |  Ligne : %d", // affiche le compteur en haut
                            st->nb_affiches, st->nb_total, st->nb_affiches ? st->scroll + 1 : 0), x0, y0, FONT_SIZE, WHITE);
        DrawLine(250, yh + 22, 1215, yh + 22, WHITE); // trait horizontal sous les entetes

        const char *cols[] = {"#", "Nom", "Prenom", "Age", "Sexe", "Notes (N1..N5)", "Moyenne"}; // noms des 7 colonnes
        int posX[] = {x0, x0 + 65, x0 + 235, x0 + 405, x0 + 475, x0 + 545, x0 + 835}; // positions X de chaque colonne
        for (int c = 0; c < 7; c++) DrawText(cols[c], posX[c], yh, FONT_SIZE, WHITE); // dessine les 7 titres de colonnes

        int max_r = (int)((zone.height - 75) / 28); // nombre de lignes qui rentrent dans le cadre
        for (int i = 0; i < max_r && (st->scroll + i) < st->nb_affiches; i++) { // boucle sur les lignes visibles
            int idx = st->scroll + i, y = yh + 30 + i * 28; // indice reel et position Y de la ligne
            const Etudiant *e = &st->affichage[idx]; // pointeur vers letudient a afficher
            DrawText(TextFormat("%d", idx + 1), posX[0], y, FONT_SIZE, WHITE); // numero
            DrawText(e->nom, posX[1], y, FONT_SIZE, WHITE); // nom
            DrawText(e->prenom, posX[2], y, FONT_SIZE, WHITE); // prenom
            DrawText(TextFormat("%d", e->age), posX[3], y, FONT_SIZE, WHITE); // age
            DrawText(TextFormat("%c", e->sexe), posX[4], y, FONT_SIZE, WHITE); // sexe
            DrawText(TextFormat("%.1f  %.1f  %.1f  %.1f  %.1f", // les 5 notes alignees
                                e->notes[0], e->notes[1], e->notes[2], e->notes[3], e->notes[4]), posX[5], y, FONT_SIZE, WHITE);
            DrawText(TextFormat("%.2f", e->moyenne), posX[6], y, FONT_SIZE, WHITE); // moyenne generale
        } 
    } else { // sinon on affiche les courbes gnuplot
        DrawText(TITRES_PNG[st->graphe_idx], 270, top + 14, FONT_SIZE, WHITE); // titre de la courbe active
        if (bouton((Rectangle){680, (float)(top + 8), 110, 28}, "< Precedent", false)) charger_graphe(st, st->graphe_idx - 1); // courbe davant
        if (bouton((Rectangle){800, (float)(top + 8), 110, 28}, "Suivant >", false))   charger_graphe(st, st->graphe_idx + 1); // courbe dapres
        if (bouton((Rectangle){920, (float)(top + 8), 130, 28}, "Recalculer", false)) { // bouton recalculer
            generer_courbes_gnuplot(); // relance les mesures et gnuplot
            charger_graphe(st, st->graphe_idx); // recharge limage
            snprintf(st->statut, sizeof(st->statut), "Courbes recalculees avec gnuplot."); // message en bas
        } // fin recalculer
        if (st->graphe_charge) { // si limage png est bien chargee
            Rectangle src = {0, 0, (float)st->tex_graphe.width, (float)st->tex_graphe.height}; // taille source de limage
            Rectangle dst = {265, (float)(top + 44), zone.width - 20, zone.height - 52}; // taille destination dans le cadre
            DrawTexturePro(st->tex_graphe, src, dst, (Vector2){0, 0}, 0.0f, WHITE); // affiche limage redimensionnee
        } else { // si gnuplot na pas genere limage
            DrawText("Courbe introuvable (verifiez que gnuplot est installe).", 270, top + 60, FONT_SIZE, WHITE); // message derreur
        } // fin affichage image
    } // fin vue courbes
} 

