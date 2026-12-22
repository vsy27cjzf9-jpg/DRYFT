#include <stdio.h>
#include <inttypes.h>

#include "../telemetry_c/telemetry.h"

int main(void) {

    uint8_t trame[DRYFT_TAILLE_TRAME] = {
        0x44, 0x52, 0x01, 0x01,
        0x01, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x80, 0xBD, 0x29, 0x6B,
        0x00, 0x00, 0x00, 0x00,
        0x54, 0xA6, 0x00, 0x00,
        0xFC, 0x21,
        0x66, 0x08,
        0x90, 0x1A,
        0x8C, 0x23,
        0x18, 0x4A, 0x00, 0x02,
        0x58, 0x30, 0x8C, 0xFF,
        0x50, 0x30, 0x33, 0x30, 0x30,
        0xD8, 0x60
    };

    DonneesTelemetrie donnees;

    ResultatDecodage resultat = dryft_decoder(
        trame,
        sizeof(trame),
        &donnees
    );

    if (resultat != DRYFT_OK) {
        printf("Erreur de decodage : %d\n", resultat);
        return 1;
    }

    printf("==============================\n");
    printf("     DRYFT - TELEMETRIE\n");
    printf("==============================\n");

    printf("Vehicule ID : %" PRIu64 "\n",
           donnees.vehicule_id);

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

    printf("Latitude    : %.6f\n",
           donnees.latitude);

    printf("Longitude   : %.6f\n",
           donnees.longitude);

    printf("Code defaut : %s\n",
           donnees.code_defaut);

    printf("\nTEST 1 PASSED: Decodage\n");

    /* Corrupt a byte to test CRC detection */
    trame[20] ^= 1;

    resultat = dryft_decoder(
        trame,
        sizeof(trame),
        &donnees
    );

    if (resultat != DRYFT_CRC_INVALIDE) {
        printf("TEST 2 FAILED\n");
        return 1;
    }

    printf("TEST 2 PASSED: Detection CRC\n");

    return 0;
}