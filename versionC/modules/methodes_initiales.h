/*
 * methodes_initiales.h : propositions initiales (Nord-Ouest, Balas-Hammer) et coût total.
 */
#ifndef METHODES_INITIALES_H
#define METHODES_INITIALES_H

#include "commun.h"

int64_t calculer_cout_total(const Probleme *pb, const Proposition *p);
Proposition methode_nord_ouest(const Probleme *pb, int afficher);
Proposition methode_balas_hammer(const Probleme *pb, int afficher);

#endif
