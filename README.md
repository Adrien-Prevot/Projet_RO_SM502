# Projet de Recherche Opérationnelle — SM502 (EFREI)

## Organisation du projet
- `programme_principal.py` : menu interactif pour tester un problème (1 à 24) en Nord-Ouest ou Balas-Hammer.
- `generer_traces.py` : génère automatiquement les 48 traces d'exécution dans `traces/`.
- `etude_complexite.py` : lance les benchmarks aléatoires et génère les graphiques dans `resultats_complexite/`.
- `modules/` :
  - `lecture_donnees.py` : lecture des fichiers `.txt` dans `donnees/`.
  - `affichage.py` : affichage aligné des tableaux.
  - `methodes_initiales.py` : Nord-Ouest, Balas-Hammer et coût total.
  - `graphe_parcours.py` : détection de cycle (BFS), maximisation sur cycle, connexité (BFS) et réparation.
  - `marche_pied.py` : calcul des potentiels, coûts marginaux et résolution complète.
- `donnees/` : les 24 fichiers `pb01.txt` à `pb24.txt`.
- `traces/` : les 48 traces générées.
