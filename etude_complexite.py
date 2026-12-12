"""
Étude expérimentale de la complexité (§ 3.3 du sujet).

Pour chaque taille n dans [10, 40, 100, 400, 1000, 4000, 10000], on génère
100 problèmes carrés aléatoires équilibrés et on mesure les temps d'exécution :
  - theta_NO(n) : construction de la solution initiale Nord-Ouest
  - theta_BH(n) : construction de la solution initiale Balas-Hammer
  - t_NO(n)     : résolution par marche-pied en partant de Nord-Ouest
  - t_BH(n)     : résolution par marche-pied en partant de Balas-Hammer

Note technique :
  Le sujet cite time.clock(), supprimé depuis Python 3.8.
  Sous Windows, time.process_time() a un pas d'horloge de ~15,6 ms (trop imprécis
  pour n = 10 où il renvoie 0.0 s). On utilise donc time.perf_counter() (haute
  précision), sur un PC dédié sans autres programmes lourds en parallèle.
"""

import argparse
import csv
import os
import time
from collections import deque

import matplotlib.pyplot as plt
import numpy as np

# Paramètres officiels demandés dans l'énoncé
TAILLES_N_DEFAUT = [10, 40, 100, 400, 1000, 4000, 10000]
NB_ESSAIS_DEFAUT = 100

DOSSIER_RESULTATS = os.path.join(
    os.path.dirname(os.path.abspath(__file__)), "resultats_complexite"
)


def generer_probleme_aleatoire(n, generateur):
    """
    Génère un problème carré n x n équilibré selon le protocole § 3.3.1 :
      - matrice de coûts a_{i,j} aléatoires entre 1 et 100 inclus
      - matrice temp aléatoire entre 1 et 100 inclus, dont les sommes par ligne
        donnent les provisions P_i et les sommes par colonne donnent les commandes C_j.
    """
    couts = generateur.integers(1, 101, size=(n, n), dtype=np.int32)
    temp = generateur.integers(1, 101, size=(n, n), dtype=np.int32)
    provisions = temp.sum(axis=1, dtype=np.int64)
    commandes = temp.sum(axis=0, dtype=np.int64)
    return couts, provisions, commandes


def nord_ouest_rapide(provisions, commandes):
    """
    Même algorithme que methode_nord_ouest(), mais sans affichage et en ne stockant
    que les arêtes actives dans un dictionnaire 'flux' {(i, j): quantite}.
    Cela évite d'allouer une matrice n x n de booléens quand n devient grand.
    """
    n = len(provisions)
    prov = provisions.copy()
    cmd = commandes.copy()
    flux = {}

    i, j = 0, 0
    while i < n and j < n:
        q = int(min(prov[i], cmd[j]))
        flux[(i, j)] = q
        prov[i] -= q
        cmd[j] -= q

        if prov[i] == 0 and cmd[j] == 0:
            i += 1
            j += 1
        elif prov[i] == 0:
            i += 1
        else:
            j += 1
    return flux


