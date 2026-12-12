#include "ui.h"
#include <stdlib.h>
#include <time.h>

int main(void) {
    srand((unsigned int)time(NULL));
     // point dentree principal de linterface graphique
    InitWindow(1240, 720, "Gestion Etudiants - S1 / S2 / S3"); // cree la fenetre de 1240x720 pixels
    SetTargetFPS(60); // limite a 60 images par seconde

    UIState st = {0}; // met toute la structure detat a zero
    st.f_sexe   = 'M'; // sexe M par defaut
    st.champ_n  = creer_champ((Rectangle){250, 76, 95, 30}, "100", 6, "N :", TYPE_INT); // case N initialisee a 1000
    st.champ_k  = creer_champ((Rectangle){470, 76, 65, 30}, "10", 4, "K :", TYPE_INT); // case K initialisee a 10
    st.f_nom    = creer_champ((Rectangle){0}, "Boudraa", 30, "Nom", TYPE_TEXT); // case Nom par defaut
    st.f_prenom = creer_champ((Rectangle){0}, "Ilyes", 30, "Prenom", TYPE_TEXT); // case Prenom par defaut
    st.f_age    = creer_champ((Rectangle){0}, "20", 2, "Age", TYPE_INT); // case Age par defaut
    st.r_valeur = creer_champ((Rectangle){0}, "16.50", 20, "Valeur :", TYPE_FLOAT); // case Valeur par defaut

    const char *lbl[NB_MAT] = {"N1", "N2", "N3", "N4", "N5"}; // noms des 5 matieres
    for (int i = 0; i < NB_MAT; i++) st.f_notes[i] = creer_champ((Rectangle){0}, "16.0", 5, lbl[i], TYPE_FLOAT); // initialise les 5 notes

    int n_init = 0; // compteur detudients lus depuis le fichier binaire
    Etudiant *init = charger_base_binaire(FICHIER_BIN_ETUDIANTS, &n_init); // tente de charger etudiants.bin au demarage
    if (init && n_init > 0) { // si le fichier contenait des donnees
        synchroniser_structures(&st, init, n_init); // charge les etudients dans S1, S2 et S3
        free(init); // libere le tableau temporaire
        rafraichir_affichage(&st); // affiche la liste recuperee
        snprintf(st.statut, sizeof(st.statut), "Recupere %d etudiant(s) depuis %s.", st.nb_total, FICHIER_BIN_ETUDIANTS); // statut
    } else { // si le fichier etait vide
        snprintf(st.statut, sizeof(st.statut), "Pret. Cliquez sur Generer, Ajouter ou Rechercher."); // message daccueil
    } // fin chargement initial

    while (!WindowShouldClose() && !st.quitter) { // boucle principale tant quon ferme pas la fenetre
        int wheel = (int)GetMouseWheelMove(); // lit la molette de la souris
        if (wheel && st.v_active == VUE_LISTE) { // si on scrolle dans la vue liste
            st.scroll -= wheel * 4; // avance ou recule de 4 lignes
            int max_s = (st.nb_affiches > VISIBLE_ROWS) ? (st.nb_affiches - VISIBLE_ROWS) : 0; // limite max du scroll
            if (st.scroll < 0) st.scroll = 0; // empeche de monter au dessus de 0
            if (st.scroll > max_s) st.scroll = max_s; // empeche de descendre apres la fin
        }

        BeginDrawing(); // commence le dessin de la frame
        ClearBackground(BLACK); // efface lecran en noir

        DrawText("GESTION ANNUAIRE ETUDIANTS", 20, 14, FONT_SIZE, WHITE); // titre principal en haut
        DrawLine(0, 44, 1240, 44, WHITE); // trait horizontal sous le titre
        DrawLine(230, 44, 230, 690, WHITE); // trait vertical du menu gauche

        /* Menu gauche */
        DrawText("Structure :", 20, 58, FONT_SIZE, WHITE); // titre section Structure
        for (int i = 0; i < 3; i++) { // dessine les 3 boutons S1, S2, S3
            if (bouton((Rectangle){20, (float)(82 + i * 40), 190, 32}, NOMS_STRUCTS[i], (int)st.s_active == i)) { // si clic sur lun deux
                st.s_active = (StructureActive)i; // change la structure active
                rafraichir_affichage(&st); // rafraichit le tableau central
                snprintf(st.statut, sizeof(st.statut), "Structure active : %s", NOMS_STRUCTS[i]); // affiche en bas
            } 
        } 

        DrawText("Generation :", 20, 220, FONT_SIZE, WHITE); // titre section Generation
        if (bouton((Rectangle){20, 245, 190, 32}, NOMS_MODES[st.mode_gen], false)) // bouton pour changer le mode
            st.mode_gen = (ModeGeneration)((st.mode_gen + 1) % 5); // passe au mode suivant parmi les 5

        DrawText("Vue :", 20, 300, FONT_SIZE, WHITE); // titre section Vue
        if (bouton((Rectangle){20, 325, 190, 32}, "Liste", st.v_active == VUE_LISTE)) st.v_active = VUE_LISTE; // affiche le tableau
        if (bouton((Rectangle){20, 365, 190, 32}, "Courbes", st.v_active == VUE_GRAPHES)) { // affiche les courbes
            st.v_active = VUE_GRAPHES; // passe en mode courbes
            if (!FileExists(FICHIERS_PNG[0])) generer_courbes_gnuplot(); // genere les courbes si elles existent pas encore
            charger_graphe(&st, st.graphe_idx); // charge limage actuelle
        } 

        /* Barre d'actions en haut */
        gerer_champ(&st.champ_n); // affiche et gere la case N
        if (bouton((Rectangle){355, 76, 100, 30}, "Generer", false)) { // bouton Generer
            int n = atoi(st.champ_n.texte); // recupere le nombre N
            if (n > 0 && n <= MAX_AFFICHAGE) { // verifie que N est valide
                clock_t d = clock(); // lance chrono
                Etudiant *base = generer_base(n, st.mode_gen); // genere N etudients
                synchroniser_structures(&st, base, n); // remplit S1, S2 et S3
                free(base); // libere le tableau temporaire
                st.temps_ms = ms_depuis(d); // temps total de generation
                rafraichir_affichage(&st); // affiche la structure active
                snprintf(st.statut, sizeof(st.statut), "%d etudiants generes (%s).", n, NOMS_MODES[st.mode_gen]); // statut
            } else { // si N est invalide
                snprintf(st.statut, sizeof(st.statut), "N invalide (1..%d).", MAX_AFFICHAGE); // erreur en bas
            } // fin check N
        } // fin bouton Generer

        gerer_champ(&st.champ_k); // affiche et gere la case K
        if (bouton((Rectangle){545, 76, 95, 30}, "Top-K", false))  action_topk(&st); // bouton Top-K
        if (bouton((Rectangle){650, 76, 85, 30}, "Trier", false))  action_trier(&st); // bouton Trier
        if (bouton((Rectangle){745, 76, 130, 30}, "+ Ajouter...", st.mode_ui == MODE_AJOUT)) // bouton + Ajouter
            st.mode_ui = (st.mode_ui == MODE_AJOUT) ? MODE_NORMAL : MODE_AJOUT; // ouvre ou ferme le formulaire dajout
        if (bouton((Rectangle){885, 76, 165, 30}, "Rechercher / Suppr", st.mode_ui == MODE_RECHERCHE)) // bouton Rechercher/Suppr
            st.mode_ui = (st.mode_ui == MODE_RECHERCHE) ? MODE_NORMAL : MODE_RECHERCHE; // ouvre ou ferme le panneau recherche

        dessiner_panneaux_et_liste(&st); // dessine les formulaires et le contenu central

        /* Sauvegarde / Quitter en bas */
        DrawText("Fichier binaire :", 250, 656, FONT_SIZE, WHITE); // label sauvegarde en bas
        if (bouton((Rectangle){395, 650, 255, 30}, "Enregistrer .bin & Quitter", false)) { // bouton sauvegarder et quitter
            Etudiant *buf = (st.nb_total > 0) ? malloc((size_t)st.nb_total * sizeof(Etudiant)) : NULL; // tableau temporaire
            int idx = 0; // compteur
            for (T_List p = st.s1_liste; p && buf; p = p->next) buf[idx++] = p->value; // copie S1 dans le buffer
            sauvegarder_base_binaire(FICHIER_BIN_ETUDIANTS, buf, idx); // ecrit dans etudiants.bin
            free(buf); // libere le buffer
            st.quitter = true; // demande a fermer la fenetre
        } 
        if (bouton((Rectangle){665, 650, 275, 30}, "Quitter (Laisser .bin vide)", false)) { // bouton quitter sans sauvegarder
            vider_fichier_binaire(FICHIER_BIN_ETUDIANTS); // vide le fichier etudiants.bin
            st.quitter = true; // ferme la fenetre
        } 

        DrawLine(0, 690, 1240, 690, WHITE); // ligne au dessus de la barre detat
        DrawText(TextFormat("%s  |  Temps : %.3f ms", st.statut, st.temps_ms), 20, 697, FONT_SIZE, WHITE); // affiche statut et chrono

        EndDrawing(); // affiche la frame a lecran
    } 

    if (st.graphe_charge) UnloadTexture(st.tex_graphe); // libere limage de courbe en memoire GPU
    nettoyer_fichiers_courbes(); // suprime les .png, .dat et .gp a la fermeture
    detruire_liste(st.s1_liste); // libere la liste S1
    detruit_arbre(&st.s3_abr); // libere labr S3
    free(st.s2_tab); // libere le tableau S2
    free(st.affichage); // libere le tableau daffichage
    CloseWindow(); // ferme proprement la fenetre raylib
    return 0;
}