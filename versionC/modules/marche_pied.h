/*
 * marche_pied.h : méthode du marche-pied avec potentiels.
 */
#ifndef MARCHE_PIED_H
#define MARCHE_PIED_H

#include "commun.h"

/* Potentiels E(P_i) (indices 0..n-1) puis E(C_j) (indices n..n+m-1), avec E(P1) = 0. */
void calculer_potentiels(const Probleme *pb, const unsigned char *base, int64_t *potentiels,
                         int afficher);

/* Tables des coûts potentiels et marginaux (n x m). */
void calculer_tables_couts(const Probleme *pb, const int64_t *potentiels, int64_t *couts_potentiels,
                           int64_t *couts_marginaux);

/* Déroule le marche-pied jusqu'à l'optimum. Modifie p. Retourne le coût optimal ;
 * *nb_iter reçoit le numéro de la dernière itération. */
int64_t resoudre_marche_pied(const Probleme *pb, Proposition *p, int afficher, int max_iter,
                             int *nb_iter);

#endif
