"""
Script automatique pour générer les 48 traces d'exécution demandées (§ 2.4) :
  - 24 problèmes avec Nord-Ouest   : <groupe>-<equipe>-trace<num>-no.txt
  - 24 problèmes avec Balas-Hammer : <groupe>-<equipe>-trace<num>-bh.txt

Ce script réutilise exactement resoudre_probleme() (donc les fonctions de modules/),
en redirigeant tout ce qui s'affiche normalement dans la console vers des fichiers .txt.
Il vérifie en plus que Nord-Ouest et Balas-Hammer trouvent le même optimum.
"""

import contextlib
import io
import os

from programme_principal import resoudre_probleme

# Identifiants utilisés pour nommer les fichiers de traces (modifiable ici)
GROUPE = "BDX"
EQUIPE = "1"

# Dossier de sortie où seront enregistrées les 48 traces
DOSSIER_TRACES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "traces")


def generer_toutes_les_traces():
    """
    Parcourt les 24 problèmes, exécute NO puis BH pour chacun,
    enregistre les traces console et contrôle l'égalité des coûts optimaux.
    """
    os.makedirs(DOSSIER_TRACES, exist_ok=True)
    tout_est_ok = True

    for num in range(1, 25):
        couts_finaux = {}

        # On lance successivement les deux méthodes initiales sur le même problème
        for methode, suffixe in (("NO", "no"), ("BH", "bh")):
            nom_fichier = f"{GROUPE}-{EQUIPE}-trace{num}-{suffixe}.txt"
            chemin_trace = os.path.join(DOSSIER_TRACES, nom_fichier)

            # On capture tout ce que print() affiche pour l'écrire dans le fichier trace
            tampon = io.StringIO()
            with contextlib.redirect_stdout(tampon):
                cout_opt = resoudre_probleme(num, methode)

            with open(chemin_trace, "w", encoding="utf-8") as fichier:
                fichier.write(tampon.getvalue())

            couts_finaux[methode] = cout_opt

        # Contrôle qualité : les deux méthodes doivent mener exactement au même coût minimal
        egal = couts_finaux["NO"] == couts_finaux["BH"]
        statut = "OK" if egal else "ECART!"
        if not egal:
            tout_est_ok = False

        print(
            f"Probleme {num:02d} : NO={couts_finaux['NO']} | "
            f"BH={couts_finaux['BH']} -> {statut}"
        )

    if tout_est_ok:
        print(f"\nSucces : les 48 traces ont ete generees dans '{DOSSIER_TRACES}'.")
    else:
        print("\nAttention : certains problemes presentent un ecart entre NO et BH.")


if __name__ == "__main__":
    generer_toutes_les_traces()
