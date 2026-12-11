#include "benchmark.h" // on inclu le header du benchmark
#include "etudiant.h" // pour generer les bases detudients et comparer les moyennes
#include "listes_chainees.h" // pour tester S1 liste chainee
#include "tableaux.h" // pour tester S2 tableau trie
#include "arbre.h" // pour tester S3 abr
#include <stdio.h> // pour fopen, fprintf, fclose et remove
#include <stdlib.h> // pour malloc, free et system()
#include <string.h> // pour memcpy
#include <time.h> // pour mesurer les temps avec clock()

/* ---------------- BONUS : TAS MAX (TP3) ---------------- */
static void entasser(Etudiant t[], int n, int i) { // retablit la propriete du tas max a partir de lindice i
    int max = i, g = 2 * i + 1, d = 2 * i + 2; // indices du noeud courant, fils gauche et fils droit
    if (g < n && t[g].moyenne > t[max].moyenne) max = g; // si le fils gauche est plus grand il devient le max
    if (d < n && t[d].moyenne > t[max].moyenne) max = d; // si le fils droit est encore plus grand il devient le max
    if (max != i) { // si un des fils etait plus grand que le pere
        Etudiant tmp = t[i]; t[i] = t[max]; t[max] = tmp; // on echange le pere avec le plus grand fils
        entasser(t, n, max); // on continue de faire descendre lelement recursivement
    } // fin if
} // fin de entasser

static double top_k_tas_max(const Etudiant src[], int n, int k) { // mesure le temps pour extraire les K meilleurs avec un tas max
    Etudiant *tas = (Etudiant *)malloc((size_t)n * sizeof(Etudiant)); // alloue une copie pour pas modifier src
    if (!tas) return 0.0; // sort si echec malloc
    memcpy(tas, src, (size_t)n * sizeof(Etudiant)); // copie les etudients dans le tableau tas

    clock_t d = clock(); // lance le chrono du bonus tas max
    for (int i = n / 2 - 1; i >= 0; i--) entasser(tas, n, i); // construit le tas max en O(n)
    int taille = n; // taille actuelle du tas
    for (int i = 0; i < k && taille > 0; i++) { // extrait les K plus grandes moyennes une par une
        tas[0] = tas[taille - 1]; // remplace la racine (le max) par le dernier element
        taille--; // reduit la taille du tas
        entasser(tas, taille, 0); // reorganise le tas depuis la racine en O(log n)
    } // fin boucle extraction K
    clock_t f = clock(); // arrete le chrono
    free(tas); // libere la memoire du tas
    return ((double)(f - d) / CLOCKS_PER_SEC) * 1000.0; // retourne le temps en milliseconde
} // fin de top_k_tas_max

/* Parcours infixe silencieux (sans printf) pour mesurer le temps pur d'affichage trie ABR */
static void parcours_infixe_pur(Noeud *r) { // parcourt tout labr sans ralentir avec printf dans le terminal
    if (!r) return; // condition darret
    parcours_infixe_pur(r->gauche); // visite gauche
    (void)r->etudiant.moyenne; // lit la moyenne pour simuler lacces a la donnee
    parcours_infixe_pur(r->droite); // visite droite
} // fin de parcours_infixe_pur

