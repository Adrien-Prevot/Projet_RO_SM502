import argparse
import csv
import os
import numpy as np
import matplotlib.pyplot as plt


def charger_csv(chemin_csv):
    """
    Charge un fichier CSV de mesures de complexité (lignes potentiellement
    non triées et nombre d'essais variable selon n).
    Retourne un dictionnaire trié par taille n croissante :
      { n: {"theta_NO": np.ndarray, "theta_BH": np.ndarray,
            "t_NO": np.ndarray, "t_BH": np.ndarray,
            "tot_NO": np.ndarray, "tot_BH": np.ndarray,
            "nb_essais": int} }
    """
    brut = {}
    with open(chemin_csv, "r", newline="", encoding="utf-8") as f:
        lecteur = csv.DictReader(f)
        for ligne in lecteur:
            n = int(ligne["n"])
            th_no = float(ligne["theta_NO"])
            th_bh = float(ligne["theta_BH"])
            t_no = float(ligne["t_NO"])
            t_bh = float(ligne["t_BH"])

            bucket = brut.setdefault(
                n, {"theta_NO": [], "theta_BH": [], "t_NO": [], "t_BH": []}
            )
            bucket["theta_NO"].append(th_no)
            bucket["theta_BH"].append(th_bh)
            bucket["t_NO"].append(t_no)
            bucket["t_BH"].append(t_bh)

    donnees = {}
    for n in sorted(brut.keys()):
        b = brut[n]
        th_no = np.array(b["theta_NO"], dtype=np.float64)
        th_bh = np.array(b["theta_BH"], dtype=np.float64)
        t_no = np.array(b["t_NO"], dtype=np.float64)
        t_bh = np.array(b["t_BH"], dtype=np.float64)
        donnees[n] = {
            "theta_NO": th_no,
            "theta_BH": th_bh,
            "t_NO": t_no,
            "t_BH": t_bh,
            "tot_NO": th_no + t_no,
            "tot_BH": th_bh + t_bh,
            "nb_essais": len(th_no),
        }
    return donnees


def estimer_exposant_loglog(tailles, moyennes):
    """
    Estime l'exposant k de O(n^k) par régression linéaire en échelle log-log
    sur les points strictement positifs (avec au moins 2 points).
    """
    xs, ys = [], []
    for n, m in zip(tailles, moyennes):
        if n > 0 and m > 0:
            xs.append(np.log(n))
            ys.append(np.log(m))
    if len(xs) < 2:
        return None
    pente, _ = np.polyfit(xs, ys, 1)
    return float(pente)


def afficher_resume_moyennes(donnees):
    """Affiche dans la console la moyenne par palier n et le nombre d'essais."""
    print("\n=== Résumé des moyennes par taille n ===")
    for n, d in donnees.items():
        print(
            f"n={n:<6d} (N={d['nb_essais']:<3d} essais) | "
            f"moy(theta_NO)={np.mean(d['theta_NO']):.6e}s | "
            f"moy(theta_BH)={np.mean(d['theta_BH']):.6e}s | "
            f"moy(t_NO)={np.mean(d['t_NO']):.6e}s | "
            f"moy(t_BH)={np.mean(d['t_BH']):.6e}s | "
            f"moy(tot_NO)={np.mean(d['tot_NO']):.6e}s | "
            f"moy(tot_BH)={np.mean(d['tot_BH']):.6e}s"
        )


