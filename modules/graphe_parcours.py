"""
Gestion du graphe biparti (parcours en largeur / BFS) :
  - Détection de cycle et reconstruction du cycle
  - Maximisation du transport sur un cycle
  - Test de connexité et affichage des sous-graphes
  - Ajout d'arêtes de coûts croissants si le graphe n'est pas connexe
"""

from collections import deque


def nom_sommet(u, n):
    """Donne le nom lisible d'un sommet : P1..Pn pour les fournisseurs, C1..Cm pour les clients."""
    return f"P{u + 1}" if u < n else f"C{u - n + 1}"


def construire_adjacence(base, n, m):
    """Construit la liste des voisins de chaque sommet à partir de la matrice 'base'."""
    voisins = [[] for _ in range(n + m)]
    for i in range(n):
        for j in range(m):
            if base[i][j]:
                voisins[i].append(n + j)
                voisins[n + j].append(i)
    return voisins


def compter_aretes(base):
    """Compte le nombre total d'arêtes dans la base."""
    return sum(1 for ligne in base for present in ligne if present)


def _vers_arete(u, v, n):
    """Transforme deux sommets (u, v) en couple (indice_fournisseur, indice_client)."""
    return (u, v - n) if u < n else (v, u - n)


def _reconstruire_cycle(u, v, parent):
    """Remonte les parents de u et v jusqu'à leur ancêtre commun pour former le cycle."""
    chemin_u = []
    courant = u
    while courant != -1:
        chemin_u.append(courant)
        courant = parent[courant]

    chemin_v = []
    courant = v
    while courant != -1:
        chemin_v.append(courant)
        courant = parent[courant]

    positions_u = {sommet: idx for idx, sommet in enumerate(chemin_u)}
    idx_v = 0
    while chemin_v[idx_v] not in positions_u:
        idx_v += 1
    ancetre = chemin_v[idx_v]
    idx_u = positions_u[ancetre]

    return chemin_u[: idx_u + 1] + list(reversed(chemin_v[:idx_v]))


def detecter_cycle(base, n, m, afficher=True):
    """
    Vérifie si le graphe contient un cycle grâce à un parcours en largeur (BFS).
    Retourne la liste des arêtes du cycle [(i, j), ...] ou None s'il est acyclique.
    """
    voisins = construire_adjacence(base, n, m)
    visite = [False] * (n + m)
    parent = [-1] * (n + m)

    for depart in range(n + m):
        if visite[depart]:
            continue
        file = deque([depart])
        visite[depart] = True

        while file:
            u = file.popleft()
            for v in voisins[u]:
                if not visite[v]:
                    visite[v] = True
                    parent[v] = u
                    file.append(v)
                elif v != parent[u]:
                    sommets_cycle = _reconstruire_cycle(u, v, parent)
                    aretes_cycle = []
                    k = len(sommets_cycle)
                    for idx in range(k):
                        aretes_cycle.append(
                            _vers_arete(sommets_cycle[idx], sommets_cycle[(idx + 1) % k], n)
                        )
                    if afficher:
                        txt = " -> ".join(
                            nom_sommet(s, n) for s in sommets_cycle + [sommets_cycle[0]]
                        )
                        print(f"  Cycle detecte : {txt}")
                    return aretes_cycle

    return None


