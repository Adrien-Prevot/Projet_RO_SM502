/*
 * Résolution d'un problème de A à Z :
 *   1. Lecture du fichier .txt correspondant dans donnees/
 *   2. Calcul de la proposition initiale (Nord-Ouest ou Balas-Hammer)
 *   3. Optimisation par la méthode du marche-pied avec potentiels
 */
#include "resolution.h"

#include <string.h>

#include "affichage.h"
#include "lecture_donnees.h"
#include "marche_pied.h"
#include "methodes_initiales.h"

static char g_dossier_exe[1024] = "";

/* Garde le dossier de l'exécutable pour trouver donnees/ même si on lance
 * le programme depuis un autre dossier. */
void initialiser_chemins(const char *argv0) {
    if (!argv0) return;
    strncpy(g_dossier_exe, argv0, sizeof(g_dossier_exe) - 1);
    char *fin = NULL;
    for (char *c = g_dossier_exe; *c; c++)
        if (*c == '/' || *c == '\\') fin = c;
    if (fin)
        fin[1] = '\0';
    else
        g_dossier_exe[0] = '\0';
}

static int ouvrir_probleme(int numero_pb, Probleme *pb) {
    char chemin[1200];
    snprintf(chemin, sizeof chemin, "donnees/pb%02d.txt", numero_pb);
    FILE *f = fopen(chemin, "r");
    if (f) {
        fclose(f);
    } else if (g_dossier_exe[0]) {
        snprintf(chemin, sizeof chemin, "%sdonnees/pb%02d.txt", g_dossier_exe, numero_pb);
    }
    return lire_probleme(chemin, pb);
}

int64_t resoudre_probleme(int numero_pb, const char *methode) {
    Probleme pb;
    if (ouvrir_probleme(numero_pb, &pb) != 0) return -1;
    int no = strcmp(methode, "NO") == 0;

    AFF("############################################################\n");
    AFF("PROBLEME DE TRANSPORT N\xC2\xB0%d (%d fournisseurs x %d clients)\n", numero_pb, pb.n, pb.m);
    AFF("Methode initiale choisie : %s\n", no ? "Nord-Ouest" : "Balas-Hammer");
    AFF("############################################################\n");

    afficher_matrice_couts(&pb);

    Proposition p = no ? methode_nord_ouest(&pb, 1) : methode_balas_hammer(&pb, 1);
    afficher_proposition(&pb, &p, "Proposition initiale obtenue");
    AFF("  Cout initial = %" PRId64 "\n", calculer_cout_total(&pb, &p));

    int nb_iter = 0;
    int64_t cout_final = resoudre_marche_pied(&pb, &p, 1, 500, &nb_iter);
    AFF("\nTermine en %d iteration(s). Cout optimal = %" PRId64 ".\n", nb_iter, cout_final);

    liberer_proposition(&p);
    liberer_probleme(&pb);
    return cout_final;
}
