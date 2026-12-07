"""
Algorithmes pour construire la proposition de transport initiale :
  - Méthode du coin Nord-Ouest
  - Méthode de Balas-Hammer
Et calcul du coût total de transport.
"""

from modules.lecture_donnees import creer_proposition_vide


def calculer_cout_total(couts, quantites):
    """Calcule la somme des (coût unitaire * quantité transportée)."""
    total = 0
    for i in range(len(couts)):
        for j in range(len(couts[0])):
            total += couts[i][j] * quantites[i][j]
    return total


def methode_nord_ouest(provisions, commandes, afficher=True):
    """
    Méthode du coin Nord-Ouest :
    On part en haut à gauche (P1, C1) et on remplit au maximum ligne par ligne / colonne par colonne.
    """
    n = len(provisions)
    m = len(commandes)
    quantites, base = creer_proposition_vide(n, m)

    prov_rest = provisions[:]
    cmd_rest = commandes[:]

    if afficher:
        print("\n--- Proposition initiale : Methode Nord-Ouest ---")

    i, j = 0, 0
    while i < n and j < m:
        q = min(prov_rest[i], cmd_rest[j])
        quantites[i][j] = q
        base[i][j] = True
        prov_rest[i] -= q
        cmd_rest[j] -= q

        if afficher:
            print(f"  Case (P{i + 1}, C{j + 1}) <- {q}")

        if prov_rest[i] == 0 and cmd_rest[j] == 0:
            i += 1
            j += 1
        elif prov_rest[i] == 0:
            i += 1
        else:
            j += 1

    return quantites, base


def penalite_ligne(couts, i, cols_actives, prov_rest, cmd_rest):
    """Calcule la pénalité d'une ligne et sa meilleure case (coût min, capacité max)."""
    couts_tries = sorted(couts[i][j] for j in cols_actives)
    penalite = couts_tries[1] - couts_tries[0] if len(couts_tries) >= 2 else couts_tries[0]
    cout_min = couts_tries[0]

    meilleur_j = max(
        (j for j in cols_actives if couts[i][j] == cout_min),
        key=lambda j: min(prov_rest[i], cmd_rest[j]),
    )
    capacite = min(prov_rest[i], cmd_rest[meilleur_j])
    return penalite, cout_min, capacite, (i, meilleur_j)


def penalite_colonne(couts, j, lignes_actives, prov_rest, cmd_rest):
    """Calcule la pénalité d'une colonne et sa meilleure case (coût min, capacité max)."""
    couts_tries = sorted(couts[i][j] for i in lignes_actives)
    penalite = couts_tries[1] - couts_tries[0] if len(couts_tries) >= 2 else couts_tries[0]
    cout_min = couts_tries[0]

    meilleur_i = max(
        (i for i in lignes_actives if couts[i][j] == cout_min),
        key=lambda i: min(prov_rest[i], cmd_rest[j]),
    )
    capacite = min(prov_rest[meilleur_i], cmd_rest[j])
    return penalite, cout_min, capacite, (meilleur_i, j)


def methode_balas_hammer(couts, provisions, commandes, afficher=True):
    """
    Méthode de Balas-Hammer :
    À chaque étape, on calcule les pénalités, on affiche la/les ligne(s) ou colonne(s)
    de pénalité maximale, puis on remplit l'arête de plus petit coût.
    """
    n = len(provisions)
    m = len(commandes)
    quantites, base = creer_proposition_vide(n, m)

    prov_rest = provisions[:]
    cmd_rest = commandes[:]
    lignes_actives = [True] * n
    cols_actives = [True] * m

    if afficher:
        print("\n--- Proposition initiale : Methode de Balas-Hammer ---")

    etape = 1
    while any(lignes_actives) and any(cols_actives):
        act_i = [i for i in range(n) if lignes_actives[i]]
        act_j = [j for j in range(m) if cols_actives[j]]

        # S'il ne reste plus qu'une ligne ou une colonne, on termine directement par coûts croissants
        if len(act_i) == 1 or len(act_j) == 1:
            cases_restantes = sorted((couts[i][j], i, j) for i in act_i for j in act_j)
            for cout, i, j in cases_restantes:
                if lignes_actives[i] and cols_actives[j]:
                    q = min(prov_rest[i], cmd_rest[j])
                    quantites[i][j] = q
                    base[i][j] = True
                    prov_rest[i] -= q
                    cmd_rest[j] -= q
                    if afficher:
                        print(
                            f"  Etape {etape} (derniere ligne/colonne) : "
                            f"arete (P{i + 1}, C{j + 1}) [cout={cout}] <- {q}"
                        )
                    etape += 1
                    if prov_rest[i] == 0:
                        lignes_actives[i] = False
                    if cmd_rest[j] == 0:
                        cols_actives[j] = False
            break

        candidats = []
        for i in act_i:
            pen, c_min, cap, case = penalite_ligne(couts, i, act_j, prov_rest, cmd_rest)
            candidats.append((pen, cap, -c_min, f"Ligne P{i + 1}", case))

        for j in act_j:
            pen, c_min, cap, case = penalite_colonne(couts, j, act_i, prov_rest, cmd_rest)
            candidats.append((pen, cap, -c_min, f"Colonne C{j + 1}", case))

        pen_max = max(c[0] for c in candidats)
        meilleurs = [c for c in candidats if c[0] == pen_max]

        if afficher:
            noms_max = ", ".join(c[3] for c in meilleurs)
            print(f"  Etape {etape} | Penalite max = {pen_max} ({noms_max})")

        # Départage en cas d'égalité : plus grande capacité, puis plus petit coût
        _, _, _, nom_choisi, (i_sel, j_sel) = max(meilleurs, key=lambda c: (c[1], c[2]))

        q = min(prov_rest[i_sel], cmd_rest[j_sel])
        quantites[i_sel][j_sel] = q
        base[i_sel][j_sel] = True
        prov_rest[i_sel] -= q
        cmd_rest[j_sel] -= q

        if afficher:
            print(
                f"    -> Choix sur {nom_choisi} : arete (P{i_sel + 1}, C{j_sel + 1}) "
                f"[cout={couts[i_sel][j_sel]}] <- {q}"
            )

        if prov_rest[i_sel] == 0:
            lignes_actives[i_sel] = False
        if cmd_rest[j_sel] == 0:
            cols_actives[j_sel] = False
        etape += 1

    return quantites, base
