#include "telemetrie.h"

#include <stdio.h>


/* Lecture des valeurs little-endian */

static uint16_t lire_u16_le(
    const uint8_t *buffer
)
{
    return (uint16_t)(
        (uint16_t)buffer[0] |
        ((uint16_t)buffer[1] << 8)
    );
}


static uint32_t lire_u32_le(
    const uint8_t *buffer
)
{
    return (uint32_t)buffer[0]
        | ((uint32_t)buffer[1] << 8)
        | ((uint32_t)buffer[2] << 16)
        | ((uint32_t)buffer[3] << 24);
}


/* CRC-8/SMBUS : polynome 0x07, init 0x00 */

uint8_t calculate_checksum_obd(
    const uint8_t *buffer,
    size_t length
)
{
    uint8_t crc = 0;

    if (buffer == NULL) {
        return 0;
    }

    for (size_t i = 0; i < length; i++) {

        crc ^= buffer[i];

        for (int bit = 0; bit < 8; bit++) {

            if (crc & 0x80u) {

                crc = (uint8_t)(
                    (crc << 1) ^ 0x07u
                );

            } else {

                crc = (uint8_t)(crc << 1);

            }
        }
    }

    return crc;
}


/* Validation des valeurs physiques */

bool validate_frame_structure(
    const FrameOBD *frame
)
{
    if (frame == NULL) {
        return false;
    }

    if (frame->header != DRYFT_OBD_HEADER) {
        return false;
    }

    if (frame->vehicle_id == 0) {
        return false;
    }

    if (frame->timestamp == 0) {
        return false;
    }

    if (frame->engine_rpm > 8000) {
        return false;
    }

    if (frame->engine_temp_c < -40) {
        return false;
    }

    return true;
}


/* Construction d'un resultat d'erreur */

static ResultatDecodageOBD erreur_obd(
    const char *message
)
{
    ResultatDecodageOBD resultat = {0};

    resultat.is_valid = false;

    snprintf(
        resultat.error_message,
        sizeof(resultat.error_message),
        "%s",
        message
    );

    return resultat;
}


/* Decodage complet de la trame OBD */

ResultatDecodageOBD decode_obd_frame(
    const uint8_t *raw_buffer,
    size_t buffer_len
)
{
    if (raw_buffer == NULL) {

        return erreur_obd(
            "Buffer NULL"
        );
    }

    if (buffer_len != DRYFT_OBD_TAILLE) {

        return erreur_obd(
            "Taille de trame invalide"
        );
    }

    /* En-tete DY */

    if (raw_buffer[0] != 0x44u ||
        raw_buffer[1] != 0x59u) {

        return erreur_obd(
            "Signature OBD invalide"
        );
    }

    /* CRC calcule sur les 15 premiers octets */

    uint8_t crc = calculate_checksum_obd(
        raw_buffer,
        DRYFT_OBD_TAILLE - 1
    );

    if (crc != raw_buffer[15]) {

        return erreur_obd(
            "CRC-8 invalide"
        );
    }

    ResultatDecodageOBD resultat = {0};

    resultat.frame.header =
        lire_u16_le(raw_buffer);

    resultat.frame.vehicle_id =
        lire_u32_le(raw_buffer + 2);

    resultat.frame.timestamp =
        lire_u32_le(raw_buffer + 6);

    resultat.frame.speed_kmh =
        raw_buffer[10];

    resultat.frame.engine_rpm =
        lire_u16_le(raw_buffer + 11);

    /* Conversion de la temperature signee */

    int temperature = raw_buffer[13];

    if (temperature > 127) {
        temperature -= 256;
    }

    resultat.frame.engine_temp_c =
        (int8_t)temperature;

    resultat.frame.dtc_code =
        raw_buffer[14];

    resultat.frame.checksum =
        raw_buffer[15];

    if (!validate_frame_structure(
        &resultat.frame
    )) {

        return erreur_obd(
            "Valeurs physiques invalides"
        );
    }

    resultat.is_valid = true;

    return resultat;
}