def balas_hammer_rapide(couts, provisions, commandes):
    """
    Même algorithme que methode_balas_hammer(), mais optimisé pour les grandes matrices :
    on trie les coûts de chaque ligne et de chaque colonne une seule fois au début
    avec NumPy, ce qui évite de reparcourir toute la matrice à chaque étape.
    """
    n = len(provisions)
    prov = provisions.copy()
    cmd = commandes.copy()
    flux = {}

    lignes_act = [True] * n
    cols_act = [True] * n
    nb_lignes_act = n
    nb_cols_act = n

    # Pré-tri des indices par coût croissant (calculé une seule fois en C par NumPy)
    ordre_lignes = np.argsort(couts, axis=1, kind="mergesort")
    ordre_cols = np.argsort(couts, axis=0, kind="mergesort")

    def deux_min_ligne(i):
        """Retourne (penalite, indice_meilleure_colonne, cout_min) pour la ligne i."""
        p1 = p2 = -1
        for col in ordre_lignes[i]:
            col = int(col)
            if cols_act[col]:
                if p1 == -1:
                    p1 = col
                else:
                    p2 = col
                    break
        if p2 == -1:
            return int(couts[i, p1]), p1, int(couts[i, p1])
        return int(couts[i, p2] - couts[i, p1]), p1, int(couts[i, p1])

    def deux_min_col(j):
        """Retourne (penalite, indice_meilleure_ligne, cout_min) pour la colonne j."""
        p1 = p2 = -1
        for lig in ordre_cols[:, j]:
            lig = int(lig)
            if lignes_act[lig]:
                if p1 == -1:
                    p1 = lig
                else:
                    p2 = lig
                    break
        if p2 == -1:
            return int(couts[p1, j]), p1, int(couts[p1, j])
        return int(couts[p2, j] - couts[p1, j]), p1, int(couts[p1, j])

    while nb_lignes_act > 0 and nb_cols_act > 0:
        # S'il ne reste qu'une seule ligne ou colonne active, on complète par coûts croissants
        if nb_lignes_act == 1 or nb_cols_act == 1:
            act_i = [i for i in range(n) if lignes_act[i]]
            act_j = [j for j in range(n) if cols_act[j]]
            restants = sorted((int(couts[i, j]), i, j) for i in act_i for j in act_j)
            for _, i, j in restants:
                if lignes_act[i] and cols_act[j]:
                    q = int(min(prov[i], cmd[j]))
                    flux[(i, j)] = q
                    prov[i] -= q
                    cmd[j] -= q
                    if prov[i] == 0:
                        lignes_act[i] = False
                        nb_lignes_act -= 1
                    if cmd[j] == 0:
                        cols_act[j] = False
                        nb_cols_act -= 1
            break

        # Recherche de la ligne ou colonne de pénalité maximale (départage par capacité)
        pen_max = -1
        meilleur_cap = -1
        meilleur_neg_cout = -10**9
        meilleure_case = None

        for i in range(n):
            if not lignes_act[i]:
                continue
            pen, j_min, c_min = deux_min_ligne(i)
            cap = int(min(prov[i], cmd[j_min]))
            cle = (pen, cap, -c_min)
            if cle > (pen_max, meilleur_cap, meilleur_neg_cout):
                pen_max, meilleur_cap, meilleur_neg_cout = cle
                meilleure_case = (i, j_min)

        for j in range(n):
            if not cols_act[j]:
                continue
            pen, i_min, c_min = deux_min_col(j)
            cap = int(min(prov[i_min], cmd[j]))
            cle = (pen, cap, -c_min)
            if cle > (pen_max, meilleur_cap, meilleur_neg_cout):
                pen_max, meilleur_cap, meilleur_neg_cout = cle
                meilleure_case = (i_min, j)

        # Affectation sur la case choisie et mise à jour des lignes/colonnes épuisées
        i_sel, j_sel = meilleure_case
        q = int(min(prov[i_sel], cmd[j_sel]))
        flux[(i_sel, j_sel)] = q
        prov[i_sel] -= q
        cmd[j_sel] -= q
        if prov[i_sel] == 0:
            lignes_act[i_sel] = False
            nb_lignes_act -= 1
        if cmd[j_sel] == 0:
            cols_act[j_sel] = False
            nb_cols_act -= 1

    return flux


def _construire_voisins(flux, n):
    """Construit la liste d'adjacence (sommets 0..n-1 = P, n..2n-1 = C) depuis le dictionnaire."""
    voisins = [set() for _ in range(2 * n)]
    for i, j in flux:
        voisins[i].add(n + j)
        voisins[n + j].add(i)
    return voisins


def _trouver_cycle_depuis(voisins, depart, cible, n):
    """
    Parcours en largeur (BFS) entre 'depart' et 'cible' dans l'arbre couvrant
    pour retrouver l'unique chemin qui forme le cycle lors de l'ajout d'une arête.
    """
    parent = {depart: -1}
    file = deque([depart])
    while file:
        u = file.popleft()
        if u == cible:
            break
        for v in voisins[u]:
            if v not in parent:
                parent[v] = u
                file.append(v)

    # Remontée des parents pour reconstituer la suite d'arêtes du chemin
    chemin = []
    courant = cible
    while courant != -1:
        chemin.append(courant)
        courant = parent[courant]
    chemin.reverse()

    aretes = []
    for k in range(len(chemin) - 1):
        u, v = chemin[k], chemin[k + 1]
        aretes.append((u, v - n) if u < n else (v, u - n))
    return aretes


