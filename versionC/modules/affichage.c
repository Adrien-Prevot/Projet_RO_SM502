/*
 * Affichage propre et aligné de tous les tableaux (coûts, transport, potentiels, marginaux).
 * La largeur de chaque colonne est calculée automatiquement pour éviter tout décalage.
 */
#include "affichage.h"

#include <string.h>

#define TXT 32 /* taille max du texte d'une case */

static int maxi(int a, int b) { return a > b ? a : b; }

/* Écrit " texte " aligné à gauche (gauche = 1) ou à droite sur 'largeur' caractères. */
static void case_texte(const char *texte, int largeur, int gauche) {
    if (gauche)
        AFF(" %-*s ", largeur, texte);
    else
        AFF(" %*s ", largeur, texte);
}

/*
 * Dessine un tableau aligné avec des bordures simples.
 * Lignes nommées P1..Pn, colonnes C1..Cm. 'cellules' contient n x m textes.
 * 'droite' (provisions) et 'bas' (commandes) sont optionnels (NULL).
 */
static void afficher_grille(const char *titre, int n, int m, char (*cellules)[TXT],
                            const int64_t *droite, const int64_t *bas) {
    char tmp[TXT];

    /* Largeur de la colonne des étiquettes */
    int larg_etiq = 4;
    for (int i = 0; i < n; i++) larg_etiq = maxi(larg_etiq, snprintf(tmp, TXT, "P%d", i + 1));
    if (bas) larg_etiq = maxi(larg_etiq, (int)strlen("Commandes"));

    /* Largeur de chaque colonne */
    int *larg = allouer(sizeof(int) * m);
    for (int j = 0; j < m; j++) {
        larg[j] = snprintf(tmp, TXT, "C%d", j + 1);
        for (int i = 0; i < n; i++) larg[j] = maxi(larg[j], (int)strlen(cellules[i * m + j]));
        if (bas) larg[j] = maxi(larg[j], snprintf(tmp, TXT, "%" PRId64, bas[j]));
    }

    /* Largeur de la colonne de droite (provisions) */
    int64_t total = 0;
    if (bas)
        for (int j = 0; j < m; j++) total += bas[j];
    int larg_d = 0;
    if (droite) {
        larg_d = (int)strlen("Provisions");
        for (int i = 0; i < n; i++) larg_d = maxi(larg_d, snprintf(tmp, TXT, "%" PRId64, droite[i]));
        if (bas) larg_d = maxi(larg_d, snprintf(tmp, TXT, "%" PRId64, total));
    }

    /* Ligne séparatrice +-----+----+ */
#define SEPARATEUR()                                                     \
    do {                                                                 \
        AFF("+");                                                        \
        for (int k = 0; k < larg_etiq + 2; k++) AFF("-");                \
        AFF("+");                                                        \
        for (int jj = 0; jj < m; jj++) {                                 \
            for (int k = 0; k < larg[jj] + 2; k++) AFF("-");             \
            AFF("+");                                                    \
        }                                                                \
        if (droite) {                                                    \
            for (int k = 0; k < larg_d + 2; k++) AFF("-");               \
            AFF("+");                                                    \
        }                                                                \
        AFF("\n");                                                       \
    } while (0)

    AFF("\n=== %s ===\n", titre);
    SEPARATEUR();

    /* En-tête */
    AFF("|");
    case_texte("", larg_etiq, 1);
    for (int j = 0; j < m; j++) {
        snprintf(tmp, TXT, "C%d", j + 1);
        AFF("|");
        case_texte(tmp, larg[j], 0);
    }
    if (droite) {
        AFF("|");
        case_texte("Provisions", larg_d, 0);
    }
    AFF("|\n");
    SEPARATEUR();

    /* Corps */
    for (int i = 0; i < n; i++) {
        snprintf(tmp, TXT, "P%d", i + 1);
        AFF("|");
        case_texte(tmp, larg_etiq, 1);
        for (int j = 0; j < m; j++) {
            AFF("|");
            case_texte(cellules[i * m + j], larg[j], 0);
        }
        if (droite) {
            snprintf(tmp, TXT, "%" PRId64, droite[i]);
            AFF("|");
            case_texte(tmp, larg_d, 0);
        }
        AFF("|\n");
    }
    SEPARATEUR();

    /* Ligne des commandes */
    if (bas) {
        AFF("|");
        case_texte("Commandes", larg_etiq, 1);
        for (int j = 0; j < m; j++) {
            snprintf(tmp, TXT, "%" PRId64, bas[j]);
            AFF("|");
            case_texte(tmp, larg[j], 0);
        }
        if (droite) {
            snprintf(tmp, TXT, "%" PRId64, total);
            AFF("|");
            case_texte(tmp, larg_d, 0);
        }
        AFF("|\n");
        SEPARATEUR();
    }
#undef SEPARATEUR
    free(larg);
}

/* Matrice des coûts unitaires avec provisions et commandes. */
void afficher_matrice_couts(const Probleme *pb) {
    int n = pb->n, m = pb->m;
    char (*cel)[TXT] = allouer(sizeof(*cel) * (size_t)n * m);
    for (int x = 0; x < n * m; x++) snprintf(cel[x], TXT, "%" PRId64, pb->couts[x]);
    afficher_grille("Matrice des couts unitaires", n, m, cel, pb->provisions, pb->commandes);
    free(cel);
}

/* Quantités transportées. Une arête de la base de quantité nulle est affichée '0*'. */
void afficher_proposition(const Probleme *pb, const Proposition *p, const char *titre) {
    int n = pb->n, m = pb->m;
    char (*cel)[TXT] = allouer(sizeof(*cel) * (size_t)n * m);
    for (int x = 0; x < n * m; x++) {
        if (p->base[x] && p->quantites[x] == 0)
            snprintf(cel[x], TXT, "0*");
        else
            snprintf(cel[x], TXT, "%" PRId64, p->quantites[x]);
    }
    afficher_grille(titre ? titre : "Proposition de transport", n, m, cel, pb->provisions,
                    pb->commandes);
    free(cel);
}

static void afficher_table(const char *titre, const int64_t *t, int n, int m) {
    char (*cel)[TXT] = allouer(sizeof(*cel) * (size_t)n * m);
    for (int x = 0; x < n * m; x++) snprintf(cel[x], TXT, "%" PRId64, t[x]);
    afficher_grille(titre, n, m, cel, NULL, NULL);
    free(cel);
}

/* Table des coûts potentiels E(P_i) - E(C_j). */
void afficher_couts_potentiels(const int64_t *couts_potentiels, int n, int m) {
    afficher_table("Table des couts potentiels", couts_potentiels, n, m);
}

/* Table des coûts marginaux a_ij - (E(P_i) - E(C_j)). */
void afficher_couts_marginaux(const int64_t *couts_marginaux, int n, int m) {
    afficher_table("Table des couts marginaux", couts_marginaux, n, m);
}