def maximiser_sur_cycle(
    quantites, base, aretes_cycle, couts=None, arete_depart=None, afficher=True
):
    """
    Alterne +delta et -delta sur le cycle, calcule le delta maximal,
    met à jour les quantités et retire de la base les arêtes qui tombent à 0.
    """
    cycle = list(aretes_cycle)
    if arete_depart is not None and arete_depart in cycle:
        pos = cycle.index(arete_depart)
        cycle = cycle[pos:] + cycle[:pos]
    elif couts is not None:
        cout_pairs = sum(couts[i][j] for (i, j) in cycle[0::2])
        cout_impairs = sum(couts[i][j] for (i, j) in cycle[1::2])
        if cout_pairs > cout_impairs:
            cycle = cycle[1:] + cycle[:1]

    cases_plus = cycle[0::2]
    cases_moins = cycle[1::2]
    delta = min(quantites[i][j] for (i, j) in cases_moins)

    if afficher:
        print("  Maximisation sur le cycle :")
        for idx, (i, j) in enumerate(cycle):
            q_act = quantites[i][j]
            if idx % 2 == 0:
                print(f"    (+) (P{i + 1}, C{j + 1}) : {q_act} + delta")
            else:
                print(f"    (-) (P{i + 1}, C{j + 1}) : {q_act} - delta >= 0  (max {q_act})")
        print(f"  => Quantite deplacee delta = {delta}")

    for i, j in cases_plus:
        quantites[i][j] += delta
    for i, j in cases_moins:
        quantites[i][j] -= delta

    supprimees = []
    for i, j in cases_moins:
        if quantites[i][j] == 0 and base[i][j]:
            base[i][j] = False
            supprimees.append((i, j))

    if afficher:
        if supprimees:
            txt = ", ".join(f"(P{i + 1}, C{j + 1})" for (i, j) in supprimees)
            print(f"  => Arete(s) supprimee(s) de la base : {txt}")
        else:
            print("  => Aucune arete supprimee.")

    return delta, supprimees


def trouver_composantes(base, n, m, afficher=True):
    """
    Teste si le graphe est connexe via un parcours en largeur (BFS).
    Retourne la liste des composantes connexes (sous-graphes).
    """
    voisins = construire_adjacence(base, n, m)
    visite = [False] * (n + m)
    composantes = []

    for depart in range(n + m):
        if visite[depart]:
            continue
        comp = []
        file = deque([depart])
        visite[depart] = True
        while file:
            u = file.popleft()
            comp.append(u)
            for v in voisins[u]:
                if not visite[v]:
                    visite[v] = True
                    file.append(v)
        composantes.append(sorted(comp))

    if afficher and len(composantes) > 1:
        print(f"  Graphe non connexe ({len(composantes)} sous-graphes connexes) :")
        for idx, comp in enumerate(composantes, start=1):
            sommets_txt = ", ".join(nom_sommet(s, n) for s in comp)
            ens = set(comp)
            aretes = [
                f"(P{u + 1}, C{v - n + 1})"
                for u in comp
                if u < n
                for v in voisins[u]
                if v in ens
            ]
            aretes_txt = ", ".join(aretes) if aretes else "aucune arete"
            print(f"    Sous-graphe {idx} : sommets [{sommets_txt}] | aretes [{aretes_txt}]")

    return composantes


def reparer_connexite(couts, base, n, m, aretes_exclues=None, afficher=True):
    """
    Complète un graphe non connexe en ajoutant des arêtes à flux nul
    par ordre croissant de coût unitaire, jusqu'à obtenir un arbre.
    """
    if aretes_exclues is None:
        aretes_exclues = set()

    composantes = trouver_composantes(base, n, m, afficher=False)
    if len(composantes) <= 1:
        return []

    num_comp = [0] * (n + m)
    for idx, comp in enumerate(composantes):
        for s in comp:
            num_comp[s] = idx

    nb_comp = len(composantes)
    candidates = sorted(
        (couts[i][j], i, j)
        for i in range(n)
        for j in range(m)
        if not base[i][j] and (i, j) not in aretes_exclues
    )

    ajoutees = []

    def relier(liste):
        nonlocal nb_comp
        for cout, i, j in liste:
            c1, c2 = num_comp[i], num_comp[n + j]
            if c1 != c2:
                base[i][j] = True
                ajoutees.append((i, j))
                for s in range(n + m):
                    if num_comp[s] == c2:
                        num_comp[s] = c1
                nb_comp -= 1
                if afficher:
                    print(
                        f"  + Ajout d'arete fictive (flux 0) : "
                        f"(P{i + 1}, C{j + 1}) [cout={cout}]"
                    )
                if nb_comp == 1:
                    break

    relier(candidates)

    if nb_comp > 1 and aretes_exclues:
        repli = sorted(
            (couts[i][j], i, j)
            for i in range(n)
            for j in range(m)
            if not base[i][j]
        )
        relier(repli)

    return ajoutees
