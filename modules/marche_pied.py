"""
Algorithme complet du marche-pied avec potentiels :
  - Mise sous forme d'arbre (gestion dégénérée : cycles puis connexité)
  - Calcul des potentiels E(P_i) et E(C_j) tels que a_{i,j} = E(P_i) - E(C_j)
  - Calcul des coûts potentiels et marginaux
  - Amélioration itérative jusqu'à l'optimum (et gestion du cas delta = 0)
"""

from collections import deque

from modules.affichage import (
    afficher_couts_marginaux,
    afficher_couts_potentiels,
    afficher_proposition,
)
from modules.graphe_parcours import (
    compter_aretes,
    construire_adjacence,
    detecter_cycle,
    maximiser_sur_cycle,
    reparer_connexite,
    trouver_composantes,
)
from modules.methodes_initiales import calculer_cout_total


def calculer_potentiels(couts, base, n, m, afficher=True):
    """
    Calcule les potentiels de chaque sommet par BFS sur l'arbre,
    en fixant arbitrairement E(P1) = 0.
    """
    voisins = construire_adjacence(base, n, m)
    potentiels = [None] * (n + m)
    potentiels[0] = 0
    file = deque([0])

    while file:
        u = file.popleft()
        for v in voisins[u]:
            if potentiels[v] is None:
                if u < n:
                    i, j = u, v - n
                    potentiels[v] = potentiels[u] - couts[i][j]
                else:
                    i, j = v, u - n
                    potentiels[v] = potentiels[u] + couts[i][j]
                file.append(v)

    if afficher:
        txt_p = ", ".join(f"E(P{i + 1})={potentiels[i]}" for i in range(n))
        txt_c = ", ".join(f"E(C{j + 1})={potentiels[n + j]}" for j in range(m))
        print("\n  Potentiels calcules (base E(P1) = 0) :")
        print(f"    Fournisseurs : {txt_p}")
        print(f"    Clients      : {txt_c}")

    return potentiels


def calculer_tables_couts(couts, potentiels, n, m):
    """Retourne (couts_potentiels, couts_marginaux)."""
    couts_potentiels = [
        [potentiels[i] - potentiels[n + j] for j in range(m)] for i in range(n)
    ]
    couts_marginaux = [
        [couts[i][j] - couts_potentiels[i][j] for j in range(m)] for i in range(n)
    ]
    return couts_potentiels, couts_marginaux


def resoudre_marche_pied(
    couts, quantites, base, provisions, commandes, afficher=True, max_iter=500
):
    """
    Déroule la méthode du marche-pied avec potentiel jusqu'à ce que tous
    les coûts marginaux soient positifs ou nuls.
    """
    n = len(couts)
    m = len(couts[0])

    aretes_exclues = set()
    iteration = 1

    while iteration <= max_iter:
        if afficher:
            print("\n============================================================")
            print(f"ITERATION {iteration}")
            print("============================================================")
            afficher_proposition(quantites, base, provisions, commandes)
            print(f"  Cout total actuel = {calculer_cout_total(couts, quantites)}")

        # 1. Vérifier la dégénérescence et transformer la proposition en arbre
        nb_aretes = compter_aretes(base)
        composantes = trouver_composantes(base, n, m, afficher=False)
        est_degeneree = (nb_aretes != n + m - 1) or (len(composantes) > 1)
        if not est_degeneree and detecter_cycle(base, n, m, afficher=False) is not None:
            est_degeneree = True

        if afficher:
            if est_degeneree:
                print(
                    f"  Proposition degeneree ({nb_aretes} aretes pour {n + m - 1} attendues "
                    "dans un arbre)."
                )
            else:
                print("  Proposition non degeneree (arbre couvrant valide).")

        # On élimine d'abord les éventuels cycles
        while True:
            cycle = detecter_cycle(base, n, m, afficher=afficher)
            if cycle is None:
                break
            maximiser_sur_cycle(quantites, base, cycle, couts=couts, afficher=afficher)

        # Ensuite on répare la non-connexité si besoin
        dernieres_ajoutees = []
        composantes = trouver_composantes(base, n, m, afficher=afficher)
        if len(composantes) > 1:
            dernieres_ajoutees = reparer_connexite(
                couts, base, n, m, aretes_exclues=aretes_exclues, afficher=afficher
            )

        # 2. Potentiels et tables de coûts
        potentiels = calculer_potentiels(couts, base, n, m, afficher=afficher)
        couts_pot, couts_marg = calculer_tables_couts(couts, potentiels, n, m)

        if afficher:
            afficher_couts_potentiels(couts_pot)
            afficher_couts_marginaux(couts_marg)

        # 3. Recherche de la meilleure arête améliorante (coût marginal le plus négatif)
        meilleur_marg = 0
        meilleure_arete = None
        for i in range(n):
            for j in range(m):
                if not base[i][j] and couts_marg[i][j] < meilleur_marg:
                    meilleur_marg = couts_marg[i][j]
                    meilleure_arete = (i, j)

        if meilleure_arete is None:
            if afficher:
                print("\n  Tous les couts marginaux sont >= 0 : PROPOSITION OPTIMALE !")
            break

        i_in, j_in = meilleure_arete
        if afficher:
            print(
                f"\n  Meilleure arete ameliorante : (P{i_in + 1}, C{j_in + 1}) "
                f"avec cout marginal = {meilleur_marg}"
            )

        # 4. Ajout de l'arête, détection du cycle et maximisation
        base[i_in][j_in] = True
        cycle = detecter_cycle(base, n, m, afficher=afficher)
        delta, _ = maximiser_sur_cycle(
            quantites, base, cycle, couts=couts, arete_depart=(i_in, j_in), afficher=afficher
        )

        # 5. Cas particulier delta = 0 : on évite de tourner en rond sur les mêmes arêtes fictives
        if delta == 0:
            if dernieres_ajoutees:
                if afficher:
                    print(
                        "  [Cas particulier delta = 0] Conservation de l'arete ameliorante "
                        "et retrait des aretes de connexite ajoutees a cette iteration."
                    )
                for a_i, a_j in dernieres_ajoutees:
                    if (a_i, a_j) != (i_in, j_in) and base[a_i][a_j]:
                        base[a_i][a_j] = False
                        aretes_exclues.add((a_i, a_j))
        else:
            aretes_exclues.clear()

        iteration += 1

    cout_final = calculer_cout_total(couts, quantites)
    if afficher:
        print("\n============================================================")
        print("RESULTAT FINAL OPTIMAL")
        print("============================================================")
        afficher_proposition(
            quantites, base, provisions, commandes, titre="Proposition de transport optimale"
        )
        print(f"  Cout minimal de transport = {cout_final}")

    return quantites, base, cout_final, iteration