def _reparer_arbre(couts, flux, voisins, n, exclues):
    """
    Teste la connexité par BFS ; s'il y a plusieurs composantes, relie les composantes
    avec des arêtes fictives (flux 0) classées par coûts croissants (Union-Find).
    """
    visite = [False] * (2 * n)
    num_comp = [0] * (2 * n)
    nb_comp = 0

    for s in range(2 * n):
        if not visite[s]:
            file = deque([s])
            visite[s] = True
            while file:
                u = file.popleft()
                num_comp[u] = nb_comp
                for v in voisins[u]:
                    if not visite[v]:
                        visite[v] = True
                        file.append(v)
            nb_comp += 1

    if nb_comp <= 1:
        return []

    # Structure Union-Find pour fusionner les composantes rapidement
    racine = list(range(nb_comp))

    def trouver_racine(x):
        while racine[x] != x:
            racine[x] = racine[racine[x]]
            x = racine[x]
        return x

    ajoutees = []
    ordre_plat = np.argsort(couts, axis=None, kind="mergesort")
    comp_restantes = nb_comp

    # On ajoute les arêtes les moins chères reliant deux composantes différentes
    for pos in ordre_plat:
        i = int(pos // n)
        j = int(pos % n)
        if (i, j) in flux or (i, j) in exclues:
            continue
        r1 = trouver_racine(num_comp[i])
        r2 = trouver_racine(num_comp[n + j])
        if r1 != r2:
            racine[r2] = r1
            flux[(i, j)] = 0
            voisins[i].add(n + j)
            voisins[n + j].add(i)
            ajoutees.append((i, j))
            comp_restantes -= 1
            if comp_restantes == 1:
                break

    # Sécurité si les exclusions empêchaient de tout relier
    if comp_restantes > 1 and exclues:
        for pos in ordre_plat:
            i = int(pos // n)
            j = int(pos % n)
            if (i, j) in flux:
                continue
            r1 = trouver_racine(num_comp[i])
            r2 = trouver_racine(num_comp[n + j])
            if r1 != r2:
                racine[r2] = r1
                flux[(i, j)] = 0
                voisins[i].add(n + j)
                voisins[n + j].add(i)
                ajoutees.append((i, j))
                comp_restantes -= 1
                if comp_restantes == 1:
                    break

    return ajoutees


def marche_pied_rapide(couts, flux_initial):
    """
    Version silencieuse et rapide du marche-pied avec potentiel :
    utilise les listes d'adjacence pour les BFS et NumPy pour les coûts marginaux.
    """
    n = couts.shape[0]
    flux = dict(flux_initial)
    voisins = _construire_voisins(flux, n)
    exclues = set()

    for _ in range(10 * n + 100):
        # 1. Garantir que la proposition forme bien un arbre couvrant
        ajoutees = _reparer_arbre(couts, flux, voisins, n, exclues)

        # 2. Calculer les potentiels E(P_i) et E(C_j) par BFS (avec E(P1) = 0)
        pot_p = np.empty(n, dtype=np.int64)
        pot_c = np.empty(n, dtype=np.int64)
        visite = [False] * (2 * n)
        pot_p[0] = 0
        visite[0] = True
        file = deque([0])

        while file:
            u = file.popleft()
            for v in voisins[u]:
                if not visite[v]:
                    visite[v] = True
                    if u < n:
                        j = v - n
                        pot_c[j] = pot_p[u] - int(couts[u, j])
                    else:
                        j = u - n
                        pot_p[v] = pot_c[j] + int(couts[v, j])
                    file.append(v)

        # 3. Calcul vectorisé des coûts marginaux et recherche du minimum
        couts_marg = couts - (pot_p[:, None] - pot_c[None, :])
        idx_min = int(np.argmin(couts_marg))
        i_in, j_in = divmod(idx_min, n)

        # Si le plus petit coût marginal est >= 0, la solution est optimale
        if int(couts_marg[i_in, j_in]) >= 0:
            break

        # 4. Trouver le cycle créé par (i_in, j_in) et maximiser delta dessus
        chemin_aretes = _trouver_cycle_depuis(voisins, i_in, n + j_in, n)
        cycle = [(i_in, j_in)] + chemin_aretes
        cases_plus = cycle[0::2]
        cases_moins = cycle[1::2]

        delta = min(flux[e] for e in cases_moins)
        flux[(i_in, j_in)] = 0
        voisins[i_in].add(n + j_in)
        voisins[n + j_in].add(i_in)

        for e in cases_plus:
            flux[e] += delta
        for e in cases_moins:
            flux[e] -= delta
            if flux[e] == 0:
                del flux[e]
                ei, ej = e
                voisins[ei].discard(n + ej)
                voisins[n + ej].discard(ei)

        # 5. Gestion du cas particulier delta = 0 (§ 2.3.2)
        if delta == 0 and ajoutees:
            for ai, aj in ajoutees:
                if (ai, aj) != (i_in, j_in) and (ai, aj) in flux:
                    del flux[(ai, aj)]
                    voisins[ai].discard(n + aj)
                    voisins[n + aj].discard(ai)
                    exclues.add((ai, aj))
        elif delta > 0:
            exclues.clear()


def lancer_etude(tailles_n, nb_essais, graine=42):
    """
    Exécute les tirages aléatoires pour chaque taille n, enregistre tous les temps
    dans resultats_temps.csv à chaque essai, puis génère les graphiques.
    """
    os.makedirs(DOSSIER_RESULTATS, exist_ok=True)
    chemin_csv = os.path.join(DOSSIER_RESULTATS, "resultats_temps.csv")

    generateur = np.random.default_rng(graine)
    resultats = []

    with open(chemin_csv, "w", newline="", encoding="utf-8") as f_csv:
        ecrivain = csv.writer(f_csv)
        ecrivain.writerow(["n", "essai", "theta_NO", "theta_BH", "t_NO", "t_BH"])
        f_csv.flush()

        for n in tailles_n:
            print(f"\n--- Taille n = {n} ({nb_essais} tirages) ---", flush=True)
            for k in range(1, nb_essais + 1):
                couts, provisions, commandes = generer_probleme_aleatoire(n, generateur)

                # Mesure 1 : Nord-Ouest seul
                t0 = time.perf_counter()
                flux_no = nord_ouest_rapide(provisions, commandes)
                theta_no = time.perf_counter() - t0

                # Mesure 2 : Balas-Hammer seul
                t0 = time.perf_counter()
                flux_bh = balas_hammer_rapide(couts, provisions, commandes)
                theta_bh = time.perf_counter() - t0

                # Mesure 3 : Marche-pied à partir de Nord-Ouest
                t0 = time.perf_counter()
                marche_pied_rapide(couts, flux_no)
                t_no = time.perf_counter() - t0

                # Mesure 4 : Marche-pied à partir de Balas-Hammer
                t0 = time.perf_counter()
                marche_pied_rapide(couts, flux_bh)
                t_bh = time.perf_counter() - t0

                ligne = (n, k, theta_no, theta_bh, t_no, t_bh)
                resultats.append(ligne)
                ecrivain.writerow(ligne)
                f_csv.flush()

                if k % 5 == 0 or k == nb_essais:
                    print(
                        f"  n={n} : essai {k}/{nb_essais} "
                        f"(theta_NO={theta_no:.4f}s, theta_BH={theta_bh:.4f}s, "
                        f"t_NO={t_no:.4f}s, t_BH={t_bh:.4f}s)",
                        flush=True,
                    )

            max_no = max(r[2] + r[4] for r in resultats if r[0] == n)
            max_bh = max(r[3] + r[5] for r in resultats if r[0] == n)
            print(
                f"  Termine pour n={n} | pire total NO={max_no:.4f}s | pire total BH={max_bh:.4f}s",
                flush=True,
            )

    tracer_graphiques(chemin_csv)


def tracer_graphiques(chemin_csv):
    """
    Lit le fichier CSV des mesures et produit les 3 figures demandées (§ 3.3.3 à 3.3.5) :
      1. nuages_et_pires_cas.png : 6 nuages de points + enveloppe supérieure (max)
      2. enveloppes_loglog.png   : pires cas en échelle log-log pour lire la classe O(n^k)
      3. comparaison_NO_vs_BH.png : ratio (t_NO + theta_NO) / (t_BH + theta_BH)
    """
    donnees = {}
    with open(chemin_csv, "r", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            n = int(row["n"])
            donnees.setdefault(n, []).append(
                (
                    float(row["theta_NO"]),
                    float(row["theta_BH"]),
                    float(row["t_NO"]),
                    float(row["t_BH"]),
                )
            )

    tailles = sorted(donnees.keys())
    series = {
        "theta_NO": ([], []),
        "theta_BH": ([], []),
        "t_NO": ([], []),
        "t_BH": ([], []),
        "total_NO": ([], []),
        "total_BH": ([], []),
    }
    ratios_pts_x, ratios_pts_y, ratios_max = [], [], []

    # Regroupement des données par série et calcul du ratio NO / BH
    for n in tailles:
        vals = donnees[n]
        th_no = [v[0] for v in vals]
        th_bh = [v[1] for v in vals]
        t_no = [v[2] for v in vals]
        t_bh = [v[3] for v in vals]
        tot_no = [v[0] + v[2] for v in vals]
        tot_bh = [v[1] + v[3] for v in vals]

        correspondance = {
            "theta_NO": th_no,
            "theta_BH": th_bh,
            "t_NO": t_no,
            "t_BH": t_bh,
            "total_NO": tot_no,
            "total_BH": tot_bh,
        }
        for nom, arr in correspondance.items():
            series[nom][0].extend([n] * len(arr))
            series[nom][1].extend(arr)

        ratios = [
            tot_no[i] / tot_bh[i] if tot_bh[i] > 0 else np.nan
            for i in range(len(vals))
        ]
        ratios_pts_x.extend([n] * len(ratios))
        ratios_pts_y.extend(ratios)
        valides = [r for r in ratios if not np.isnan(r)]
        ratios_max.append(max(valides) if valides else np.nan)

    # Graphique 1 : les 6 nuages de points et leurs enveloppes supérieures
    fig, axes = plt.subplots(3, 2, figsize=(12, 13))
    titres = {
        "theta_NO": r"$\theta_{NO}(n)$ (Nord-Ouest)",
        "theta_BH": r"$\theta_{BH}(n)$ (Balas-Hammer)",
        "t_NO": r"$t_{NO}(n)$ (Marche-pied depuis NO)",
        "t_BH": r"$t_{BH}(n)$ (Marche-pied depuis BH)",
        "total_NO": r"$(\theta_{NO} + t_{NO})(n)$",
        "total_BH": r"$(\theta_{BH} + t_{BH})(n)$",
    }

    for ax, (nom, (xs, ys)) in zip(axes.flat, series.items()):
        ax.scatter(xs, ys, s=10, alpha=0.45, label="Tirages")
        max_par_n = [max(y for x, y in zip(xs, ys) if x == n) for n in tailles]
        ax.plot(tailles, max_par_n, color="red", marker="o", linewidth=2, label="Pire des cas (max)")
        ax.set_xscale("log")
        ax.set_title(titres[nom])
        ax.set_xlabel("n (echelle log)")
        ax.set_ylabel("Temps (s)")
        ax.grid(True, which="both", linestyle="--", alpha=0.4)
        ax.legend()

    plt.tight_layout()
    plt.savefig(os.path.join(DOSSIER_RESULTATS, "nuages_et_pires_cas.png"), dpi=150)
    plt.close()

    # Graphique 2 : enveloppes supérieures en log-log (la pente donne l'exposant k de O(n^k))
    plt.figure(figsize=(9, 6))
    for nom, (xs, ys) in series.items():
        max_par_n = [max(y for x, y in zip(xs, ys) if x == n) for n in tailles]
        max_positif = [v if v > 0 else 1e-6 for v in max_par_n]
        plt.loglog(tailles, max_positif, marker="o", linewidth=2, label=titres[nom])
    plt.title("Pires cas en echelle log-log")
    plt.xlabel("n")
    plt.ylabel("Temps max (s)")
    plt.grid(True, which="both", linestyle="--", alpha=0.4)
    plt.legend()
    plt.tight_layout()
    plt.savefig(os.path.join(DOSSIER_RESULTATS, "enveloppes_loglog.png"), dpi=150)
    plt.close()

    # Graphique 3 : comparaison des deux stratégies complètes NO vs BH
    plt.figure(figsize=(9, 5))
    plt.scatter(ratios_pts_x, ratios_pts_y, s=10, alpha=0.45, label="Ratios individuels")
    plt.plot(tailles, ratios_max, color="red", marker="o", linewidth=2, label="Ratio maximal")
    plt.axhline(1.0, color="black", linestyle="--", linewidth=1, label="Egalite (ratio = 1)")
    plt.xscale("log")
    plt.title(r"Comparaison : $(t_{NO} + \theta_{NO}) / (t_{BH} + \theta_{BH})$")
    plt.xlabel("n (echelle log)")
    plt.ylabel("Ratio")
    plt.grid(True, which="both", linestyle="--", alpha=0.4)
    plt.legend()
    plt.tight_layout()
    plt.savefig(os.path.join(DOSSIER_RESULTATS, "comparaison_NO_vs_BH.png"), dpi=150)
    plt.close()

    print(f"Graphiques enregistres dans '{DOSSIER_RESULTATS}'.")


if __name__ == "__main__":
    # Options en ligne de commande pour pouvoir tester par paliers (--n-max, --essais)
    parser = argparse.ArgumentParser(description="Etude de complexite SM502")
    parser.add_argument(
        "--essais",
        type=int,
        default=NB_ESSAIS_DEFAUT,
        help="Nombre de tirages par taille n (defaut: 100)",
    )
    parser.add_argument(
        "--n-max",
        type=int,
        default=10000,
        help="Taille n maximale a tester (defaut: 10000)",
    )
    args = parser.parse_args()

    tailles = [n for n in TAILLES_N_DEFAUT if n <= args.n_max]
    lancer_etude(tailles, args.essais)