/* ---------------- MESURES COMPLETES & GNUPLOT ---------------- */
void generer_courbes_gnuplot(void) { // execute le protocole de test de 1000 a 20000 et trace les 6 graphes
    int tailles[] = {1000, 5000, 10000, 15000, 20000}; // les 5 tailles N demandees par lenonce
    int nb_tailles = 5; // nombre de points sur laxe X
    int REP = 200; // on repete 200 fois les operations rapides pour avoir une mesure precise

    FILE *f_ajout = fopen("mesures_ajout.dat", "w"); // ouvre le fichier de donnees pour la courbe ajout
    FILE *f_rech  = fopen("mesures_recherche.dat", "w"); // ouvre le fichier pour la courbe recherche
    FILE *f_suppr = fopen("mesures_suppression.dat", "w"); // ouvre le fichier pour la courbe suppression
    FILE *f_tri   = fopen("mesures_affichage_trie.dat", "w"); // ouvre le fichier pour la courbe affichage trie
    FILE *f_topk  = fopen("mesures_topk.dat", "w"); // ouvre le fichier pour la courbe top-k
    FILE *f_cas   = fopen("mesures_meilleur_pire_cas.dat", "w"); // ouvre le fichier pour meilleur vs pire cas

    if (!f_ajout || !f_rech || !f_suppr || !f_tri || !f_topk || !f_cas) return; // sort si un fichier na pas pu souvrir

    fprintf(f_ajout, "# N  S1_Liste_Tete(ms)  S1_Liste_Fin(ms)  S2_TabTrie(ms)  S3_ABR(ms)\n"); // entete fichier 1
    fprintf(f_rech,  "# N  S1_Liste(ms)  S2_TabTrie(ms)  S3_ABR(ms)\n"); // entete fichier 2
    fprintf(f_suppr, "# N  S1_Liste(ms)  S2_TabTrie(ms)  S3_ABR(ms)\n"); // entete fichier 3
    fprintf(f_tri,   "# N  S1_TriRapide(ms)  S2_DejaTrie(ms)  S3_Infixe(ms)\n"); // entete fichier 4
    fprintf(f_topk,  "# N  S1_TriRapide(ms)  S2_Direct(ms)  S3_ABR(ms)  Bonus_TasMax(ms)\n"); // entete fichier 5
    fprintf(f_cas,   "# N  S2_Meilleur(Croissant)  S2_Pire(Decroissant)  S3_Meilleur(Equilibre)  S3_Pire(Croissant)\n"); // entete fichier 6

    for (int idx = 0; idx < nb_tailles; idx++) { // boucle sur chaque taille N (1000, 5000, ...)
        int n = tailles[idx]; // taille courante N
        Etudiant *base = generer_base(n, GEN_ALEATOIRE); // genere N etudients aleatoires pour le cas moyen
        Etudiant cible_etu = base[n / 2]; // prend un etudient au milieu comme cible de recherche/suppression
        float cible_moy = cible_etu.moyenne; // recupere sa moyenne

        /* ==================== 1. AJOUT (construction de N elements) ==================== */
        /* S1 Liste ajout en tete O(1) par element -> O(n) total */
        T_List s1_tete = NULL; // initialise la liste S1 tete
        clock_t d = clock(); // lance chrono
        for (int i = 0; i < n; i++) s1_tete = ajouter_tete(s1_tete, base[i]); // ajoute les N etudients en tete
        double t_ajout_s1_tete = ((double)(clock() - d) / CLOCKS_PER_SEC) * 1000.0; // temps en ms

        /* S1 Liste ajout en fin O(n) par element -> O(n^2) total */
        T_List s1_fin = NULL; // initialise la liste S1 fin
        d = clock(); // lance chrono
        for (int i = 0; i < n; i++) s1_fin = ajouter_fin(s1_fin, base[i]); // ajoute les N etudients a la fin
        double t_ajout_s1_fin = ((double)(clock() - d) / CLOCKS_PER_SEC) * 1000.0; // temps en ms
        detruire_liste(s1_fin); // libere cette deuxieme liste dont on a plus besoin

        /* S2 Tableau trie par insertion -> O(n^2) total */
        Etudiant *s2 = (Etudiant *)malloc((size_t)n * sizeof(Etudiant)); // alloue le tableau S2
        memcpy(s2, base, (size_t)n * sizeof(Etudiant)); // copie la base dedans
        d = clock(); // lance chrono
        tri_insertion(s2, n); // trie S2 par insertion
        double t_ajout_s2 = ((double)(clock() - d) / CLOCKS_PER_SEC) * 1000.0; // temps en ms

        /* S3 ABR cas moyen -> O(n log n) total */
        Noeud *s3 = NULL; // initialise labr S3
        d = clock(); // lance chrono
        for (int i = 0; i < n; i++) inserer_abr(&s3, base[i]); // insere les N etudients dans labr
        double t_ajout_s3 = ((double)(clock() - d) / CLOCKS_PER_SEC) * 1000.0; // temps en ms

        fprintf(f_ajout, "%d  %.4f  %.4f  %.4f  %.4f\n", // ecrit la ligne de resultats dans mesures_ajout.dat
                n, t_ajout_s1_tete, t_ajout_s1_fin, t_ajout_s2, t_ajout_s3);

        /* ==================== 2. RECHERCHE (moyenne sur REP repetitions) ==================== */
        d = clock(); // lance chrono recherche S1
        for (int r = 0; r < REP; r++) { // repete 200 fois
            for (T_List p = s1_tete; p != NULL; p = p->next) { // parcourt la liste sequentiellement
                if (comparer_moyenne(p->value.moyenne, cible_moy) == 0) {} // teste la moyenne
            } // fin parcours
        } // fin repetitions
        double t_rech_s1 = (((double)(clock() - d) / CLOCKS_PER_SEC) * 1000.0) / REP; // divise par REP pour avoir le temps moyen

        d = clock(); // lance chrono recherche dichotomique S2
        for (int r = 0; r < REP; r++) { // repete 200 fois
            int g = 0, dr = n - 1; // bornes gauche et droite
            while (g <= dr) { // boucle de dichotomie
                int m = (g + dr) / 2; // indice du milieu
                int cmp = comparer_moyenne(s2[m].moyenne, cible_moy); // compare avec la cible
                if (cmp == 0) break; // trouve on sort
                else if (cmp < 0) g = m + 1; // cherche a droite
                else dr = m - 1; // cherche a gauche
            } // fin while dichotomie
        } // fin repetitions
        double t_rech_s2 = (((double)(clock() - d) / CLOCKS_PER_SEC) * 1000.0) / REP; // temps moyen S2

        int nb_trouves = 0; // compteur pour labr
        d = clock(); // lance chrono recherche ABR S3
        for (int r = 0; r < REP; r++) rechercher_abr(s3, cible_moy, &nb_trouves); // repete 200 fois rechercher_abr
        double t_rech_s3 = (((double)(clock() - d) / CLOCKS_PER_SEC) * 1000.0) / REP; // temps moyen S3

        fprintf(f_rech, "%d  %.5f  %.5f  %.5f\n", n, t_rech_s1, t_rech_s2, t_rech_s3); // ecrit dans mesures_recherche.dat

        /* ==================== 3. AFFICHAGE TRIE ==================== */
        T_List copie_tri = NULL; // copie de S1 pour la trier sans casser s1_tete
        for (int i = 0; i < n; i++) copie_tri = ajouter_tete(copie_tri, base[i]); // remplit la copie
        d = clock(); // lance chrono
        copie_tri = tri_rapide_liste(copie_tri); // trie la liste avec tri rapide
        for (T_List p = copie_tri; p != NULL; p = p->next) (void)p->value.moyenne; // parcourt la liste triee
        double t_tri_s1 = ((double)(clock() - d) / CLOCKS_PER_SEC) * 1000.0; // temps total S1
        detruire_liste(copie_tri); // libere la copie

        d = clock(); // lance chrono S2
        for (int i = 0; i < n; i++) (void)s2[i].moyenne; // S2 est deja trie donc juste parcours lineaire
        double t_tri_s2 = ((double)(clock() - d) / CLOCKS_PER_SEC) * 1000.0; // temps S2

        d = clock(); // lance chrono S3
        parcours_infixe_pur(s3); // parcours infixe croissant de labr
        double t_tri_s3 = ((double)(clock() - d) / CLOCKS_PER_SEC) * 1000.0; // temps S3

        fprintf(f_tri, "%d  %.4f  %.4f  %.4f\n", n, t_tri_s1, t_tri_s2, t_tri_s3); // ecrit dans mesures_affichage_trie.dat

        /* ==================== 4. TOP-K (k = 10) + BONUS TAS MAX ==================== */
        int k = 10; // on cherche les 10 meilleurs etudients
        T_List copie_top = NULL; // copie de S1
        for (int i = 0; i < n; i++) copie_top = ajouter_tete(copie_top, base[i]); // remplit la copie
        d = clock(); // lance chrono
        copie_top = tri_rapide_liste(copie_top); // trie S1 pour lire les K derniers
        double t_top_s1 = ((double)(clock() - d) / CLOCKS_PER_SEC) * 1000.0; // temps S1
        detruire_liste(copie_top); // libere la copie

        Etudiant res[10]; // petit tableau pour stocker le top 10
        d = clock(); // lance chrono S2
        for (int i = 0; i < k; i++) res[i] = s2[n - 1 - i]; // lit directement les 10 derniers de S2
        double t_top_s2 = ((double)(clock() - d) / CLOCKS_PER_SEC) * 1000.0; // temps S2

        int nb_k = 0; // compteur
        double t_top_s3 = top_k_abr(s3, res, k, &nb_k) * 1000.0; // temps du parcours inverse ABR
        double t_top_tas = top_k_tas_max(base, n, k); // temps du bonus Tas Max

        fprintf(f_topk, "%d  %.4f  %.4f  %.4f  %.4f\n", n, t_top_s1, t_top_s2, t_top_s3, t_top_tas); // ecrit dans mesures_topk.dat

        /* ==================== 5. SUPPRESSION ==================== */
        int n_sup = n; // copie de la taille pour S2
        double t_sup_s1 = supprimer_etudiant_liste(&s1_tete, cible_etu) * 1000.0; // mesure suppression dans S1
        double t_sup_s2 = supprimer_etudiant(s2, &n_sup, cible_etu) * 1000.0; // mesure suppression dans S2
        double t_sup_s3 = supprimer_abr(&s3, cible_moy) * 1000.0; // mesure suppression dans S3

        fprintf(f_suppr, "%d  %.5f  %.5f  %.5f\n", n, t_sup_s1, t_sup_s2, t_sup_s3); // ecrit dans mesures_suppression.dat

        /* ==================== 6. MEILLEUR CAS vs PIRE CAS ==================== */
        Etudiant *crois = generer_base(n, GEN_CROISSANT); // jeu de donnees trie croissant
        Etudiant *decrois = generer_base(n, GEN_DECROISSANT); // jeu de donnees trie decroissant
        Etudiant *equil = generer_base(n, GEN_EQUILIBRE); // jeu de donnees ordonne par mediane

        /* S2 Meilleur cas : deja trie croissant -> O(n) */
        d = clock(); // lance chrono
        tri_insertion(crois, n); // aucun decalage necessaire
        double t_s2_meilleur = ((double)(clock() - d) / CLOCKS_PER_SEC) * 1000.0; // temps meilleur cas S2

        /* S2 Pire cas : trie decroissant -> O(n^2) */
        d = clock(); // lance chrono
        tri_insertion(decrois, n); // decale tout le tableau a chaque insertion
        double t_s2_pire = ((double)(clock() - d) / CLOCKS_PER_SEC) * 1000.0; // temps pire cas S2

        /* S3 ABR Meilleur cas : ordre median equilibre -> O(n log n) */
        Noeud *abr_bon = NULL; // arbre equilibre
        d = clock(); // lance chrono
        for (int i = 0; i < n; i++) inserer_abr(&abr_bon, equil[i]); // insere dans lordre median
        double t_s3_meilleur = ((double)(clock() - d) / CLOCKS_PER_SEC) * 1000.0; // temps meilleur cas ABR

        /* S3 ABR Pire cas : ordre croissant (ABR degenere en liste) -> O(n^2) */
        Noeud *abr_pire = NULL; // arbre degenere
        d = clock(); // lance chrono
        for (int i = 0; i < n; i++) inserer_abr(&abr_pire, crois[i]); // insere toujours a droite
        double t_s3_pire = ((double)(clock() - d) / CLOCKS_PER_SEC) * 1000.0; // temps pire cas ABR

        fprintf(f_cas, "%d  %.4f  %.4f  %.4f  %.4f\n", // ecrit dans mesures_meilleur_pire_cas.dat
                n, t_s2_meilleur, t_s2_pire, t_s3_meilleur, t_s3_pire);

        /* Liberation memoire de cette iteration */
        detruire_liste(s1_tete); // libere S1
        free(s2); // libere S2
        detruit_arbre(&s3); // libere S3
        detruit_arbre(&abr_bon); // libere labr equilibre
        detruit_arbre(&abr_pire); // libere labr degenere
        free(base); free(crois); free(decrois); free(equil); // libere les tableaux generes
    } // fin boucle sur les tailles N

    fclose(f_ajout); fclose(f_rech); fclose(f_suppr); // ferme les 3 premiers fichiers .dat
    fclose(f_tri);   fclose(f_topk); fclose(f_cas);   // ferme les 3 derniers fichiers .dat

    /* ==================== GENERATION DES 6 GRAPHES GNUPLOT ==================== */
    FILE *gp = fopen("tracer.gp", "w"); // cree le script de commandes pour gnuplot
    if (gp) { // si le fichier script est ouvert
        fprintf(gp, // ecrit toutes les instructions gnuplot pour dessiner les 6 PNG
            "set terminal pngcairo size 920,470 enhanced font 'Arial,11'\n"
            "set grid\n"
            "set xlabel 'Nombre d etudiants (N)'\n"
            "set ylabel 'Temps (ms)'\n"

            "set output 'courbe_ajout.png'\n"
            "set title '1. Ajout de N etudiants : S1 vs S2 vs S3'\n"
            "plot 'mesures_ajout.dat' using 1:2 with linespoints lw 2 title 'S1 : Liste tete O(n)', \\\n"
            "     'mesures_ajout.dat' using 1:3 with linespoints lw 2 title 'S1 : Liste fin O(n^2)', \\\n"
            "     'mesures_ajout.dat' using 1:4 with linespoints lw 2 title 'S2 : Tableau trie O(n^2)', \\\n"
            "     'mesures_ajout.dat' using 1:5 with linespoints lw 2 title 'S3 : ABR moyen O(n log n)'\n"

            "set output 'courbe_recherche.png'\n"
            "set title '2. Recherche par moyenne : S1 vs S2 vs S3'\n"
            "plot 'mesures_recherche.dat' using 1:2 with linespoints lw 2 title 'S1 : Liste O(n)', \\\n"
            "     'mesures_recherche.dat' using 1:3 with linespoints lw 2 title 'S2 : Dichotomie O(log n)', \\\n"
            "     'mesures_recherche.dat' using 1:4 with linespoints lw 2 title 'S3 : ABR O(log n)'\n"

            "set output 'courbe_suppression.png'\n"
            "set title '3. Suppression d un etudiant : S1 vs S2 vs S3'\n"
            "plot 'mesures_suppression.dat' using 1:2 with linespoints lw 2 title 'S1 : Liste O(n)', \\\n"
            "     'mesures_suppression.dat' using 1:3 with linespoints lw 2 title 'S2 : Tableau trie O(n)', \\\n"
            "     'mesures_suppression.dat' using 1:4 with linespoints lw 2 title 'S3 : ABR O(log n)'\n"

            "set output 'courbe_affichage_trie.png'\n"
            "set title '4. Affichage trie croissant : S1 vs S2 vs S3'\n"
            "plot 'mesures_affichage_trie.dat' using 1:2 with linespoints lw 2 title 'S1 : Tri rapide O(n log n)', \\\n"
            "     'mesures_affichage_trie.dat' using 1:3 with linespoints lw 2 title 'S2 : Deja trie O(n)', \\\n"
            "     'mesures_affichage_trie.dat' using 1:4 with linespoints lw 2 title 'S3 : Parcours infixe O(n)'\n"

            "set output 'courbe_topk.png'\n"
            "set title '5. Top-K (k=10) : S1 vs S2 vs S3 vs Bonus Tas Max'\n"
            "plot 'mesures_topk.dat' using 1:2 with linespoints lw 2 title 'S1 : Tri rapide O(n log n)', \\\n"
            "     'mesures_topk.dat' using 1:3 with linespoints lw 2 title 'S2 : Acces direct O(k)', \\\n"
            "     'mesures_topk.dat' using 1:4 with linespoints lw 2 title 'S3 : ABR O(h + k)', \\\n"
            "     'mesures_topk.dat' using 1:5 with linespoints lw 2 title 'Bonus : Tas Max O(n + k log n)'\n"

            "set output 'courbe_meilleur_pire_cas.png'\n"
            "set title '6. Meilleur cas vs Pire cas (S2 Tableau trie et S3 ABR)'\n"
            "plot 'mesures_meilleur_pire_cas.dat' using 1:2 with linespoints lw 2 title 'S2 Meilleur (Croissant) O(n)', \\\n"
            "     'mesures_meilleur_pire_cas.dat' using 1:3 with linespoints lw 2 title 'S2 Pire (Decroissant) O(n^2)', \\\n"
            "     'mesures_meilleur_pire_cas.dat' using 1:4 with linespoints lw 2 title 'S3 ABR Equilibre O(n log n)', \\\n"
            "     'mesures_meilleur_pire_cas.dat' using 1:5 with linespoints lw 2 title 'S3 ABR Degenere (Croissant) O(n^2)'\n"
        );
        fclose(gp); // ferme le fichier script
        system("gnuplot tracer.gp"); // execute gnuplot dans le terminal pour generer les 6 images png
    } // fin if gp
} // fin de generer_courbes_gnuplot

void nettoyer_fichiers_courbes(void) { // suprime tous les fichiers generes quand on quitte le programme
    const char *fichiers[] = { // liste de tous les fichiers temporaires a effacer
        "courbe_ajout.png",             // image 1
        "courbe_recherche.png",         // image 2
        "courbe_suppression.png",       // image 3
        "courbe_affichage_trie.png",    // image 4
        "courbe_topk.png",              // image 5
        "courbe_meilleur_pire_cas.png", // image 6
        "mesures_ajout.dat",            // donnees 1
        "mesures_recherche.dat",        // donnees 2
        "mesures_suppression.dat",      // donnees 3
        "mesures_affichage_trie.dat",   // donnees 4
        "mesures_topk.dat",             // donnees 5
        "mesures_meilleur_pire_cas.dat",// donnees 6
        "tracer.gp"                     // script gnuplot
    }; // fin liste fichiers

    int nb = (int)(sizeof(fichiers) / sizeof(fichiers[0])); // calcule combien il y a de fichiers dans la liste
    for (int i = 0; i < nb; i++) { // parcourt chaque nom de fichier
        remove(fichiers[i]); // efface le fichier du disque sil existe
    } 
} 