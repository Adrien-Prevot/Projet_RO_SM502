"""
Affichage propre et aligné de tous les tableaux (coûts, transport, potentiels, marginaux).
La largeur de chaque colonne est calculée automatiquement pour éviter tout décalage.
"""


def afficher_grille(
    titre,
    noms_lignes,
    noms_colonnes,
    cellules_texte,
    colonne_droite=None,
    titre_colonne_droite="Provisions",
    ligne_bas=None,
    titre_ligne_bas="Commandes",
):
    """Dessine un tableau aligné avec des bordures simples."""
    nb_lignes = len(noms_lignes)
    nb_colonnes = len(noms_colonnes)

    etiquettes = list(noms_lignes)
    if ligne_bas is not None:
        etiquettes.append(titre_ligne_bas)
    largeur_etiquette = max([len(x) for x in etiquettes] + [4])

    largeurs_colonnes = []
    for j in range(nb_colonnes):
        textes = [noms_colonnes[j]] + [cellules_texte[i][j] for i in range(nb_lignes)]
        if ligne_bas is not None:
            textes.append(str(ligne_bas[j]))
        largeurs_colonnes.append(max(len(x) for x in textes))

    largeur_droite = 0
    if colonne_droite is not None:
        textes_droite = [titre_colonne_droite] + [str(v) for v in colonne_droite]
        if ligne_bas is not None:
            textes_droite.append(str(sum(ligne_bas)))
        largeur_droite = max(len(x) for x in textes_droite)

    def separateur():
        morceaux = ["-" * (largeur_etiquette + 2)]
        for larg in largeurs_colonnes:
            morceaux.append("-" * (larg + 2))
        if colonne_droite is not None:
            morceaux.append("-" * (largeur_droite + 2))
        return "+" + "+".join(morceaux) + "+"

    def formater_ligne(etiquette, valeurs, val_droite=None):
        cases = [f" {etiquette:<{largeur_etiquette}} "]
        for j, val in enumerate(valeurs):
            cases.append(f" {val:>{largeurs_colonnes[j]}} ")
        if colonne_droite is not None:
            txt_d = "" if val_droite is None else str(val_droite)
            cases.append(f" {txt_d:>{largeur_droite}} ")
        return "|" + "|".join(cases) + "|"

    sep = separateur()
    print(f"\n=== {titre} ===")
    print(sep)
    print(formater_ligne("", noms_colonnes, titre_colonne_droite if colonne_droite is not None else None))
    print(sep)
    for i in range(nb_lignes):
        val_d = colonne_droite[i] if colonne_droite is not None else None
        print(formater_ligne(noms_lignes[i], cellules_texte[i], val_d))
    print(sep)
    if ligne_bas is not None:
        vals_bas = [str(v) for v in ligne_bas]
        total = sum(ligne_bas) if colonne_droite is not None else None
        print(formater_ligne(titre_ligne_bas, vals_bas, total))
        print(sep)


def afficher_matrice_couts(couts, provisions, commandes):
    """Affiche la matrice des coûts unitaires avec les provisions et commandes."""
    n = len(couts)
    m = len(couts[0])
    noms_lignes = [f"P{i + 1}" for i in range(n)]
    noms_colonnes = [f"C{j + 1}" for j in range(m)]
    cellules = [[str(couts[i][j]) for j in range(m)] for i in range(n)]
    afficher_grille(
        "Matrice des couts unitaires",
        noms_lignes,
        noms_colonnes,
        cellules,
        colonne_droite=provisions,
        ligne_bas=commandes,
    )


def afficher_proposition(quantites, base, provisions, commandes, titre="Proposition de transport"):
    """
    Affiche les quantités transportées.
    Une arête de la base avec une quantité nulle est affichée '0*' pour rester visible.
    """
    n = len(quantites)
    m = len(quantites[0])
    noms_lignes = [f"P{i + 1}" for i in range(n)]
    noms_colonnes = [f"C{j + 1}" for j in range(m)]
    cellules = []
    for i in range(n):
        ligne = []
        for j in range(m):
            if base[i][j] and quantites[i][j] == 0:
                ligne.append("0*")
            else:
                ligne.append(str(quantites[i][j]))
        cellules.append(ligne)

    afficher_grille(
        titre,
        noms_lignes,
        noms_colonnes,
        cellules,
        colonne_droite=provisions,
        ligne_bas=commandes,
    )


def afficher_couts_potentiels(couts_potentiels):
    """Affiche la table des coûts potentiels E(P_i) - E(C_j)."""
    n = len(couts_potentiels)
    m = len(couts_potentiels[0])
    afficher_grille(
        "Table des couts potentiels",
        [f"P{i + 1}" for i in range(n)],
        [f"C{j + 1}" for j in range(m)],
        [[str(couts_potentiels[i][j]) for j in range(m)] for i in range(n)],
    )


def afficher_couts_marginaux(couts_marginaux):
    """Affiche la table des coûts marginaux."""
    n = len(couts_marginaux)
    m = len(couts_marginaux[0])
    afficher_grille(
        "Table des couts marginaux",
        [f"P{i + 1}" for i in range(n)],
        [f"C{j + 1}" for j in range(m)],
        [[str(couts_marginaux[i][j]) for j in range(m)] for i in range(n)],
    )
