/*
 * etude_complexite.c
 * ------------------
 * Étude expérimentale de la complexité (§ 3.3 du sujet SM502) en C + OpenMP.
 * Version sécurisée contre les coupures : double écriture CSV + run.log
 * avec flush + synchronisation disque physique (_commit / fsync) à chaque essai.
 */

#include <inttypes.h>
#include <limits.h>
#include <omp.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#define GETCWD _getcwd
#define SYNC_FILE(fp) do { if (fp) { fflush(fp); _commit(_fileno(fp)); } } while (0)
#else
#include <unistd.h>
#define GETCWD getcwd
#define SYNC_FILE(fp) do { if (fp) { fflush(fp); fsync(fileno(fp)); } } while (0)
#endif

#define COUT_MAX 100
#define ANTI_BOUCLE_SEUIL 64

/* ------------------------------------------------------------------------ */
/* Journalisation double (console + fichier log synchronisé sur disque)     */
/* ------------------------------------------------------------------------ */

static FILE *g_log = NULL;

static void log_msg(const char *fmt, ...) {
    time_t maintenant = time(NULL);
    struct tm tm_info;
#ifdef _WIN32
    localtime_s(&tm_info, &maintenant);
#else
    localtime_r(&maintenant, &tm_info);
#endif
    char horodatage[16];
    strftime(horodatage, sizeof(horodatage), "%H:%M:%S", &tm_info);

    va_list args1, args2;
    va_start(args1, fmt);
    va_copy(args2, args1);

    printf("[%s] ", horodatage);
    vprintf(fmt, args1);
    fflush(stdout);

    if (g_log) {
        fprintf(g_log, "[%s] ", horodatage);
        vfprintf(g_log, fmt, args2);
        SYNC_FILE(g_log);
    }

    va_end(args2);
    va_end(args1);
}

/* ------------------------------------------------------------------------ */
/* Générateur pseudo-aléatoire xoshiro256** (état local, thread-safe)        */
/* ------------------------------------------------------------------------ */

typedef struct {
    uint64_t s[4];
} Rng;

