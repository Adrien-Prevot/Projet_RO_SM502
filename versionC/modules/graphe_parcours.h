/*
 * graphe_parcours.h : graphe biparti de la proposition (parcours en largeur).
 * Sommets 0..n-1 = fournisseurs P1..Pn, sommets n..n+m-1 = clients C1..Cm.
 */
#ifndef GRAPHE_PARCOURS_H
#define GRAPHE_PARCOURS_H

#include "commun.h"

/* Listes d'adjacence (ordre des voisins : j croissant pour P_i, i croissant pour C_j). */
typedef struct {
    int nb_sommets;
    int *deg;
    int *voisins; /* nb_sommets x nb_sommets */
} Adjacence;

Adjacence construire_adjacence(const unsigned char *base, int n, int m);
void liberer_adjacence(Adjacence *a);
int compter_aretes(const unsigned char *base, int n, int m);
void nom_sommet(int u, int n, char *dest, size_t taille);

/* Détecte un cycle par BFS. Retourne sa longueur (0 si acyclique) et remplit cycle[]
 * (au moins n + m cases). */
int detecter_cycle(const unsigned char *base, int n, int m, Arete *cycle, int afficher);

/* Maximisation sur un cycle ; retourne delta. depart_i < 0 : pas d'arête de départ imposée. */
int64_t maximiser_sur_cycle(const Probleme *pb, Proposition *p, const Arete *cycle, int longueur,
                            int utiliser_couts, int depart_i, int depart_j, int afficher);

/* Composantes connexes par BFS. comp[s] = numéro de composante ; retourne leur nombre. */
int trouver_composantes(const unsigned char *base, int n, int m, int *comp, int afficher);

/* Ajoute des arêtes à flux nul de coûts croissants jusqu'à obtenir un graphe connexe.
 * Retourne le nombre d'arêtes ajoutées (listées dans ajoutees[]). */
int reparer_connexite(const Probleme *pb, unsigned char *base, const unsigned char *exclues,
                      Arete *ajoutees, int afficher);

#endif
