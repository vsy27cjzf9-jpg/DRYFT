#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#include "../telemetry_c/simulateur.h"

static int total = 0;
static int reussis = 0;

static void verifier(
    const char *nom,
    int condition
) {
    total++;

    if (condition) {
        reussis++;
        printf("[PASS] %s\n", nom);
    } else {
        printf("[FAIL] %s\n", nom);
    }
}

static void ecrire_le(
    uint8_t *destination,
    uint64_t valeur,
    size_t taille
) {
    size_t i;

    for (i = 0; i < taille; i++) {
        destination[i] =
            (uint8_t)(valeur >> (8 * i));
    }
}

static void recalculer_crc(uint8_t *trame) {

    uint16_t crc = dryft_crc16(trame, 45);

    ecrire_le(trame + 45, crc, 2);
}

static void tester_champ(
    const uint8_t *original,
    size_t position,
    size_t taille,
    uint64_t valeur,
    const char *nom
) {
    uint8_t trame[DRYFT_TAILLE_TRAME];

    DonneesTelemetrie donnees;

    memcpy(trame, original, sizeof(trame));

    ecrire_le(trame + position, valeur, taille);

    recalculer_crc(trame);

    verifier(
        nom,
        dryft_decoder(
            trame,
            sizeof(trame),
            &donnees
        ) == DRYFT_DONNEES_INVALIDES
    );
}

int main(void) {

    uint8_t original[DRYFT_TAILLE_TRAME];

    uint8_t trame[DRYFT_TAILLE_TRAME + 1];

    DonneesTelemetrie d;

    if (dryft_simuler(
        1,
        UINT64_C(1797897600),
        42580,
        0,
        original
    ) != DRYFT_OK) {

        printf("Erreur initialisation\n");

        return 1;
    }

    printf("DRYFT - TESTS DE VALIDATION\n");
    printf("=============================\n");

    // Test 1 : CRC reference

    verifier(
        "CRC-16 reference",
        dryft_crc16(
            (const uint8_t *)"123456789", 9
        ) == 0x29B1
    );

    // Test 2 : Null frame

    verifier(
        "Trame NULL",
        dryft_decoder(
            NULL,
            DRYFT_TAILLE_TRAME,
            &d
        ) == DRYFT_ARGUMENT_INVALIDE
    );

    // Test 3 : Null destination

    verifier(
        "Destination NULL",
        dryft_decoder(
            original,
            sizeof(original),
            NULL
        ) == DRYFT_ARGUMENT_INVALIDE
    );

    // Test 4 : Truncated frame

    verifier(
        "Trame incomplete",
        dryft_decoder(
            original,
            sizeof(original) - 1,
            &d
        ) == DRYFT_TAILLE_INVALIDE
    );

    // Test 5 : Oversized frame

    memcpy(trame, original, sizeof(original));

    trame[DRYFT_TAILLE_TRAME] = 0;

    verifier(
        "Trame trop longue",
        dryft_decoder(
            trame,
            sizeof(trame),
            &d
        ) == DRYFT_TAILLE_INVALIDE
    );

    // Test 6 : Invalid signature

    memcpy(trame, original, sizeof(original));

    trame[0] = 'X';

    verifier(
        "Signature invalide",
        dryft_decoder(
            trame, DRYFT_TAILLE_TRAME, &d
        ) == DRYFT_SIGNATURE_INVALIDE
    );

    // Test 7 : Unsupported version

    memcpy(trame, original, sizeof(original));

    trame[2] = 99;

    verifier(
        "Version non supportee",
        dryft_decoder(
            trame, DRYFT_TAILLE_TRAME, &d
        ) == DRYFT_VERSION_INVALIDE
    );

    // Test 8 : Corrupted data

    memcpy(trame, original, sizeof(original));

    trame[20] ^= 1;

    verifier(
        "Trame corrompue",
        dryft_decoder(
            trame, DRYFT_TAILLE_TRAME, &d
        ) == DRYFT_CRC_INVALIDE
    );

    // Tests 9 to 15 : Invalid fields with valid CRC

    tester_champ(
        original, 3, 1, 2,
        "Flags invalides"
    );

    tester_champ(
        original, 4, 8, 0,
        "Identifiant vehicule invalide"
    );

    tester_champ(
        original, 12, 8, 0,
        "Timestamp invalide"
    );

    tester_champ(
        original, 20, 4, UINT64_C(2147483648),
        "Kilometrage hors limites"
    );

    tester_champ(
        original, 28, 2, 10001,
        "Carburant superieur a 100%"
    );

    tester_champ(
        original, 32, 4, 91000000,
        "Latitude invalide"
    );

    tester_champ(
        original, 36, 4, 181000000,
        "Longitude invalide"
    );

    // Test 16 : Invalid diagnostic code

    memcpy(trame, original, sizeof(original));

    memcpy(trame + 40, "X1234", 5);

    recalculer_crc(trame);

    verifier(
        "Code defaut invalide",
        dryft_decoder(
            trame, DRYFT_TAILLE_TRAME, &d
        ) == DRYFT_DONNEES_INVALIDES
    );

    // Test 17 : Diagnostic code normalization

    memcpy(trame, original, sizeof(original));

    memcpy(trame + 40, "p0300", 5);

    recalculer_crc(trame);

    verifier(
        "Normalisation code defaut",
        dryft_decoder(
            trame, DRYFT_TAILLE_TRAME, &d
        ) == DRYFT_OK &&
        strcmp(d.code_defaut, "P0300") == 0
    );

    // Test 18 : Missing GPS signal

    memcpy(trame, original, sizeof(original));

    trame[3] = 0;

    recalculer_crc(trame);

    verifier(
        "Absence signal GPS",
        dryft_decoder(
            trame, DRYFT_TAILLE_TRAME, &d
        ) == DRYFT_OK &&
        d.gps_valide == 0 &&
        d.latitude == 0 &&
        d.longitude == 0
    );

    // Test 19 : Invalid floating-point value

    if (dryft_decoder(
        original, sizeof(original), &d
    ) != DRYFT_OK) {
        return 1;
    }

    d.vitesse = NAN;

    verifier(
        "Valeur numerique NaN rejetee",
        dryft_encoder(&d, trame)
            == DRYFT_DONNEES_INVALIDES
    );

    // Test 20 : Simulator boundary

    verifier(
        "Indice simulation hors limites",
        dryft_simuler(
            1,
            UINT64_C(1797897600),
            42580,
            10,
            trame
        ) == DRYFT_DONNEES_INVALIDES
    );

    printf("\n=============================\n");
    printf("RESULTAT : %d/%d TESTS PASSED\n",
           reussis, total);

    return reussis == total ? 0 : 1;
}