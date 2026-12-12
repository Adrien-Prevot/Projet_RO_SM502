/*
 * Génère automatiquement les 48 traces d'exécution demandées (§ 2.4) :
 *   - 24 problèmes avec Nord-Ouest   : <groupe>-<equipe>-trace<num>-no.txt
 *   - 24 problèmes avec Balas-Hammer : <groupe>-<equipe>-trace<num>-bh.txt
 *
 * On réutilise exactement resoudre_probleme(), en redirigeant l'affichage
 * vers les fichiers .txt. On vérifie aussi que NO et BH trouvent le même optimum.
 *
 * Usage : generer_traces [groupe] [equipe]    (défaut : BDX 1)
 */
#include <string.h>
#include <sys/stat.h>

#include "modules/commun.h"
#include "modules/resolution.h"

#ifdef _WIN32
#include <direct.h>
#define CREER_DOSSIER(d) _mkdir(d)
#else
#define CREER_DOSSIER(d) mkdir(d, 0755)
#endif

int main(int argc, char **argv) {
    const char *groupe = argc > 1 ? argv[1] : "BDX";
    const char *equipe = argc > 2 ? argv[2] : "1";
    initialiser_chemins(argv[0]);
    CREER_DOSSIER("traces");

    int tout_ok = 1;
    for (int num = 1; num <= 24; num++) {
        int64_t couts[2];
        const char *methodes[2] = {"NO", "BH"}, *suffixes[2] = {"no", "bh"};
        for (int k = 0; k < 2; k++) {
            char chemin[512];
            snprintf(chemin, sizeof chemin, "traces/%s-%s-trace%d-%s.txt", groupe, equipe, num,
                     suffixes[k]);
            FILE *f = fopen(chemin, "w");
            if (!f) {
                fprintf(stderr, "Impossible de creer %s\n", chemin);
                return 1;
            }
            g_sortie = f;
            couts[k] = resoudre_probleme(num, methodes[k]);
            fclose(f);
            g_sortie = stdout;
        }
        int egal = couts[0] == couts[1] && couts[0] >= 0;
        if (!egal) tout_ok = 0;
        printf("Probleme %02d : NO=%" PRId64 " | BH=%" PRId64 " -> %s\n", num, couts[0], couts[1],
               egal ? "OK" : "ECART!");
    }
    if (tout_ok)
        printf("\nSucces : les 48 traces ont ete generees dans 'traces'.\n");
    else
        printf("\nAttention : certains problemes presentent un ecart entre NO et BH.\n");
    return tout_ok ? 0 : 1;
}
