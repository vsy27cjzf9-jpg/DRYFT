#ifndef DRYFT_TELEMETRY_H
#define DRYFT_TELEMETRY_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DRYFT_TAILLE_TRAME 47

#pragma pack(push, 1)

typedef struct {
    uint8_t signature[2];
    uint8_t version;
    uint8_t flags;

    uint64_t vehicule_id;
    uint64_t timestamp;

    uint32_t kilometrage;

    uint16_t vitesse;
    uint16_t regime_moteur;
    uint16_t carburant;

    int16_t temperature;

    int32_t latitude;
    int32_t longitude;

    char code_defaut[5];

    uint16_t crc;

} TrameOBD;

#pragma pack(pop)

typedef struct {
    uint64_t vehicule_id;
    uint64_t timestamp;

    uint32_t kilometrage;

    double vitesse;
    uint16_t regime_moteur;
    double carburant;
    double temperature;

    uint8_t gps_valide;
    double latitude;
    double longitude;

    char code_defaut[6];

} DonneesTelemetrie;

typedef enum {
    DRYFT_OK = 0,
    DRYFT_ARGUMENT_INVALIDE,
    DRYFT_TAILLE_INVALIDE,
    DRYFT_SIGNATURE_INVALIDE,
    DRYFT_VERSION_INVALIDE,
    DRYFT_CRC_INVALIDE,
    DRYFT_DONNEES_INVALIDES

} ResultatDecodage;

uint16_t dryft_crc16(
    const uint8_t *donnees,
    size_t taille
);

ResultatDecodage dryft_decoder(
    const uint8_t *trame,
    size_t taille,
    DonneesTelemetrie *resultat
);

#ifdef __cplusplus
}
#endif

#endif