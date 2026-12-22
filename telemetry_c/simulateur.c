#include "simulateur.h"

#include <string.h>
#include <math.h>
#include <limits.h>

static void ecrire_le(
    uint8_t *destination,
    uint64_t valeur,
    size_t taille
) {
    size_t i;

    for (i = 0; i < taille; i++) {
        destination[i] = (uint8_t)(valeur >> (8 * i));
    }
}

ResultatDecodage dryft_encoder(
    const DonneesTelemetrie *d,
    uint8_t trame[DRYFT_TAILLE_TRAME]
) {
    if (d == NULL || trame == NULL) {
        return DRYFT_ARGUMENT_INVALIDE;
    }

    if (!isfinite(d->vitesse) ||
        !isfinite(d->carburant) ||
        !isfinite(d->temperature) ||
        d->vitesse < 0 ||
        d->vitesse > 655.35 ||
        d->carburant < 0 ||
        d->carburant > 100 ||
        d->temperature < -327.68 ||
        d->temperature > 327.67 ||
        d->gps_valide > 1) {

        return DRYFT_DONNEES_INVALIDES;
    }

    if (d->gps_valide && (
        !isfinite(d->latitude) ||
        !isfinite(d->longitude) ||
        d->latitude < -90 ||
        d->latitude > 90 ||
        d->longitude < -180 ||
        d->longitude > 180
    )) {
        return DRYFT_DONNEES_INVALIDES;
    }

    memset(trame, 0, DRYFT_TAILLE_TRAME);

    trame[0] = 'D';
    trame[1] = 'R';
    trame[2] = 1;
    trame[3] = d->gps_valide;

    ecrire_le(trame + 4, d->vehicule_id, 8);
    ecrire_le(trame + 12, d->timestamp, 8);
    ecrire_le(trame + 20, d->kilometrage, 4);

    ecrire_le(
        trame + 24,
        (uint64_t)llround(d->vitesse * 100),
        2
    );

    ecrire_le(trame + 26, d->regime_moteur, 2);

    ecrire_le(
        trame + 28,
        (uint64_t)llround(d->carburant * 100),
        2
    );

    ecrire_le(
        trame + 30,
        (uint64_t)llround(d->temperature * 100),
        2
    );

    if (d->gps_valide) {

        ecrire_le(
            trame + 32,
            (uint64_t)llround(d->latitude * 1000000),
            4
        );

        ecrire_le(
            trame + 36,
            (uint64_t)llround(d->longitude * 1000000),
            4
        );
    }

    if (d->code_defaut[0] != '\0') {

        if (d->code_defaut[5] != '\0') {
            return DRYFT_DONNEES_INVALIDES;
        }

        memcpy(trame + 40, d->code_defaut, 5);
    }

    uint16_t crc = dryft_crc16(trame, 45);

    ecrire_le(trame + 45, crc, 2);

    DonneesTelemetrie verification;

    return dryft_decoder(
        trame,
        DRYFT_TAILLE_TRAME,
        &verification
    );
}


ResultatDecodage dryft_simuler(
    uint64_t vehicule_id,
    uint64_t timestamp_initial,
    uint32_t kilometrage_initial,
    uint32_t numero,
    uint8_t trame[DRYFT_TAILLE_TRAME]
) {
    if (numero > 9 ||
        kilometrage_initial > (uint32_t)INT32_MAX - numero ||
        timestamp_initial > UINT64_C(253402300799) - numero * 60) {

        return DRYFT_DONNEES_INVALIDES;
    }

    DonneesTelemetrie d = {0};

    d.vehicule_id = vehicule_id;

    d.timestamp = timestamp_initial + numero * 60;

    d.kilometrage = kilometrage_initial + numero;

    d.vitesse = 60.0 + (numero % 5) * 6.0;

    d.regime_moteur = (uint16_t)(
        1500 + (numero % 5) * 150
    );

    d.carburant = 72.0 - numero * 0.15;

    d.temperature = 85.0 + numero;

    d.gps_valide = 1;

    d.latitude = 33.573400 + numero * 0.009;
    d.longitude = -7.589800;

    if (numero == 4) {
        strcpy(d.code_defaut, "P0300");
    }

    return dryft_encoder(&d, trame);
}