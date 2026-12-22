#include "telemetry.h"

#include <ctype.h>
#include <limits.h>
#include <string.h>

_Static_assert(
    sizeof(TrameOBD) == DRYFT_TAILLE_TRAME,
    "Taille de trame incorrecte"
);

static uint64_t lire_le(
    const uint8_t *p,
    size_t taille
) {
    uint64_t valeur = 0;

    for (size_t i = 0; i < taille; i++) {
        valeur |= (uint64_t)p[i] << (8 * i);
    }

    return valeur;
}

static int64_t lire_signe(
    const uint8_t *p,
    size_t taille
) {
    uint64_t valeur = lire_le(p, taille);
    uint64_t limite = UINT64_C(1) << (taille * 8);

    if (valeur >= limite / 2) {
        return (int64_t)valeur - (int64_t)limite;
    }

    return (int64_t)valeur;
}

uint16_t dryft_crc16(
    const uint8_t *donnees,
    size_t taille
) {
    uint16_t crc = 0xFFFF;

    for (size_t i = 0; i < taille; i++) {

        crc ^= (uint16_t)donnees[i] << 8;

        for (int bit = 0; bit < 8; bit++) {

            if (crc & 0x8000) {
                crc = (uint16_t)((crc << 1) ^ 0x1021);
            } else {
                crc <<= 1;
            }
        }
    }

    return crc;
}

static int verifier_code(
    const uint8_t *code,
    char *destination
) {
    int vide = 1;

    for (int i = 0; i < 5; i++) {
        if (code[i] != 0) {
            vide = 0;
        }
    }

    if (vide) {
        destination[0] = '\0';
        return 1;
    }

    for (int i = 0; i < 5; i++) {
        destination[i] = (char)toupper(code[i]);
    }

    destination[5] = '\0';

    char premier = destination[0];

    if (premier != 'P' && premier != 'C' &&
        premier != 'B' && premier != 'U') {
        return 0;
    }

    if (destination[1] < '0' ||
        destination[1] > '3') {
        return 0;
    }

    for (int i = 2; i < 5; i++) {
        if (!isxdigit((unsigned char)destination[i])) {
            return 0;
        }
    }

    return 1;
}

ResultatDecodage dryft_decoder(
    const uint8_t *trame,
    size_t taille,
    DonneesTelemetrie *resultat
) {
    if (trame == NULL || resultat == NULL) {
        return DRYFT_ARGUMENT_INVALIDE;
    }

    if (taille != DRYFT_TAILLE_TRAME) {
        return DRYFT_TAILLE_INVALIDE;
    }

    if (trame[0] != 'D' || trame[1] != 'R') {
        return DRYFT_SIGNATURE_INVALIDE;
    }

    if (trame[2] != 1) {
        return DRYFT_VERSION_INVALIDE;
    }

    uint16_t crc_recu =
        (uint16_t)lire_le(trame + 45, 2);

    if (dryft_crc16(trame, 45) != crc_recu) {
        return DRYFT_CRC_INVALIDE;
    }

    if (trame[3] & 0xFE) {
        return DRYFT_DONNEES_INVALIDES;
    }

    DonneesTelemetrie d = {0};

    d.gps_valide = trame[3] & 1;

    d.vehicule_id = lire_le(trame + 4, 8);
    d.timestamp = lire_le(trame + 12, 8);

    d.kilometrage =
        (uint32_t)lire_le(trame + 20, 4);

    d.vitesse =
        lire_le(trame + 24, 2) / 100.0;

    d.regime_moteur =
        (uint16_t)lire_le(trame + 26, 2);

    d.carburant =
        lire_le(trame + 28, 2) / 100.0;

    d.temperature =
        lire_signe(trame + 30, 2) / 100.0;

    d.latitude =
        lire_signe(trame + 32, 4) / 1000000.0;

    d.longitude =
        lire_signe(trame + 36, 4) / 1000000.0;

    if (d.vehicule_id == 0 ||
        d.vehicule_id > INT64_MAX ||
        d.timestamp == 0 ||
        d.timestamp > UINT64_C(253402300799) ||
        d.kilometrage > INT32_MAX ||
        d.carburant > 100.0) {

        return DRYFT_DONNEES_INVALIDES;
    }

    if (d.gps_valide) {

        if (d.latitude < -90.0 ||
            d.latitude > 90.0 ||
            d.longitude < -180.0 ||
            d.longitude > 180.0) {

            return DRYFT_DONNEES_INVALIDES;
        }

    } else {
        d.latitude = 0;
        d.longitude = 0;
    }

    if (!verifier_code(
        trame + 40,
        d.code_defaut
    )) {
        return DRYFT_DONNEES_INVALIDES;
    }

    *resultat = d;

    return DRYFT_OK;
}