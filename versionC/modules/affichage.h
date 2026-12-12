/*
 * affichage.h : affichage aligné de tous les tableaux.
 */
#ifndef AFFICHAGE_H
#define AFFICHAGE_H

#include "commun.h"

void afficher_matrice_couts(const Probleme *pb);
void afficher_proposition(const Probleme *pb, const Proposition *p, const char *titre);
void afficher_couts_potentiels(const int64_t *couts_potentiels, int n, int m);
void afficher_couts_marginaux(const int64_t *couts_marginaux, int n, int m);

#endif
