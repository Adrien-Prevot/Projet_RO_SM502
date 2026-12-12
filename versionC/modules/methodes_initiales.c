/*
 * Algorithmes pour construire la proposition de transport initiale :
 *   - Méthode du coin Nord-Ouest
 *   - Méthode de Balas-Hammer
 * Et calcul du coût total de transport.
 */
#include "methodes_initiales.h"

#include <string.h>

#include "lecture_donnees.h"

/* Somme des (coût unitaire x quantité transportée). */
int64_t calculer_cout_total(const Probleme *pb, const Proposition *p) {
    int64_t total = 0;
    for (int x = 0; x < pb->n * pb->m; x++) total += pb->couts[x] * p->quantites[x];
    return total;
}

static int64_t min64(int64_t a, int64_t b) { return a < b ? a : b; }

/*
 * Méthode du coin Nord-Ouest :
 * on part en haut à gauche (P1, C1) et on remplit au maximum,
 * en descendant quand la provision est épuisée et en allant à droite
 * quand la commande est satisfaite.
 */
Proposition methode_nord_ouest(const Probleme *pb, int afficher) {
    int n = pb->n, m = pb->m;
    Proposition p = creer_proposition_vide(n, m);
    int64_t *prov = allouer(sizeof(int64_t) * n), *cmd = allouer(sizeof(int64_t) * m);
    memcpy(prov, pb->provisions, sizeof(int64_t) * n);
    memcpy(cmd, pb->commandes, sizeof(int64_t) * m);

    if (afficher) AFF("\n--- Proposition initiale : Methode Nord-Ouest ---\n");

    int i = 0, j = 0;
    while (i < n && j < m) {
        int64_t q = min64(prov[i], cmd[j]);
        p.quantites[i * m + j] = q;
        p.base[i * m + j] = 1;
        prov[i] -= q;
        cmd[j] -= q;
        if (afficher) AFF("  Case (P%d, C%d) <- %" PRId64 "\n", i + 1, j + 1, q);

        if (prov[i] == 0 && cmd[j] == 0) {
            i++;
            j++;
        } else if (prov[i] == 0) {
            i++;
        } else {
            j++;
        }
    }
    free(prov);
    free(cmd);
    return p;
}

/* Candidat de Balas-Hammer : une ligne ou une colonne avec sa pénalité. */
typedef struct {
    int64_t penalite, capacite, cout_min;
    int est_ligne, indice; /* ligne P_{indice+1} ou colonne C_{indice+1} */
    int i, j;              /* meilleure case de cette ligne/colonne */
} Candidat;

/*
 * Pénalité d'une ligne (ou colonne) = différence entre ses deux plus petits coûts
 * actifs (ou le coût lui-même s'il ne reste qu'une case). Meilleure case = coût
 * minimal, puis plus grande quantité possible, puis plus petit indice.
 */
static Candidat penalite(const Probleme *pb, int est_ligne, int indice, const unsigned char *lig_act,
                         const unsigned char *col_act, const int64_t *prov, const int64_t *cmd) {
    int n = pb->n, m = pb->m, taille = est_ligne ? m : n;
    int64_t min1 = INT64_MAX, min2 = INT64_MAX;
    for (int k = 0; k < taille; k++) {
        if (est_ligne ? !col_act[k] : !lig_act[k]) continue;
        int64_t c = est_ligne ? pb->couts[indice * m + k] : pb->couts[k * m + indice];
        if (c < min1) {
            min2 = min1;
            min1 = c;
        } else if (c < min2) {
            min2 = c;
        }
    }
    Candidat cd;
    cd.penalite = (min2 == INT64_MAX) ? min1 : min2 - min1;
    cd.cout_min = min1;
    cd.est_ligne = est_ligne;
    cd.indice = indice;
    cd.capacite = -1;
    cd.i = cd.j = -1;
    for (int k = 0; k < taille; k++) {
        if (est_ligne ? !col_act[k] : !lig_act[k]) continue;
        int i = est_ligne ? indice : k, j = est_ligne ? k : indice;
        if (pb->couts[i * m + j] != min1) continue;
        int64_t cap = min64(prov[i], cmd[j]);
        if (cap > cd.capacite) {
            cd.capacite = cap;
            cd.i = i;
            cd.j = j;
        }
    }
    return cd;
}

/* Tri des cases restantes par (coût, i, j) croissants. */
static const Probleme *g_pb_tri;
static int comparer_cases(const void *a, const void *b) {
    const Arete *x = a, *y = b;
    int m = g_pb_tri->m;
    int64_t cx = g_pb_tri->couts[x->i * m + x->j], cy = g_pb_tri->couts[y->i * m + y->j];
    if (cx != cy) return cx < cy ? -1 : 1;
    if (x->i != y->i) return x->i - y->i;
    return x->j - y->j;
}

