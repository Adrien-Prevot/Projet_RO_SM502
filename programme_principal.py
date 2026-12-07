"""
Programme principal interactif du projet de Recherche Opérationnelle (SM502).
Permet de choisir un problème (1 à 24), de le résoudre pas à pas avec
Nord-Ouest ou Balas-Hammer puis le marche-pied, et d'afficher tout le déroulé.
"""

import os

from modules.affichage import afficher_matrice_couts, afficher_proposition
from modules.lecture_donnees import lire_probleme
from modules.marche_pied import resoudre_marche_pied
from modules.methodes_initiales import (
    calculer_cout_total,
    methode_balas_hammer,
    methode_nord_ouest,
)

# Chemin vers le dossier qui contient les 24 fichiers pb01.txt .. pb24.txt
DOSSIER_DONNEES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "donnees")


def resoudre_probleme(numero_pb, methode):
    """
    Résout un problème complet de A à Z :
      1. Lecture du fichier .txt correspondant dans donnees/
      2. Calcul de la proposition initiale (Nord-Ouest ou Balas-Hammer)
      3. Optimisation par la méthode du marche-pied avec potentiels
    Retourne le coût optimal final.
    """
    # Étape 1 : charger la matrice des coûts, les provisions et les commandes
    chemin = os.path.join(DOSSIER_DONNEES, f"pb{numero_pb:02d}.txt")
    n, m, couts, provisions, commandes = lire_probleme(chemin)

    print("############################################################")
    print(f"PROBLEME DE TRANSPORT N°{numero_pb} ({n} fournisseurs x {m} clients)")
    print(f"Methode initiale choisie : {'Nord-Ouest' if methode == 'NO' else 'Balas-Hammer'}")
    print("############################################################")

    afficher_matrice_couts(couts, provisions, commandes)

    # Étape 2 : construire la première proposition de transport
    if methode == "NO":
        quantites, base = methode_nord_ouest(provisions, commandes, afficher=True)
    else:
        quantites, base = methode_balas_hammer(couts, provisions, commandes, afficher=True)

    afficher_proposition(
        quantites, base, provisions, commandes, titre="Proposition initiale obtenue"
    )
    print(f"  Cout initial = {calculer_cout_total(couts, quantites)}")

    # Étape 3 : améliorer la proposition jusqu'à l'optimum avec le marche-pied
    _, _, cout_final, nb_iter = resoudre_marche_pied(
        couts, quantites, base, provisions, commandes, afficher=True
    )
    print(f"\nTermine en {nb_iter} iteration(s). Cout optimal = {cout_final}.")
    return cout_final


def lancer_menu():
    """
    Menu interactif en console (conforme au pseudo-code du sujet § 2.2) :
    l'utilisateur peut enchaîner autant de problèmes qu'il le souhaite.
    """
    print("=== Solveur de Probleme de Transport (SM502) ===")

    while True:
        # Demande du numéro de problème (ou 'q' pour quitter proprement)
        choix_pb = input(
            "\nChoisissez le numero du probleme a traiter (1 a 24, ou q pour quitter) : "
        ).strip()
        if choix_pb.lower() == "q":
            print("Fin du programme.")
            break

        # Vérification que la saisie est bien un entier entre 1 et 24
        if not choix_pb.isdigit() or not (1 <= int(choix_pb) <= 24):
            print("Numero invalide. Veuillez entrer un entier entre 1 et 24.")
            continue
        numero_pb = int(choix_pb)

        # Choix de l'algorithme pour la proposition initiale
        methode = ""
        while methode not in ("NO", "BH"):
            methode = (
                input("Choisissez l'algorithme initial (NO = Nord-Ouest, BH = Balas-Hammer) : ")
                .strip()
                .upper()
            )
            if methode not in ("NO", "BH"):
                print("Choix invalide. Tapez 'NO' ou 'BH'.")

        # Lancement de la résolution complète et affichage des tableaux
        resoudre_probleme(numero_pb, methode)

        # Proposition de continuer sur un autre problème
        continuer = (
            input("\nVoulez-vous tester un autre probleme de transport ? (o/n) : ")
            .strip()
            .lower()
        )
        if continuer not in ("o", "oui", "y", "yes"):
            print("Fin du programme.")
            break


if __name__ == "__main__":
    lancer_menu()
