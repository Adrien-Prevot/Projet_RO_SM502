/*
 * Gestion du graphe biparti (parcours en largeur / BFS) :
 *   - Détection de cycle et reconstruction du cycle
 *   - Maximisation du transport sur un cycle
 *   - Test de connexité et affichage des sous-graphes
 *   - Ajout d'arêtes de coûts croissants si le graphe n'est pas connexe
 */
#include "graphe_parcours.h"

#include <string.h>

/* Nom lisible d'un sommet : P1..Pn pour les fournisseurs, C1..Cm pour les clients. */
void nom_sommet(int u, int n, char *dest, size_t taille) {
    if (u < n)
        snprintf(dest, taille, "P%d", u + 1);
    else
        snprintf(dest, taille, "C%d", u - n + 1);
}

/* Liste des voisins de chaque sommet à partir de la matrice 'base'. */
Adjacence construire_adjacence(const unsigned char *base, int n, int m) {
    Adjacence a;
    int N = n + m;
    a.nb_sommets = N;
    a.deg = allouer_zero((size_t)N, sizeof(int));
    a.voisins = allouer(sizeof(int) * (size_t)N * N);
    for (int i = 0; i < n; i++)
        for (int j = 0; j < m; j++)
            if (base[i * m + j]) {
                a.voisins[i * N + a.deg[i]++] = n + j;
                a.voisins[(n + j) * N + a.deg[n + j]++] = i;
            }
    return a;
}

void liberer_adjacence(Adjacence *a) {
    free(a->deg);
    free(a->voisins);
}

/* Nombre total d'arêtes dans la base. */
int compter_aretes(const unsigned char *base, int n, int m) {
    int total = 0;
    for (int x = 0; x < n * m; x++) total += base[x] != 0;
    return total;
}

/* Transforme deux sommets (u, v) en arête (indice fournisseur, indice client). */
static Arete vers_arete(int u, int v, int n) {
    Arete e;
    if (u < n) {
        e.i = u;
        e.j = v - n;
    } else {
        e.i = v;
        e.j = u - n;
    }
    return e;
}

/*
 * Vérifie si le graphe contient un cycle grâce à un parcours en largeur :
 * en découvrant les sommets, si on retombe sur un sommet déjà visité qui n'est
 * pas le parent du sommet courant, il existe un cycle. On le reconstruit en
 * remontant les parents des deux sommets jusqu'à leur ancêtre commun.
 */
int detecter_cycle(const unsigned char *base, int n, int m, Arete *cycle, int afficher) {
    int N = n + m;
    Adjacence a = construire_adjacence(base, n, m);
    int *visite = allouer_zero((size_t)N, sizeof(int));
    int *parent = allouer(sizeof(int) * N);
    int *file = allouer(sizeof(int) * N);
    int *chemin_u = allouer(sizeof(int) * N), *chemin_v = allouer(sizeof(int) * N);
    int *sommets = allouer(sizeof(int) * N);
    int longueur = 0;
    for (int s = 0; s < N; s++) parent[s] = -1;

    for (int depart = 0; depart < N && !longueur; depart++) {
        if (visite[depart]) continue;
        int tete = 0, queue = 0;
        file[queue++] = depart;
        visite[depart] = 1;
        while (tete < queue && !longueur) {
            int u = file[tete++];
            for (int k = 0; k < a.deg[u]; k++) {
                int v = a.voisins[u * N + k];
                if (!visite[v]) {
                    visite[v] = 1;
                    parent[v] = u;
                    file[queue++] = v;
                } else if (v != parent[u]) {
                    /* Reconstruction : chemins de u et v jusqu'à la racine */
                    int lu = 0, lv = 0;
                    for (int c = u; c != -1; c = parent[c]) chemin_u[lu++] = c;
                    for (int c = v; c != -1; c = parent[c]) chemin_v[lv++] = c;
                    int idx_v = 0, idx_u = -1;
                    for (; idx_v < lv; idx_v++) {
                        for (int t = 0; t < lu; t++)
                            if (chemin_u[t] == chemin_v[idx_v]) {
                                idx_u = t;
                                break;
                            }
                        if (idx_u >= 0) break;
                    }
                    int k_s = 0;
                    for (int t = 0; t <= idx_u; t++) sommets[k_s++] = chemin_u[t];
                    for (int t = idx_v - 1; t >= 0; t--) sommets[k_s++] = chemin_v[t];
                    for (int t = 0; t < k_s; t++)
                        cycle[t] = vers_arete(sommets[t], sommets[(t + 1) % k_s], n);
                    longueur = k_s;
                    if (afficher) {
                        char nom[16];
                        AFF("  Cycle detecte : ");
                        for (int t = 0; t <= k_s; t++) {
                            nom_sommet(sommets[t % k_s], n, nom, sizeof nom);
                            AFF("%s%s", t ? " -> " : "", nom);
                        }
                        AFF("\n");
                    }
                    break;
                }
            }
        }
    }
    free(visite);
    free(parent);
    free(file);
    free(chemin_u);
    free(chemin_v);
    free(sommets);
    liberer_adjacence(&a);
    return longueur;
}

