/*
 * lecture_donnees.h : lecture des fichiers .txt et gestion des propositions.
 */
#ifndef LECTURE_DONNEES_H
#define LECTURE_DONNEES_H

#include "commun.h"

int lire_probleme(const char *chemin_fichier, Probleme *pb);
void liberer_probleme(Probleme *pb);

Proposition creer_proposition_vide(int n, int m);
Proposition copier_proposition(const Proposition *src);
void liberer_proposition(Proposition *p);

#endif
