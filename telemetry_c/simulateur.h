#ifndef DRYFT_SIMULATEUR_H
#define DRYFT_SIMULATEUR_H

#include "telemetry.h"

#ifdef __cplusplus
extern "C" {
#endif

ResultatDecodage dryft_encoder(
    const DonneesTelemetrie *donnees,
    uint8_t trame[DRYFT_TAILLE_TRAME]
);

ResultatDecodage dryft_simuler(
    uint64_t vehicule_id,
    uint64_t timestamp_initial,
    uint32_t kilometrage_initial,
    uint32_t numero,
    uint8_t trame[DRYFT_TAILLE_TRAME]
);

#ifdef __cplusplus
}
#endif

#endif