/*
 * Alterne +delta et -delta sur le cycle, calcule le delta maximal,
 * met à jour les quantités et retire de la base les arêtes qui tombent à 0.
 * Le cycle commence par l'arête de départ (arête améliorante) si elle est donnée ;
 * sinon, on met en (+) les arêtes dont la somme des coûts est la plus faible.
 */
int64_t maximiser_sur_cycle(const Probleme *pb, Proposition *p, const Arete *cycle_in, int k,
                            int utiliser_couts, int depart_i, int depart_j, int afficher) {
    int m = pb->m;
    Arete *cycle = allouer(sizeof(Arete) * k);
    int pos = -1;
    for (int t = 0; t < k && depart_i >= 0; t++)
        if (cycle_in[t].i == depart_i && cycle_in[t].j == depart_j) pos = t;
    int decalage = 0;
    if (pos >= 0) {
        decalage = pos;
    } else if (utiliser_couts) {
        int64_t pairs = 0, impairs = 0;
        for (int t = 0; t < k; t++) {
            int64_t c = pb->couts[cycle_in[t].i * m + cycle_in[t].j];
            if (t % 2 == 0)
                pairs += c;
            else
                impairs += c;
        }
        if (pairs > impairs) decalage = 1;
    }
    for (int t = 0; t < k; t++) cycle[t] = cycle_in[(t + decalage) % k];

    int64_t delta = INT64_MAX;
    for (int t = 1; t < k; t += 2) {
        int64_t q = p->quantites[cycle[t].i * m + cycle[t].j];
        if (q < delta) delta = q;
    }

    if (afficher) {
        AFF("  Maximisation sur le cycle :\n");
        for (int t = 0; t < k; t++) {
            int64_t q = p->quantites[cycle[t].i * m + cycle[t].j];
            if (t % 2 == 0)
                AFF("    (+) (P%d, C%d) : %" PRId64 " + delta\n", cycle[t].i + 1, cycle[t].j + 1, q);
            else
                AFF("    (-) (P%d, C%d) : %" PRId64 " - delta >= 0  (max %" PRId64 ")\n",
                    cycle[t].i + 1, cycle[t].j + 1, q, q);
        }
        AFF("  => Quantite deplacee delta = %" PRId64 "\n", delta);
    }

    for (int t = 0; t < k; t++) {
        int x = cycle[t].i * m + cycle[t].j;
        p->quantites[x] += (t % 2 == 0) ? delta : -delta;
    }

    int nb_supp = 0;
    for (int t = 1; t < k; t += 2) {
        int x = cycle[t].i * m + cycle[t].j;
        if (p->quantites[x] == 0 && p->base[x]) {
            p->base[x] = 0;
            if (afficher) {
                AFF(nb_supp ? ", " : "  => Arete(s) supprimee(s) de la base : ");
                AFF("(P%d, C%d)", cycle[t].i + 1, cycle[t].j + 1);
            }
            nb_supp++;
        }
    }
    if (afficher) AFF(nb_supp ? "\n" : "  => Aucune arete supprimee.\n");
    free(cycle);
    return delta;
}

/*
 * Teste si le graphe est connexe via un parcours en largeur.
 * Remplit comp[] et retourne le nombre de composantes connexes (sous-graphes).
 */