static uint64_t splitmix64(uint64_t *x) {
    uint64_t z = (*x += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

static inline uint64_t rotl(uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }

static inline uint64_t rng_suivant(Rng *r) {
    uint64_t *s = r->s;
    uint64_t res = rotl(s[1] * 5, 7) * 9;
    uint64_t t = s[1] << 17;
    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = rotl(s[3], 45);
    return res;
}

static void rng_init(Rng *r, uint64_t graine, uint64_t n, uint64_t k) {
    uint64_t x = graine ^ (n * 0xD1B54A32D192ED03ULL) ^ (k * 0x8CB92BA72F3D8DD7ULL);
    for (int i = 0; i < 4; i++) r->s[i] = splitmix64(&x);
}

static inline int rng_1_100(Rng *r) {
    return (int)(((rng_suivant(r) >> 32) * (uint64_t)COUT_MAX) >> 32) + 1;
}

/* ------------------------------------------------------------------------ */
/* Structures                                                                 */
/* ------------------------------------------------------------------------ */

typedef struct {
    int nb;
    int32_t *ei, *ej;
    int64_t *flux;
} Proposition;

typedef struct {
    int n, N;
    Proposition prop;
    int32_t *deg_debut;
    int32_t *adj_arete;
    int32_t *file, *parent, *arete_parent, *profondeur;
    int32_t *pot;
    int32_t *cote_a, *cote_b;
    int32_t *uf;
    int64_t *prov, *cmd;
    uint8_t *ligne_act, *col_act;
    uint16_t *cnt_l, *cnt_c;
    uint8_t *m1_l, *m2_l, *m1_c, *m2_c;
} Travail;

static void *xmalloc(size_t taille) {
    void *p = malloc(taille ? taille : 1);
    if (!p) {
        fprintf(stderr, "Erreur : allocation de %zu octets impossible.\n", taille);
        exit(EXIT_FAILURE);
    }
    return p;
}

static void *xcalloc(size_t nb, size_t taille) {
    void *p = calloc(nb ? nb : 1, taille ? taille : 1);
    if (!p) {
        fprintf(stderr, "Erreur : allocation de %zu octets impossible.\n", nb * taille);
        exit(EXIT_FAILURE);
    }
    return p;
}

static void travail_init(Travail *w, int n) {
    int N = 2 * n, E = 2 * n - 1;
    w->n = n;
    w->N = N;
    w->prop.ei = xmalloc(sizeof(int32_t) * E);
    w->prop.ej = xmalloc(sizeof(int32_t) * E);
    w->prop.flux = xmalloc(sizeof(int64_t) * E);
    w->prop.nb = 0;
    w->deg_debut = xmalloc(sizeof(int32_t) * (N + 1));
    w->adj_arete = xmalloc(sizeof(int32_t) * 2 * E);
    w->file = xmalloc(sizeof(int32_t) * N);
    w->parent = xmalloc(sizeof(int32_t) * N);
    w->arete_parent = xmalloc(sizeof(int32_t) * N);
    w->profondeur = xmalloc(sizeof(int32_t) * N);
    w->pot = xmalloc(sizeof(int32_t) * N);
    w->cote_a = xmalloc(sizeof(int32_t) * N);
    w->cote_b = xmalloc(sizeof(int32_t) * N);
    w->uf = xmalloc(sizeof(int32_t) * N);
    w->prov = xmalloc(sizeof(int64_t) * n);
    w->cmd = xmalloc(sizeof(int64_t) * n);
    w->ligne_act = xmalloc(n);
    w->col_act = xmalloc(n);
    w->cnt_l = xmalloc(sizeof(uint16_t) * (size_t)n * (COUT_MAX + 1));
    w->cnt_c = xmalloc(sizeof(uint16_t) * (size_t)n * (COUT_MAX + 1));
    w->m1_l = xmalloc(n);
    w->m2_l = xmalloc(n);
    w->m1_c = xmalloc(n);
    w->m2_c = xmalloc(n);
}

static void travail_liberer(Travail *w) {
    free(w->prop.ei);
    free(w->prop.ej);
    free(w->prop.flux);
    free(w->deg_debut);
    free(w->adj_arete);
    free(w->file);
    free(w->parent);
    free(w->arete_parent);
    free(w->profondeur);
    free(w->pot);
    free(w->cote_a);
    free(w->cote_b);
    free(w->uf);
    free(w->prov);
    free(w->cmd);
    free(w->ligne_act);
    free(w->col_act);
    free(w->cnt_l);
    free(w->cnt_c);
    free(w->m1_l);
    free(w->m2_l);
    free(w->m1_c);
    free(w->m2_c);
}

static Proposition prop_creer(int n) {
    Proposition p;
    int E = 2 * n - 1;
    p.nb = 0;
    p.ei = xmalloc(sizeof(int32_t) * E);
    p.ej = xmalloc(sizeof(int32_t) * E);
    p.flux = xmalloc(sizeof(int64_t) * E);
    return p;
}

static void prop_liberer(Proposition *p) {
    free(p->ei);
    free(p->ej);
    free(p->flux);
}

static void prop_copier(Proposition *dst, const Proposition *src) {
    dst->nb = src->nb;
    memcpy(dst->ei, src->ei, sizeof(int32_t) * src->nb);
    memcpy(dst->ej, src->ej, sizeof(int32_t) * src->nb);
    memcpy(dst->flux, src->flux, sizeof(int64_t) * src->nb);
}

static inline void prop_ajouter(Proposition *p, int i, int j, int64_t q) {
    p->ei[p->nb] = i;
    p->ej[p->nb] = j;
    p->flux[p->nb] = q;
    p->nb++;
}

/* ------------------------------------------------------------------------ */
/* Génération aléatoire (§ 3.3.1)                                           */
/* ------------------------------------------------------------------------ */

static void generer_probleme(int n, Rng *r, uint8_t *couts, int64_t *P, int64_t *C) {
    size_t nn = (size_t)n * n;
    for (size_t x = 0; x < nn; x++) couts[x] = (uint8_t)rng_1_100(r);
    memset(C, 0, sizeof(int64_t) * n);
    for (int i = 0; i < n; i++) {
        int64_t s = 0;
        for (int j = 0; j < n; j++) {
            int t = rng_1_100(r);
            s += t;
            C[j] += t;
        }
        P[i] = s;
    }
}

/* ------------------------------------------------------------------------ */
/* Nord-Ouest : O(n)                                                          */
/* ------------------------------------------------------------------------ */

static void nord_ouest(int n, const int64_t *P, const int64_t *C, Travail *w, Proposition *res) {
    int64_t *prov = w->prov, *cmd = w->cmd;
    memcpy(prov, P, sizeof(int64_t) * n);
    memcpy(cmd, C, sizeof(int64_t) * n);
    res->nb = 0;
    int i = 0, j = 0;
    while (i < n && j < n) {
        int64_t q = prov[i] < cmd[j] ? prov[i] : cmd[j];
        prop_ajouter(res, i, j, q);
        prov[i] -= q;
        cmd[j] -= q;
        if (prov[i] == 0 && cmd[j] == 0) {
            i++;
            j++;
        } else if (prov[i] == 0) {
            i++;
        } else {
            j++;
        }
    }
}

/* ------------------------------------------------------------------------ */
/* Balas-Hammer : O(n^2)                                                      */
/* ------------------------------------------------------------------------ */

static inline void deux_min(const uint16_t *cnt, uint8_t *m1, uint8_t *m2) {
    int a = *m1;
    while (a <= COUT_MAX && cnt[a] == 0) a++;
    int b;
    if (a <= COUT_MAX && cnt[a] >= 2) {
        b = a;
    } else {
        b = (*m2 > a) ? *m2 : a + 1;
        while (b <= COUT_MAX && cnt[b] == 0) b++;
    }
    *m1 = (uint8_t)a;
    *m2 = (uint8_t)(b > COUT_MAX ? COUT_MAX + 1 : b);
}

static void balas_hammer(int n, const uint8_t *couts, const int64_t *P, const int64_t *C,
                         Travail *w, Proposition *res) {
    const int K = COUT_MAX + 1;
    res->nb = 0;
    if (n <= 0) return;
    int64_t *prov = w->prov, *cmd = w->cmd;
    uint8_t *la = w->ligne_act, *ca = w->col_act;
    uint16_t *cl = w->cnt_l, *cc = w->cnt_c;
    memcpy(prov, P, sizeof(int64_t) * n);
    memcpy(cmd, C, sizeof(int64_t) * n);
    memset(la, 1, (size_t)n);
    memset(ca, 1, (size_t)n);
    memset(cl, 0, sizeof(uint16_t) * (size_t)n * K);
    memset(cc, 0, sizeof(uint16_t) * (size_t)n * K);
    for (int i = 0; i < n; i++) {
        const uint8_t *ligne = couts + (size_t)i * n;
        uint16_t *hl = cl + (size_t)i * K;
        for (int j = 0; j < n; j++) {
            hl[ligne[j]]++;
            cc[(size_t)j * K + ligne[j]]++;
        }
    }
    for (int x = 0; x < n; x++) {
        w->m1_l[x] = w->m2_l[x] = 1;
        w->m1_c[x] = w->m2_c[x] = 1;
    }
    int nb_l = n, nb_c = n;
    res->nb = 0;

    while (nb_l > 0 && nb_c > 0) {
        int meilleur_pen = -1, meilleur_cmin = INT_MAX, est_ligne = 1, idx = -1;
        for (int i = 0; i < n; i++) {
            if (!la[i]) continue;
            deux_min(cl + (size_t)i * K, &w->m1_l[i], &w->m2_l[i]);
            int a = w->m1_l[i], b = w->m2_l[i];
            int pen = (b > COUT_MAX) ? a : b - a;
            if (pen > meilleur_pen || (pen == meilleur_pen && a < meilleur_cmin)) {
                meilleur_pen = pen;
                meilleur_cmin = a;
                est_ligne = 1;
                idx = i;
            }
        }
        for (int j = 0; j < n; j++) {
            if (!ca[j]) continue;
            deux_min(cc + (size_t)j * K, &w->m1_c[j], &w->m2_c[j]);
            int a = w->m1_c[j], b = w->m2_c[j];
            int pen = (b > COUT_MAX) ? a : b - a;
            if (pen > meilleur_pen || (pen == meilleur_pen && a < meilleur_cmin)) {
                meilleur_pen = pen;
                meilleur_cmin = a;
                est_ligne = 0;
                idx = j;
            }
        }

        int is = -1, js = -1;
        if (est_ligne) {
            is = idx;
            const uint8_t *ligne = couts + (size_t)is * n;
            for (int j = 0; j < n; j++)
                if (ca[j] && ligne[j] == meilleur_cmin) { js = j; break; }
        } else {
            js = idx;
            for (int i = 0; i < n; i++)
                if (la[i] && couts[(size_t)i * n + js] == meilleur_cmin) { is = i; break; }
        }

        int64_t q = prov[is] < cmd[js] ? prov[is] : cmd[js];
        prop_ajouter(res, is, js, q);
        prov[is] -= q;
        cmd[js] -= q;
        if (prov[is] == 0) {
            la[is] = 0;
            nb_l--;
            const uint8_t *ligne = couts + (size_t)is * n;
            for (int j = 0; j < n; j++) cc[(size_t)j * K + ligne[j]]--;
        }
        if (cmd[js] == 0) {
            ca[js] = 0;
            nb_c--;
            for (int i = 0; i < n; i++) cl[(size_t)i * K + couts[(size_t)i * n + js]]--;
        }
    }
}

/* ------------------------------------------------------------------------ */
/* Marche-pied avec potentiels                                                */
/* ------------------------------------------------------------------------ */

static int uf_racine(int32_t *uf, int x) {
    while (uf[x] != x) {
        uf[x] = uf[uf[x]];
        x = uf[x];
    }
    return x;
}

static int completer_arbre(int n, const uint8_t *couts, Travail *w) {
    int N = 2 * n;
    Proposition *p = &w->prop;
    for (int x = 0; x < N; x++) w->uf[x] = x;
    int nb_comp = N;
    for (int e = 0; e < p->nb; e++) {
        int a = uf_racine(w->uf, p->ei[e]), b = uf_racine(w->uf, n + p->ej[e]);
        if (a == b) return -1;
        w->uf[b] = a;
        nb_comp--;
    }
    for (int c = 1; c <= COUT_MAX && nb_comp > 1; c++) {
        for (int i = 0; i < n && nb_comp > 1; i++) {
            const uint8_t *ligne = couts + (size_t)i * n;
            for (int j = 0; j < n; j++) {
                if (ligne[j] != c) continue;
                int a = uf_racine(w->uf, i), b = uf_racine(w->uf, n + j);
                if (a != b) {
                    w->uf[b] = a;
                    prop_ajouter(p, i, j, 0);
                    if (--nb_comp == 1) break;
                }
            }
        }
    }
    return nb_comp == 1 ? 0 : -1;
}

static void calculer_potentiels(int n, const uint8_t *couts, Travail *w) {
    int N = 2 * n;
    Proposition *p = &w->prop;
    int32_t *deb = w->deg_debut, *adj = w->adj_arete;

    memset(deb, 0, sizeof(int32_t) * (N + 1));
    for (int e = 0; e < p->nb; e++) {
        deb[p->ei[e] + 1]++;
        deb[n + p->ej[e] + 1]++;
    }
    for (int x = 0; x < N; x++) deb[x + 1] += deb[x];
    int32_t *cur = w->profondeur;
    memcpy(cur, deb, sizeof(int32_t) * N);
    for (int e = 0; e < p->nb; e++) {
        adj[cur[p->ei[e]]++] = e;
        adj[cur[n + p->ej[e]]++] = e;
    }

    for (int x = 0; x < N; x++) w->parent[x] = -2;
    int tete = 0, queue = 0;
    w->file[queue++] = 0;
    w->parent[0] = -1;
    w->arete_parent[0] = -1;
    w->profondeur[0] = 0;
    w->pot[0] = 0;
    while (tete < queue) {
        int u = w->file[tete++];
        for (int k = deb[u]; k < deb[u + 1]; k++) {
            int e = adj[k];
            int i = p->ei[e], j = p->ej[e];
            int v = (u < n) ? n + j : i;
            if (w->parent[v] != -2) continue;
            w->parent[v] = u;
            w->arete_parent[v] = e;
            w->profondeur[v] = w->profondeur[u] + 1;
            int c = couts[(size_t)i * n + j];
            w->pot[v] = (u < n) ? w->pot[u] - c : w->pot[u] + c;
            w->file[queue++] = v;
        }
    }
}

static int64_t chercher_ameliorante(int n, const uint8_t *couts, const Travail *w, int bland,
                                    int *i_out, int *j_out) {
    const int32_t *Ep = w->pot, *Ec = w->pot + n;
    int32_t meilleur = 0;
    int bi = -1;
    for (int i = 0; i < n; i++) {
        const uint8_t *ligne = couts + (size_t)i * n;
        int32_t mn = INT32_MAX;
        for (int j = 0; j < n; j++) {
            int32_t v = (int32_t)ligne[j] + Ec[j];
            mn = v < mn ? v : mn;
        }
        int32_t d = mn - Ep[i];
        if (d < meilleur) {
            meilleur = d;
            bi = i;
            if (bland) break;
        }
    }
    if (bi < 0) return 0;
    const uint8_t *ligne = couts + (size_t)bi * n;
    int bj = -1;
    for (int j = 0; j < n; j++) {
        int32_t d = (int32_t)ligne[j] + Ec[j] - Ep[bi];
        if (bland ? d < 0 : d == meilleur) { bj = j; meilleur = d; break; }
    }
    *i_out = bi;
    *j_out = bj;
    return meilleur;
}

static int marche_pied(int n, const uint8_t *couts, const Proposition *init, Travail *w,
                       int64_t max_iter, int64_t *cout_final, int64_t *nb_iter) {
    Proposition *p = &w->prop;
    prop_copier(p, init);
    int statut = -1;
    int64_t it = 0;

    if (completer_arbre(n, couts, w) != 0) goto fin;

    int degenerees = 0;
    for (it = 0; it < max_iter; it++) {
        calculer_potentiels(n, couts, w);

        int bland = degenerees >= ANTI_BOUCLE_SEUIL;
        int i0 = -1, j0 = -1;
        if (chercher_ameliorante(n, couts, w, bland, &i0, &j0) >= 0) {
            statut = 0;
            break;
        }

        int a = i0, b = n + j0, na = 0, nb = 0;
        while (w->profondeur[a] > w->profondeur[b]) { w->cote_a[na++] = w->arete_parent[a]; a = w->parent[a]; }
        while (w->profondeur[b] > w->profondeur[a]) { w->cote_b[nb++] = w->arete_parent[b]; b = w->parent[b]; }
        while (a != b) {
            w->cote_a[na++] = w->arete_parent[a]; a = w->parent[a];
            w->cote_b[nb++] = w->arete_parent[b]; b = w->parent[b];
        }

        int64_t delta = INT64_MAX;
        int sortante = -1;
        int64_t cle_sortante = INT64_MAX;
        for (int s = 0; s < 2; s++) {
            const int32_t *cote = s ? w->cote_b : w->cote_a;
            int len = s ? nb : na;
            for (int k = 0; k < len; k += 2) {
                int e = cote[k];
                int64_t f = p->flux[e];
                int64_t cle = (int64_t)p->ei[e] * n + p->ej[e];
                if (f < delta || (f == delta && bland && cle < cle_sortante)) {
                    delta = f;
                    sortante = e;
                    cle_sortante = cle;
                }
            }
        }
        for (int s = 0; s < 2; s++) {
            const int32_t *cote = s ? w->cote_b : w->cote_a;
            int len = s ? nb : na;
            for (int k = 0; k < len; k++) p->flux[cote[k]] += (k & 1) ? delta : -delta;
        }
        p->ei[sortante] = i0;
        p->ej[sortante] = j0;
        p->flux[sortante] = delta;

        degenerees = (delta == 0) ? degenerees + 1 : 0;
    }

fin:;
    int64_t total = 0;
    for (int e = 0; e < p->nb; e++) total += p->flux[e] * couts[(size_t)p->ei[e] * n + p->ej[e]];
    *cout_final = total;
    *nb_iter = it;
    return statut;
}

/* ------------------------------------------------------------------------ */
/* Programme principal                                                        */
/* ------------------------------------------------------------------------ */

typedef struct {
    int n, k;
    double theta_no, theta_bh, t_no, t_bh;
    int64_t cout_no, cout_bh, iter_no, iter_bh;
    int ok_no, ok_bh;
} Resultat;

static void un_essai(int n, int k, uint64_t graine, Resultat *r) {
    size_t nn = (size_t)n * n;
    uint8_t *couts = xmalloc(nn);
    int64_t *P = xmalloc(sizeof(int64_t) * n);
    int64_t *C = xmalloc(sizeof(int64_t) * n);
    Rng rng;
    rng_init(&rng, graine, (uint64_t)n, (uint64_t)k);
    generer_probleme(n, &rng, couts, P, C);

    Travail w;
    travail_init(&w, n);
    Proposition no = prop_creer(n), bh = prop_creer(n);
    int64_t max_iter = 1000 + 200LL * n * 10;

    double t0 = omp_get_wtime();
    nord_ouest(n, P, C, &w, &no);
    double t1 = omp_get_wtime();
    balas_hammer(n, couts, P, C, &w, &bh);
    double t2 = omp_get_wtime();
    r->ok_no = marche_pied(n, couts, &no, &w, max_iter, &r->cout_no, &r->iter_no) == 0;
    double t3 = omp_get_wtime();
    r->ok_bh = marche_pied(n, couts, &bh, &w, max_iter, &r->cout_bh, &r->iter_bh) == 0;
    double t4 = omp_get_wtime();

    r->n = n;
    r->k = k;
    r->theta_no = t1 - t0;
    r->theta_bh = t2 - t1;
    r->t_no = t3 - t2;
    r->t_bh = t4 - t3;

    prop_liberer(&no);
    prop_liberer(&bh);
    travail_liberer(&w);
    free(couts);
    free(P);
    free(C);
}

static void usage(const char *prog) {
    printf("Usage : %s [options]\n"
           "  --n LISTE       tailles a tester, ex. 10,40,100 (defaut 10,40,100,400,1000,4000,10000)\n"
           "  --n-max N       ne garder que les tailles <= N\n"
           "  --essais K      nombre de tirages par taille (defaut 100)\n"
           "  --threads T     nombre de threads OpenMP (defaut omp_get_max_threads())\n"
           "  --graine G      graine du generateur (defaut 42)\n"
           "  --sortie F      fichier CSV (defaut resultats_temps.csv)\n"
           "  --log L         fichier log d'execution (defaut run.log)\n"
           "  --reprendre     complete un CSV existant sans refaire les essais deja presents\n",
           prog);
}

#define MAX_TAILLES 64

int main(int argc, char **argv) {
    int tailles[MAX_TAILLES] = {10, 40, 100, 400, 1000, 4000, 10000};
    int nb_tailles = 7, n_max = INT_MAX, nb_essais = 100, nb_threads = omp_get_max_threads();
    uint64_t graine = 42;
    const char *sortie = "resultats_temps.csv";
    const char *fichier_log = "run.log";
    int reprendre = 0;

    for (int a = 1; a < argc; a++) {
        if (!strcmp(argv[a], "--n") && a + 1 < argc) {
            nb_tailles = 0;
            char *s = argv[++a];
            while (*s && nb_tailles < MAX_TAILLES) {
                tailles[nb_tailles++] = (int)strtol(s, &s, 10);
                if (*s == ',') s++;
            }
        } else if (!strcmp(argv[a], "--n-max") && a + 1 < argc) {
            n_max = atoi(argv[++a]);
        } else if (!strcmp(argv[a], "--essais") && a + 1 < argc) {
            nb_essais = atoi(argv[++a]);
        } else if (!strcmp(argv[a], "--threads") && a + 1 < argc) {
            nb_threads = atoi(argv[++a]);
        } else if (!strcmp(argv[a], "--graine") && a + 1 < argc) {
            graine = strtoull(argv[++a], NULL, 10);
        } else if (!strcmp(argv[a], "--sortie") && a + 1 < argc) {
            sortie = argv[++a];
        } else if (!strcmp(argv[a], "--log") && a + 1 < argc) {
            fichier_log = argv[++a];
        } else if (!strcmp(argv[a], "--reprendre")) {
            reprendre = 1;
        } else {
            usage(argv[0]);
            return strcmp(argv[a], "--help") && strcmp(argv[a], "-h") ? 1 : 0;
        }
    }
    if (nb_threads < 1) nb_threads = 1;
    if (nb_essais < 1) nb_essais = 1;
    omp_set_num_threads(nb_threads);

    g_log = fopen(fichier_log, reprendre ? "a" : "w");
    if (!g_log) {
        fprintf(stderr, "Attention : impossible d'ouvrir %s en ecriture.\n", fichier_log);
    }

    char cwd[1024] = ".";
    if (GETCWD(cwd, sizeof(cwd)) == NULL) strcpy(cwd, ".");

    /* Essais déjà présents (option --reprendre). */
    uint8_t *deja = xcalloc((size_t)MAX_TAILLES * (nb_essais + 1), 1);
    int nb_repris = 0;
    FILE *f = NULL;
    if (reprendre) {
        FILE *g = fopen(sortie, "r");
        if (g) {
            char ligne[512];
            int nl, kl;
            while (fgets(ligne, sizeof ligne, g)) {
                if (sscanf(ligne, "%d,%d,", &nl, &kl) == 2 && kl >= 1 && kl <= nb_essais) {
                    for (int t = 0; t < nb_tailles; t++) {
                        if (tailles[t] == nl && !deja[(size_t)t * (nb_essais + 1) + kl]) {
                            deja[(size_t)t * (nb_essais + 1) + kl] = 1;
                            nb_repris++;
                        }
                    }
                }
            }
            fclose(g);
            f = fopen(sortie, "a");
        }
    }
    if (!f) {
        f = fopen(sortie, "w");
        if (f) fprintf(f, "n,essai,theta_NO,theta_BH,t_NO,t_BH\n");
    }
    if (!f) {
        fprintf(stderr, "Impossible d'ouvrir %s en ecriture.\n", sortie);
        if (g_log) fclose(g_log);
        return 1;
    }
    SYNC_FILE(f);

    log_msg("=== Etude de complexite SM502 (C + OpenMP) ===\n");
    log_msg("Dossier de travail : %s\n", cwd);
    log_msg("Fichier CSV        : %s\n", sortie);
    log_msg("Fichier Log        : %s\n", fichier_log);
    log_msg("Threads : %d | essais/taille : %d | graine : %" PRIu64 " | repris : %d\n",
            nb_threads, nb_essais, graine, nb_repris);

    int erreurs_totales = 0;
    double debut_global = omp_get_wtime();

    for (int t = 0; t < nb_tailles; t++) {
        int n = tailles[t];
        if (n < 2 || n > n_max) continue;
        if (n > 65535) {
            log_msg("n = %d ignore (histogrammes en uint16_t : n <= 65535).\n", n);
            continue;
        }
        int a_faire = 0;
        for (int k = 1; k <= nb_essais; k++) a_faire += !deja[(size_t)t * (nb_essais + 1) + k];
        log_msg("\n--- Taille n = %d : %d essai(s) a faire (memoire ~%.0f Mo/thread) ---\n", n,
                a_faire, ((double)n * n + 2.0 * n * (COUT_MAX + 1) * 2) / 1e6);
        if (!a_faire) continue;

        int faits = 0, erreurs = 0;
        double debut = omp_get_wtime();
        double pire_no = 0, pire_bh = 0;

#pragma omp parallel for schedule(dynamic, 1)
        for (int k = 1; k <= nb_essais; k++) {
            if (deja[(size_t)t * (nb_essais + 1) + k]) continue;
            Resultat r;
            un_essai(n, k, graine, &r);
            int ok = r.ok_no && r.ok_bh && r.cout_no == r.cout_bh;

#pragma omp critical(sortie_csv)
            {
                /* Écriture + flush + synchronisation disque physique à CHAQUE essai */
                fprintf(f, "%d,%d,%.9e,%.9e,%.9e,%.9e\n", r.n, r.k, r.theta_no, r.theta_bh,
                        r.t_no, r.t_bh);
                SYNC_FILE(f);

                faits++;
                if (r.theta_no + r.t_no > pire_no) pire_no = r.theta_no + r.t_no;
                if (r.theta_bh + r.t_bh > pire_bh) pire_bh = r.theta_bh + r.t_bh;

                if (!ok) {
                    erreurs++;
                    log_msg("  [ERREUR] n=%d essai=%d : cout NO=%" PRId64 " (%s) / BH=%" PRId64
                            " (%s)\n",
                            n, k, r.cout_no, r.ok_no ? "optimal" : "NON termine", r.cout_bh,
                            r.ok_bh ? "optimal" : "NON termine");
                }

                /* Log détaillé à CHAQUE essai terminé */
                double ecoule = omp_get_wtime() - debut;
                double reste = (ecoule / faits) * (a_faire - faits);
                log_msg("  n=%d : %d/%d (essai k=%d) | NO=%.3fs (%lld it) BH=%.3fs (%lld it) | "
                        "ecoule=%.1fs reste~%.1fs\n",
                        n, faits, a_faire, r.k, r.theta_no + r.t_no, (long long)r.iter_no,
                        r.theta_bh + r.t_bh, (long long)r.iter_bh, ecoule, reste);
            }
        }
        erreurs_totales += erreurs;
        log_msg("  Termine n=%d en %.1f s | pire NO = %.6f s | pire BH = %.6f s | %s\n", n,
                omp_get_wtime() - debut, pire_no, pire_bh,
                erreurs ? "ECARTS NO/BH DETECTES" : "NO et BH : meme optimum partout");
    }

    SYNC_FILE(f);
    fclose(f);
    free(deja);
    log_msg("\nFin en %.1f s. %s\n", omp_get_wtime() - debut_global,
            erreurs_totales ? "Attention : des ecarts NO/BH ont ete detectes."
                            : "Tous les essais : NO et BH donnent le meme cout optimal.");
    if (g_log) fclose(g_log);
    return erreurs_totales ? 2 : 0;
}