/*
 * Lecture des fichiers de données (.txt) et création d'une proposition de transport.
 */
#include "lecture_donnees.h"

#include <string.h>

FILE *g_sortie = NULL;

void *allouer(size_t taille) {
    void *p = malloc(taille ? taille : 1);
    if (!p) {
        fprintf(stderr, "Erreur : memoire insuffisante.\n");
        exit(EXIT_FAILURE);
    }
    return p;
}

void *allouer_zero(size_t nb, size_t taille) {
    void *p = calloc(nb ? nb : 1, taille ? taille : 1);
    if (!p) {
        fprintf(stderr, "Erreur : memoire insuffisante.\n");
        exit(EXIT_FAILURE);
    }
    return p;
}

/*
 * Lit un fichier .txt au format du projet :
 *   Ligne 1        : n m
 *   n lignes       : a_{i,1} ... a_{i,m} P_i
 *   Dernière ligne : C_1 ... C_m
 * Retourne 0 si tout s'est bien passé, -1 sinon (message sur stderr).
 */
int lire_probleme(const char *chemin_fichier, Probleme *pb) {
    FILE *f = fopen(chemin_fichier, "r");
    if (!f) {
        fprintf(stderr, "Impossible d'ouvrir le fichier %s\n", chemin_fichier);
        return -1;
    }
    int n, m;
    if (fscanf(f, "%d %d", &n, &m) != 2 || n <= 0 || m <= 0) {
        fprintf(stderr, "Format invalide (ligne 1) dans %s\n", chemin_fichier);
        fclose(f);
        return -1;
    }
    pb->n = n;
    pb->m = m;
    pb->couts = allouer(sizeof(int64_t) * (size_t)n * m);
    pb->provisions = allouer(sizeof(int64_t) * n);
    pb->commandes = allouer(sizeof(int64_t) * m);

    int ok = 1;
    for (int i = 0; i < n && ok; i++) {
        for (int j = 0; j < m && ok; j++) ok = fscanf(f, "%" SCNd64, &pb->couts[i * m + j]) == 1;
        if (ok) ok = fscanf(f, "%" SCNd64, &pb->provisions[i]) == 1;
    }
    for (int j = 0; j < m && ok; j++) ok = fscanf(f, "%" SCNd64, &pb->commandes[j]) == 1;
    fclose(f);
    if (!ok) {
        fprintf(stderr, "Format invalide dans %s\n", chemin_fichier);
        liberer_probleme(pb);
        return -1;
    }

    int64_t sp = 0, sc = 0;
    for (int i = 0; i < n; i++) sp += pb->provisions[i];
    for (int j = 0; j < m; j++) sc += pb->commandes[j];
    if (sp != sc) {
        fprintf(stderr, "Le probleme n'est pas equilibre (provisions != commandes).\n");
        liberer_probleme(pb);
        return -1;
    }
    return 0;
}

void liberer_probleme(Probleme *pb) {
    free(pb->couts);
    free(pb->provisions);
    free(pb->commandes);
    pb->couts = pb->provisions = pb->commandes = NULL;
}

/* Proposition vide : quantités à 0 et aucune arête dans la base. */
Proposition creer_proposition_vide(int n, int m) {
    Proposition p;
    p.n = n;
    p.m = m;
    p.quantites = allouer_zero((size_t)n * m, sizeof(int64_t));
    p.base = allouer_zero((size_t)n * m, 1);
    return p;
}

Proposition copier_proposition(const Proposition *src) {
    Proposition p = creer_proposition_vide(src->n, src->m);
    memcpy(p.quantites, src->quantites, sizeof(int64_t) * (size_t)src->n * src->m);
    memcpy(p.base, src->base, (size_t)src->n * src->m);
    return p;
}

void liberer_proposition(Proposition *p) {
    free(p->quantites);
    free(p->base);
    p->quantites = NULL;
    p->base = NULL;
}
