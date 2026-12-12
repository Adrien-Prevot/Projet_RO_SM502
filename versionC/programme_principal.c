/*
 * Programme principal interactif du projet de Recherche Opérationnelle (SM502).
 * Permet de choisir un problème (1 à 24), de le résoudre pas à pas avec
 * Nord-Ouest ou Balas-Hammer puis le marche-pied, et d'afficher tout le déroulé.
 */
#include <ctype.h>
#include <string.h>

#include "modules/commun.h"
#include "modules/resolution.h"

#ifdef _WIN32
#include <windows.h>
#endif

/* Lit une ligne au clavier, sans le retour à la ligne ni les espaces autour.
 * Retourne 0 en fin d'entrée (Ctrl+D / Ctrl+Z). */
static int lire_ligne(const char *invite, char *buf, size_t taille) {
    printf("%s", invite);
    fflush(stdout);
    if (!fgets(buf, (int)taille, stdin)) return 0;
    char *debut = buf;
    while (isspace((unsigned char)*debut)) debut++;
    memmove(buf, debut, strlen(debut) + 1);
    size_t l = strlen(buf);
    while (l > 0 && isspace((unsigned char)buf[l - 1])) buf[--l] = '\0';
    return 1;
}

static void en_majuscules(char *s) {
    for (; *s; s++) *s = (char)toupper((unsigned char)*s);
}

static int est_entier(const char *s) {
    if (!*s) return 0;
    for (; *s; s++)
        if (!isdigit((unsigned char)*s)) return 0;
    return 1;
}

/*
 * Menu interactif en console (conforme au pseudo-code du sujet § 2.2) :
 * l'utilisateur peut enchaîner autant de problèmes qu'il le souhaite.
 */
int main(int argc, char **argv) {
    (void)argc;
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); /* pour afficher correctement le caractère ° */
#endif
    g_sortie = stdout;
    initialiser_chemins(argv[0]);
    char buf[256];

    printf("=== Solveur de Probleme de Transport (SM502) ===\n");
    for (;;) {
        if (!lire_ligne("\nChoisissez le numero du probleme a traiter (1 a 24, ou q pour quitter) : ",
                        buf, sizeof buf))
            break;
        if (!strcmp(buf, "q") || !strcmp(buf, "Q")) {
            printf("Fin du programme.\n");
            break;
        }
        if (!est_entier(buf) || strlen(buf) > 3 || atoi(buf) < 1 || atoi(buf) > 24) {
            printf("Numero invalide. Veuillez entrer un entier entre 1 et 24.\n");
            continue;
        }
        int numero_pb = atoi(buf);

        /* Choix de l'algorithme pour la proposition initiale */
        char methode[256] = "";
        while (strcmp(methode, "NO") && strcmp(methode, "BH")) {
            if (!lire_ligne("Choisissez l'algorithme initial (NO = Nord-Ouest, BH = Balas-Hammer) : ",
                            methode, sizeof methode))
                return 0;
            en_majuscules(methode);
            if (strcmp(methode, "NO") && strcmp(methode, "BH"))
                printf("Choix invalide. Tapez 'NO' ou 'BH'.\n");
        }

        resoudre_probleme(numero_pb, methode);
        fflush(stdout);

        if (!lire_ligne("\nVoulez-vous tester un autre probleme de transport ? (o/n) : ", buf,
                        sizeof buf))
            break;
        for (char *c = buf; *c; c++) *c = (char)tolower((unsigned char)*c);
        if (strcmp(buf, "o") && strcmp(buf, "oui") && strcmp(buf, "y") && strcmp(buf, "yes")) {
            printf("Fin du programme.\n");
            break;
        }
    }
    return 0;
}
