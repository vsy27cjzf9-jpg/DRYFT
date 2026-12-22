#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <string.h>
#include <time.h>

#include "../telemetry_c/simulateur.h"

int main(void) {

    uint8_t trame[DRYFT_TAILLE_TRAME];

    DonneesTelemetrie donnees;

    time_t maintenant = time(NULL);

    if (maintenant <= 0) {
        printf("Erreur : date invalide\n");
        return 1;
    }

    uint64_t debut = (uint64_t)maintenant;

    printf("====================================\n");
    printf("       DRYFT - SIMULATEUR OBD\n");
    printf("====================================\n");

    uint32_t i;
    for (i = 0; i < 6; i++) {

        ResultatDecodage resultat = dryft_simuler(
            1,
            debut,
            42580,
            i,
            trame
        );

        if (resultat != DRYFT_OK) {
            printf("Erreur generation : %d\n", resultat);
            return 1;
        }

        resultat = dryft_decoder(
            trame,
            sizeof(trame),
            &donnees
        );

        if (resultat != DRYFT_OK) {
            printf("Erreur decodage : %d\n", resultat);
            return 1;
        }

        if (donnees.kilometrage != 42580 + i ||
            donnees.timestamp != debut + i * 60 ||
            strcmp(
                donnees.code_defaut,
                i == 4 ? "P0300" : ""
            ) != 0) {

            printf("TEST FAILED\n");
            return 1;
        }

        printf("\n--- Releve %" PRIu32 " ---\n", i + 1);

        printf("Kilometrage : %" PRIu32 " km\n",
               donnees.kilometrage);

        printf("Vitesse     : %.2f km/h\n",
               donnees.vitesse);

        printf("Regime      : %u RPM\n",
               (unsigned)donnees.regime_moteur);

        printf("Carburant   : %.2f %%\n",
               donnees.carburant);

        printf("Temperature : %.2f C\n",
               donnees.temperature);

        printf("GPS         : %.6f, %.6f\n",
               donnees.latitude,
               donnees.longitude);

        printf("Diagnostic  : %s\n",
               donnees.code_defaut[0]
               ? donnees.code_defaut
               : "Aucun defaut");
    }

    printf("\nSUCCESS: 6/6 TRAMES VALIDEES\n");

    return 0;
}