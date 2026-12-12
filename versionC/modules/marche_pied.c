/*
 * Algorithme complet du marche-pied avec potentiels :
 *   - Mise sous forme d'arbre (gestion dégénérée : cycles puis connexité)
 *   - Calcul des potentiels E(P_i) et E(C_j) tels que a_ij = E(P_i) - E(C_j)
 *   - Calcul des coûts potentiels et marginaux
 *   - Amélioration itérative jusqu'à l'optimum (et gestion du cas delta = 0)
 */
#include "marche_pied.h"

#include <string.h>

#include "affichage.h"
#include "graphe_parcours.h"
#include "methodes_initiales.h"

/* Potentiels de chaque sommet par BFS sur l'arbre, en fixant E(P1) = 0. */
void calculer_potentiels(const Probleme *pb, const unsigned char *base, int64_t *pot, int afficher) {
    int n = pb->n, m = pb->m, N = n + m;
    Adjacence a = construire_adjacence(base, n, m);
    unsigned char *connu = allouer_zero((size_t)N, 1);
    int *file = allouer(sizeof(int) * N);
    for (int s = 0; s < N; s++) pot[s] = 0;
    int tete = 0, queue = 0;
    pot[0] = 0;
    connu[0] = 1;
    file[queue++] = 0;
    while (tete < queue) {
        int u = file[tete++];
        for (int k = 0; k < a.deg[u]; k++) {
            int v = a.voisins[u * N + k];
            if (connu[v]) continue;
            if (u < n)
                pot[v] = pot[u] - pb->couts[u * m + (v - n)];
            else
                pot[v] = pot[u] + pb->couts[v * m + (u - n)];
            connu[v] = 1;
            file[queue++] = v;
        }
    }

    if (afficher) {
        AFF("\n  Potentiels calcules (base E(P1) = 0) :\n");
        AFF("    Fournisseurs : ");
        for (int i = 0; i < n; i++) AFF("%sE(P%d)=%" PRId64, i ? ", " : "", i + 1, pot[i]);
        AFF("\n    Clients      : ");
        for (int j = 0; j < m; j++) AFF("%sE(C%d)=%" PRId64, j ? ", " : "", j + 1, pot[n + j]);
        AFF("\n");
    }
    free(connu);
    free(file);
    liberer_adjacence(&a);
}

void calculer_tables_couts(const Probleme *pb, const int64_t *pot, int64_t *couts_pot,
                           int64_t *couts_marg) {
    int n = pb->n, m = pb->m;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < m; j++) {
            couts_pot[i * m + j] = pot[i] - pot[n + j];
            couts_marg[i * m + j] = pb->couts[i * m + j] - couts_pot[i * m + j];
        }
}

/*
 * Déroule la méthode du marche-pied avec potentiels jusqu'à ce que tous
 * les coûts marginaux soient positifs ou nuls.
 */
