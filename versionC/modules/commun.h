/*
 * commun.h : types et outils partagés par tous les modules du solveur.
 */
#ifndef COMMUN_H
#define COMMUN_H

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* Flux de sortie de tous les affichages : stdout par défaut,
 * ou un fichier .txt quand on génère les traces. */
extern FILE *g_sortie;

#define AFF(...) fprintf(g_sortie, __VA_ARGS__)

/* Problème de transport : n fournisseurs, m clients.
 * Les matrices sont stockées à plat : case (i, j) à l'indice i * m + j. */
typedef struct {
    int n, m;
    int64_t *couts;      /* n x m */
    int64_t *provisions; /* n */
    int64_t *commandes;  /* m */
} Probleme;

/* Proposition de transport :
 *  - quantites : quantités transportées (n x m)
 *  - base      : 1 si l'arête est dans la base, même avec une quantité nulle. */
typedef struct {
    int n, m;
    int64_t *quantites;
    unsigned char *base;
} Proposition;

/* Arête (i, j) = (fournisseur P_{i+1}, client C_{j+1}). */
typedef struct {
    int i, j;
} Arete;

void *allouer(size_t taille);
void *allouer_zero(size_t nb, size_t taille);

#endif
