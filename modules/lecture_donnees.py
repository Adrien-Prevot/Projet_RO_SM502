"""
Lecture des fichiers de données (.txt) et création d'une proposition de transport.
"""


def lire_probleme(chemin_fichier):
    """
    Lit un fichier .txt au format du projet :
      Ligne 1        : n m
      n lignes       : a_{i,1} ... a_{i,m} P_i
      Dernière ligne : C_1 ... C_m

    Retourne : (n, m, couts, provisions, commandes)
    """
    with open(chemin_fichier, "r", encoding="utf-8") as fichier:
        lignes = [ligne.strip() for ligne in fichier if ligne.strip()]

    n, m = map(int, lignes[0].split())

    couts = []
    provisions = []
    for i in range(1, n + 1):
        valeurs = list(map(int, lignes[i].split()))
        couts.append(valeurs[:m])
        provisions.append(valeurs[m])

    commandes = list(map(int, lignes[n + 1].split()))

    if sum(provisions) != sum(commandes):
        raise ValueError("Le probleme n'est pas equilibre (provisions != commandes).")

    return n, m, couts, provisions, commandes


def creer_proposition_vide(n, m):
    """
    Crée une proposition de transport vide :
      - quantites : matrice n x m des quantités transportées (mise à 0)
      - base      : matrice n x m de booléens (True si l'arête est dans la base,
                    même avec une quantité nulle).
    """
    quantites = [[0 for _ in range(m)] for _ in range(n)]
    base = [[False for _ in range(m)] for _ in range(n)]
    return quantites, base


def copier_proposition(quantites, base):
    """Retourne une copie indépendante de (quantites, base)."""
    return [ligne[:] for ligne in quantites], [ligne[:] for ligne in base]