def generer_graphes(donnees, dossier_sortie, prefixe):
    """Génère les figures d'étude de complexité à partir des moyennes par n."""
    os.makedirs(dossier_sortie, exist_ok=True)
    tailles = sorted(donnees.keys())
    labels_n = [f"{n}\n(N={donnees[n]['nb_essais']})" for n in tailles]

    cles_series = [
        ("theta_NO", r"$\theta_{NO}(n)$ — Nord-Ouest"),
        ("theta_BH", r"$\theta_{BH}(n)$ — Balas-Hammer"),
        ("t_NO", r"$t_{NO}(n)$ — Marche-pied (depuis NO)"),
        ("t_BH", r"$t_{BH}(n)$ — Marche-pied (depuis BH)"),
        ("tot_NO", r"$(\theta_{NO} + t_{NO})(n)$ — Total NO"),
        ("tot_BH", r"$(\theta_{BH} + t_{BH})(n)$ — Total BH"),
    ]

    # 1. Nuages de points + courbes de moyennes par n (6 sous-figures)
    fig, axes = plt.subplots(3, 2, figsize=(13, 14))
    for ax, (cle, titre) in zip(axes.flat, cles_series):
        pts_x, pts_y, moy_y = [], [], []
        for n in tailles:
            vals = donnees[n][cle]
            pts_x.extend([n] * len(vals))
            pts_y.extend(vals)
            moy_y.append(float(np.mean(vals)))

        ax.scatter(pts_x, pts_y, s=14, alpha=0.35, color="#4C72B0", label="Essais individuels")
        ax.plot(tailles, moy_y, color="#C44E52", marker="o", linewidth=2.2, label="Moyenne par n")
        ax.set_xscale("log")
        ax.set_xticks(tailles)
        ax.set_xticklabels([str(n) for n in tailles], rotation=25)
        ax.set_title(titre)
        ax.set_xlabel("Taille n (échelle log)")
        ax.set_ylabel("Temps (s)")
        ax.grid(True, which="both", linestyle="--", alpha=0.4)
        ax.legend(loc="best", fontsize=8)

    plt.suptitle(f"Moyennes et dispersion par taille n — {prefixe}", fontsize=13)
    plt.tight_layout(rect=[0, 0, 1, 0.97])
    chemin_1 = os.path.join(dossier_sortie, f"{prefixe}_moyennes_nuages.png")
    plt.savefig(chemin_1, dpi=150)
    plt.close()

    # 2. Courbes des moyennes en échelle log-log + exposant empirique k
    plt.figure(figsize=(10, 6.5))
    for cle, titre in cles_series:
        moy_y = [float(np.mean(donnees[n][cle])) for n in tailles]
        k = estimer_exposant_loglog(tailles, moy_y)
        moy_pos = [v if v > 0 else 1e-9 for v in moy_y]
        label_k = f" (k ≈ {k:.2f})" if k is not None else ""
        plt.loglog(tailles, moy_pos, marker="o", linewidth=2, label=f"{titre}{label_k}")

    plt.xticks(tailles, [str(n) for n in tailles])
    plt.title(f"Évolution des temps moyens en échelle log-log — {prefixe}")
    plt.xlabel("Taille n (échelle log)")
    plt.ylabel("Temps moyen (s, échelle log)")
    plt.grid(True, which="both", linestyle="--", alpha=0.4)
    plt.legend(loc="best", fontsize=8.5)
    plt.tight_layout()
    chemin_2 = os.path.join(dossier_sortie, f"{prefixe}_loglog_moyennes.png")
    plt.savefig(chemin_2, dpi=150)
    plt.close()

    # 3. Ratio moyen (theta_NO + t_NO) / (theta_BH + t_BH) par taille n
    plt.figure(figsize=(10, 5.5))
    ratio_pts_x, ratio_pts_y, ratio_moy = [], [], []
    for n in tailles:
        tot_no = donnees[n]["tot_NO"]
        tot_bh = donnees[n]["tot_BH"]
        valides = tot_bh > 0
        ratios = np.where(valides, tot_no / np.where(valides, tot_bh, np.nan), np.nan)
        ratios_propres = ratios[~np.isnan(ratios)]
        ratio_pts_x.extend([n] * len(ratios_propres))
        ratio_pts_y.extend(ratios_propres)
        ratio_moy.append(float(np.mean(ratios_propres)) if len(ratios_propres) > 0 else np.nan)

    plt.scatter(ratio_pts_x, ratio_pts_y, s=16, alpha=0.35, color="#4C72B0", label="Ratio par essai")
    plt.plot(tailles, ratio_moy, color="#C44E52", marker="o", linewidth=2.2, label="Ratio moyen par n")
    plt.axhline(1.0, color="black", linestyle="--", linewidth=1, label="Égalité (ratio = 1)")
    plt.xscale("log")
    plt.xticks(tailles, [str(n) for n in tailles])
    plt.title(r"Ratio moyen $(\theta_{NO} + t_{NO}) / (\theta_{BH} + t_{BH})$ par taille $n$ — " + prefixe)
    plt.xlabel("Taille n (échelle log)")
    plt.ylabel("Ratio NO / BH")
    plt.grid(True, which="both", linestyle="--", alpha=0.4)
    plt.legend(loc="best")
    plt.tight_layout()
    chemin_3 = os.path.join(dossier_sortie, f"{prefixe}_ratio_NO_BH.png")
    plt.savefig(chemin_3, dpi=150)
    plt.close()

    print(f"\nGraphiques enregistrés dans '{dossier_sortie}' :")
    print(f"  - {chemin_1}")
    print(f"  - {chemin_2}")
    print(f"  - {chemin_3}")
    print(f"Paliers pris en compte : {', '.join(labels_n).replace(chr(10), ' ')}")


def main():
    parser = argparse.ArgumentParser(
        description="Analyse les moyennes de complexité par taille n depuis un CSV."
    )
    parser.add_argument(
        "fichier_csv",
        help="Chemin relatif vers le fichier CSV (ex. resultats_c.csv)",
    )
    parser.add_argument(
        "-o",
        "--sortie",
        default="graphes_complexite",
        help="Dossier de sortie pour les images (défaut: graphes_complexite)",
    )
    args = parser.parse_args()

    chemin_relatif = args.fichier_csv
    if not os.path.isfile(chemin_relatif):
        raise FileNotFoundError(f"Fichier introuvable : {chemin_relatif}")

    prefixe = os.path.splitext(os.path.basename(chemin_relatif))[0]
    donnees = charger_csv(chemin_relatif)
    afficher_resume_moyennes(donnees)
    generer_graphes(donnees, args.sortie, prefixe)


if __name__ == "__main__":
    main()