int trouver_composantes(const unsigned char *base, int n, int m, int *comp, int afficher) {
    int N = n + m;
    Adjacence a = construire_adjacence(base, n, m);
    int *file = allouer(sizeof(int) * N);
    for (int s = 0; s < N; s++) comp[s] = -1;
    int nb = 0;
    for (int depart = 0; depart < N; depart++) {
        if (comp[depart] >= 0) continue;
        int tete = 0, queue = 0;
        file[queue++] = depart;
        comp[depart] = nb;
        while (tete < queue) {
            int u = file[tete++];
            for (int k = 0; k < a.deg[u]; k++) {
                int v = a.voisins[u * N + k];
                if (comp[v] < 0) {
                    comp[v] = nb;
                    file[queue++] = v;
                }
            }
        }
        nb++;
    }

    if (afficher && nb > 1) {
        char nom[16];
        AFF("  Graphe non connexe (%d sous-graphes connexes) :\n", nb);
        for (int c = 0; c < nb; c++) {
            AFF("    Sous-graphe %d : sommets [", c + 1);
            int premier = 1;
            for (int s = 0; s < N; s++)
                if (comp[s] == c) {
                    nom_sommet(s, n, nom, sizeof nom);
                    AFF("%s%s", premier ? "" : ", ", nom);
                    premier = 0;
                }
            AFF("] | aretes [");
            premier = 1;
            for (int u = 0; u < n; u++) {
                if (comp[u] != c) continue;
                for (int k = 0; k < a.deg[u]; k++) {
                    int v = a.voisins[u * N + k];
                    AFF("%s(P%d, C%d)", premier ? "" : ", ", u + 1, v - n + 1);
                    premier = 0;
                }
            }
            AFF("%s]\n", premier ? "aucune arete" : "");
        }
    }
    free(file);
    liberer_adjacence(&a);
    return nb;
}

/* Tri des arêtes candidates par (coût, i, j) croissants. */
static const Probleme *g_pb_tri;
static int comparer_aretes(const void *x, const void *y) {
    const Arete *a = x, *b = y;
    int m = g_pb_tri->m;
    int64_t ca = g_pb_tri->couts[a->i * m + a->j], cb = g_pb_tri->couts[b->i * m + b->j];
    if (ca != cb) return ca < cb ? -1 : 1;
    if (a->i != b->i) return a->i - b->i;
    return a->j - b->j;
}

/* Ajoute, dans l'ordre de 'liste', les arêtes qui relient deux composantes différentes. */
static void relier(const Probleme *pb, unsigned char *base, const Arete *liste, int nb_liste,
                   int *num_comp, int *nb_comp, Arete *ajoutees, int *nb_ajoutees, int afficher) {
    int n = pb->n, m = pb->m;
    for (int t = 0; t < nb_liste && *nb_comp > 1; t++) {
        int i = liste[t].i, j = liste[t].j;
        int c1 = num_comp[i], c2 = num_comp[n + j];
        if (c1 == c2) continue;
        base[i * m + j] = 1;
        ajoutees[(*nb_ajoutees)++] = liste[t];
        for (int s = 0; s < n + m; s++)
            if (num_comp[s] == c2) num_comp[s] = c1;
        (*nb_comp)--;
        if (afficher)
            AFF("  + Ajout d'arete fictive (flux 0) : (P%d, C%d) [cout=%" PRId64 "]\n", i + 1, j + 1,
                pb->couts[i * m + j]);
    }
}

/*
 * Complète un graphe non connexe en ajoutant des arêtes à flux nul
 * par ordre croissant de coût unitaire, jusqu'à obtenir un arbre.
 * Les arêtes 'exclues' (cas delta = 0) ne sont utilisées qu'en dernier recours.
 */
int reparer_connexite(const Probleme *pb, unsigned char *base, const unsigned char *exclues,
                      Arete *ajoutees, int afficher) {
    int n = pb->n, m = pb->m;
    int *num_comp = allouer(sizeof(int) * (n + m));
    int nb_comp = trouver_composantes(base, n, m, num_comp, 0);
    int nb_ajoutees = 0;
    if (nb_comp <= 1) {
        free(num_comp);
        return 0;
    }

    Arete *liste = allouer(sizeof(Arete) * (size_t)n * m);
    int nb = 0, il_y_a_exclues = 0;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < m; j++) {
            if (exclues && exclues[i * m + j]) il_y_a_exclues = 1;
            if (!base[i * m + j] && !(exclues && exclues[i * m + j])) liste[nb++] = (Arete){i, j};
        }
    g_pb_tri = pb;
    qsort(liste, (size_t)nb, sizeof(Arete), comparer_aretes);
    relier(pb, base, liste, nb, num_comp, &nb_comp, ajoutees, &nb_ajoutees, afficher);

    /* Repli : si les exclusions empêchent de tout relier, on les autorise à nouveau. */
    if (nb_comp > 1 && il_y_a_exclues) {
        nb = 0;
        for (int i = 0; i < n; i++)
            for (int j = 0; j < m; j++)
                if (!base[i * m + j]) liste[nb++] = (Arete){i, j};
        qsort(liste, (size_t)nb, sizeof(Arete), comparer_aretes);
        relier(pb, base, liste, nb, num_comp, &nb_comp, ajoutees, &nb_ajoutees, afficher);
    }
    free(liste);
    free(num_comp);
    return nb_ajoutees;
}