/*
 * Méthode de Balas-Hammer :
 * à chaque étape, on calcule les pénalités, on affiche la ou les lignes/colonnes
 * de pénalité maximale, puis on remplit l'arête de plus petit coût.
 * Départage : plus grande quantité possible, puis plus petit coût, puis ordre
 * (lignes avant colonnes, indices croissants).
 */
Proposition methode_balas_hammer(const Probleme *pb, int afficher) {
    int n = pb->n, m = pb->m;
    Proposition p = creer_proposition_vide(n, m);
    int64_t *prov = allouer(sizeof(int64_t) * n), *cmd = allouer(sizeof(int64_t) * m);
    memcpy(prov, pb->provisions, sizeof(int64_t) * n);
    memcpy(cmd, pb->commandes, sizeof(int64_t) * m);
    unsigned char *lig_act = allouer(n), *col_act = allouer(m);
    memset(lig_act, 1, (size_t)n);
    memset(col_act, 1, (size_t)m);
    Candidat *cands = allouer(sizeof(Candidat) * (n + m));

    if (afficher) AFF("\n--- Proposition initiale : Methode de Balas-Hammer ---\n");

    int etape = 1;
    for (;;) {
        int nb_l = 0, nb_c = 0;
        for (int i = 0; i < n; i++) nb_l += lig_act[i];
        for (int j = 0; j < m; j++) nb_c += col_act[j];
        if (nb_l == 0 || nb_c == 0) break;

        /* Une seule ligne ou colonne restante : on termine par coûts croissants. */
        if (nb_l == 1 || nb_c == 1) {
            Arete *cases = allouer(sizeof(Arete) * (size_t)nb_l * nb_c);
            int k = 0;
            for (int i = 0; i < n; i++)
                for (int j = 0; j < m; j++)
                    if (lig_act[i] && col_act[j]) cases[k++] = (Arete){i, j};
            g_pb_tri = pb;
            qsort(cases, (size_t)k, sizeof(Arete), comparer_cases);
            for (int t = 0; t < k; t++) {
                int i = cases[t].i, j = cases[t].j;
                if (!lig_act[i] || !col_act[j]) continue;
                int64_t q = min64(prov[i], cmd[j]);
                p.quantites[i * m + j] = q;
                p.base[i * m + j] = 1;
                prov[i] -= q;
                cmd[j] -= q;
                if (afficher)
                    AFF("  Etape %d (derniere ligne/colonne) : arete (P%d, C%d) [cout=%" PRId64
                        "] <- %" PRId64 "\n",
                        etape, i + 1, j + 1, pb->couts[i * m + j], q);
                etape++;
                if (prov[i] == 0) lig_act[i] = 0;
                if (cmd[j] == 0) col_act[j] = 0;
            }
            free(cases);
            break;
        }

        /* Calcul des pénalités de toutes les lignes puis de toutes les colonnes. */
        int nb = 0;
        for (int i = 0; i < n; i++)
            if (lig_act[i]) cands[nb++] = penalite(pb, 1, i, lig_act, col_act, prov, cmd);
        for (int j = 0; j < m; j++)
            if (col_act[j]) cands[nb++] = penalite(pb, 0, j, lig_act, col_act, prov, cmd);

        int64_t pen_max = INT64_MIN;
        for (int k = 0; k < nb; k++)
            if (cands[k].penalite > pen_max) pen_max = cands[k].penalite;

        /* Affichage des lignes/colonnes de pénalité maximale et choix. */
        if (afficher) AFF("  Etape %d | Penalite max = %" PRId64 " (", etape, pen_max);
        int choisi = -1, premier = 1;
        for (int k = 0; k < nb; k++) {
            if (cands[k].penalite != pen_max) continue;
            if (afficher) {
                AFF("%s%s%d", premier ? "" : ", ", cands[k].est_ligne ? "Ligne P" : "Colonne C",
                    cands[k].indice + 1);
                premier = 0;
            }
            if (choisi < 0 || cands[k].capacite > cands[choisi].capacite ||
                (cands[k].capacite == cands[choisi].capacite &&
                 cands[k].cout_min < cands[choisi].cout_min))
                choisi = k;
        }
        if (afficher) AFF(")\n");

        Candidat *c = &cands[choisi];
        int is = c->i, js = c->j;
        int64_t q = min64(prov[is], cmd[js]);
        p.quantites[is * m + js] = q;
        p.base[is * m + js] = 1;
        prov[is] -= q;
        cmd[js] -= q;
        if (afficher)
            AFF("    -> Choix sur %s%d : arete (P%d, C%d) [cout=%" PRId64 "] <- %" PRId64 "\n",
                c->est_ligne ? "Ligne P" : "Colonne C", c->indice + 1, is + 1, js + 1,
                pb->couts[is * m + js], q);

        if (prov[is] == 0) lig_act[is] = 0;
        if (cmd[js] == 0) col_act[js] = 0;
        etape++;
    }

    free(prov);
    free(cmd);
    free(lig_act);
    free(col_act);
    free(cands);
    return p;
}
