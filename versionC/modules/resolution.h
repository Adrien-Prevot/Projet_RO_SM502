/*
 * resolution.h : résolution complète d'un problème (lecture, proposition initiale, marche-pied).
 */
#ifndef RESOLUTION_H
#define RESOLUTION_H

#include "commun.h"

/* Mémorise le dossier qui contient donnees/ à partir de argv[0]. */
void initialiser_chemins(const char *argv0);

/* methode = "NO" ou "BH". Retourne le coût optimal, ou -1 en cas d'erreur de lecture. */
int64_t resoudre_probleme(int numero_pb, const char *methode);

#endif