int64_t resoudre_marche_pied(const Probleme *pb, Proposition *p, int afficher, int max_iter,
                             int *nb_iter) {
    int n = pb->n, m = pb->m, N = n + m;
    unsigned char *exclues = allouer_zero((size_t)n * m, 1);
    int *comp = allouer(sizeof(int) * N);
    Arete *cycle = allouer(sizeof(Arete) * N);
    Arete *ajoutees = allouer(sizeof(Arete) * N);
    int64_t *pot = allouer(sizeof(int64_t) * N);
    int64_t *couts_pot = allouer(sizeof(int64_t) * (size_t)n * m);
    int64_t *couts_marg = allouer(sizeof(int64_t) * (size_t)n * m);

    int iteration = 1;
    while (iteration <= max_iter) {
        if (afficher) {
            AFF("\n============================================================\n");
            AFF("ITERATION %d\n", iteration);
            AFF("============================================================\n");
            afficher_proposition(pb, p, NULL);
            AFF("  Cout total actuel = %" PRId64 "\n", calculer_cout_total(pb, p));
        }

        /* 1. Test de dégénérescence puis transformation de la proposition en arbre */
        int nb_aretes = compter_aretes(p->base, n, m);
        int nb_comp = trouver_composantes(p->base, n, m, comp, 0);
        int degeneree = (nb_aretes != N - 1) || (nb_comp > 1);
        if (!degeneree && detecter_cycle(p->base, n, m, cycle, 0) > 0) degeneree = 1;
        if (afficher) {
            if (degeneree)
                AFF("  Proposition degeneree (%d aretes pour %d attendues dans un arbre).\n",
                    nb_aretes, N - 1);
            else
                AFF("  Proposition non degeneree (arbre couvrant valide).\n");
        }

        /* On élimine d'abord les éventuels cycles (de manière répétée) */
        for (;;) {
            int k = detecter_cycle(p->base, n, m, cycle, afficher);
            if (k == 0) break;
            maximiser_sur_cycle(pb, p, cycle, k, 1, -1, -1, afficher);
        }

        /* Ensuite on répare la non-connexité si besoin */
        int nb_ajoutees = 0;
        nb_comp = trouver_composantes(p->base, n, m, comp, afficher);
        if (nb_comp > 1) nb_ajoutees = reparer_connexite(pb, p->base, exclues, ajoutees, afficher);

        /* 2. Potentiels et tables de coûts */
        calculer_potentiels(pb, p->base, pot, afficher);
        calculer_tables_couts(pb, pot, couts_pot, couts_marg);
        if (afficher) {
            afficher_couts_potentiels(couts_pot, n, m);
            afficher_couts_marginaux(couts_marg, n, m);
        }

        /* 3. Meilleure arête améliorante : coût marginal le plus négatif */
        int64_t meilleur = 0;
        int i_in = -1, j_in = -1;
        for (int i = 0; i < n; i++)
            for (int j = 0; j < m; j++)
                if (!p->base[i * m + j] && couts_marg[i * m + j] < meilleur) {
                    meilleur = couts_marg[i * m + j];
                    i_in = i;
                    j_in = j;
                }

        if (i_in < 0) {
            if (afficher) AFF("\n  Tous les couts marginaux sont >= 0 : PROPOSITION OPTIMALE !\n");
            break;
        }
        if (afficher)
            AFF("\n  Meilleure arete ameliorante : (P%d, C%d) avec cout marginal = %" PRId64 "\n",
                i_in + 1, j_in + 1, meilleur);

        /* 4. Ajout de l'arête, détection du cycle et maximisation */
        p->base[i_in * m + j_in] = 1;
        int k = detecter_cycle(p->base, n, m, cycle, afficher);
        int64_t delta = maximiser_sur_cycle(pb, p, cycle, k, 1, i_in, j_in, afficher);

        /* 5. Cas particulier delta = 0 : on garde l'arête améliorante et on retire
         *    les arêtes de connexité ajoutées à cette itération. */
        if (delta == 0) {
            if (nb_ajoutees > 0) {
                if (afficher)
                    AFF("  [Cas particulier delta = 0] Conservation de l'arete ameliorante "
                        "et retrait des aretes de connexite ajoutees a cette iteration.\n");
                for (int t = 0; t < nb_ajoutees; t++) {
                    int a_i = ajoutees[t].i, a_j = ajoutees[t].j;
                    if ((a_i != i_in || a_j != j_in) && p->base[a_i * m + a_j]) {
                        p->base[a_i * m + a_j] = 0;
                        exclues[a_i * m + a_j] = 1;
                    }
                }
            }
        } else {
            memset(exclues, 0, (size_t)n * m);
        }
        iteration++;
    }

    int64_t cout_final = calculer_cout_total(pb, p);
    if (afficher) {
        AFF("\n============================================================\n");
        AFF("RESULTAT FINAL OPTIMAL\n");
        AFF("============================================================\n");
        afficher_proposition(pb, p, "Proposition de transport optimale");
        AFF("  Cout minimal de transport = %" PRId64 "\n", cout_final);
    }
    if (nb_iter) *nb_iter = iteration;

    free(exclues);
    free(comp);
    free(cycle);
    free(ajoutees);
    free(pot);
    free(couts_pot);
    free(couts_marg);
    return cout_final;
}
