#include <stdio.h>
#include <string.h>
#include <stddef.h>

#include "../telemetry_c/telemetrie.h"

static int total = 0;
static int reussis = 0;

static void verifier(
    const char *nom,
    bool condition
)
{
    total++;

    if (condition) {

        reussis++;

        printf("[PASS] %s\n", nom);

    } else {

        printf("[FAIL] %s\n", nom);

    }
}

static void recalculer_crc(uint8_t *trame)
{
    trame[15] = calculate_checksum_obd(trame, 15);
}

static void preparer(uint8_t *trame)
{
    const uint8_t reference[16] = {

        0x44, 0x59,             /* Header */

        0x04, 0x03, 0x02, 0x01, /* Vehicle ID */

        0x00, 0xF1, 0x53, 0x65, /* Timestamp */

        87,                    /* Vitesse */

        0x66, 0x08,            /* RPM : 2150 */

        91,                    /* Temperature */

        3,                     /* DTC */

        0                      /* CRC */
    };

    memcpy(trame, reference, 16);

    recalculer_crc(trame);
}

int main(void)
{
    uint8_t trame[16];

    ResultatDecodageOBD r;

    printf("DRYFT - OBD 16 OCTETS\n");
    printf("============================\n");

    verifier(
        "Taille et offsets de FrameOBD",
        sizeof(FrameOBD) == 16 &&
        offsetof(FrameOBD, vehicle_id) == 2 &&
        offsetof(FrameOBD, timestamp) == 6 &&
        offsetof(FrameOBD, engine_rpm) == 11 &&
        offsetof(FrameOBD, checksum) == 15
    );

    verifier(
        "CRC-8 de reference",
        calculate_checksum_obd(
            (const uint8_t *)"123456789",
            9
        ) == 0xF4
    );

    preparer(trame);

    r = decode_obd_frame(trame, 16);

    verifier(
        "Decodage little-endian",
        r.is_valid &&
        r.frame.vehicle_id == 0x01020304u &&
        r.frame.timestamp == 1700000000u &&
        r.frame.speed_kmh == 87 &&
        r.frame.engine_rpm == 2150 &&
        r.frame.engine_temp_c == 91 &&
        r.frame.dtc_code == 3
    );

    preparer(trame);

    trame[13] = 216; /* -40 */

    recalculer_crc(trame);

    r = decode_obd_frame(trame, 16);

    verifier(
        "Temperature negative",
        r.is_valid &&
        r.frame.engine_temp_c == -40
    );

    preparer(trame);

    trame[13] = 215; /* -41 */

    recalculer_crc(trame);

    verifier(
        "Temperature invalide refusee",
        !decode_obd_frame(trame, 16).is_valid
    );

    preparer(trame);

    trame[11] = 0x40;
    trame[12] = 0x1F; /* 8000 RPM */

    recalculer_crc(trame);

    verifier(
        "8000 RPM acceptes",
        decode_obd_frame(trame, 16).is_valid
    );

    trame[11] = 0x41; /* 8001 RPM */

    recalculer_crc(trame);

    verifier(
        "RPM excessif refuse",
        !decode_obd_frame(trame, 16).is_valid
    );

    preparer(trame);

    trame[0] = 0x00;

    recalculer_crc(trame);

    verifier(
        "Signature incorrecte refusee",
        !decode_obd_frame(trame, 16).is_valid
    );

    preparer(trame);

    trame[10] ^= 1;

    verifier(
        "Trame corrompue refusee",
        !decode_obd_frame(trame, 16).is_valid
    );

    preparer(trame);

    verifier(
        "Trame incomplete refusee",
        !decode_obd_frame(trame, 15).is_valid
    );

    verifier(
        "Buffer NULL refuse",
        !decode_obd_frame(NULL, 16).is_valid
    );

    preparer(trame);

    memset(trame + 2, 0, 4);

    recalculer_crc(trame);

    verifier(
        "Identifiant nul refuse",
        !decode_obd_frame(trame, 16).is_valid
    );

    preparer(trame);

    memset(trame + 6, 0, 4);

    recalculer_crc(trame);

    verifier(
        "Timestamp nul refuse",
        !decode_obd_frame(trame, 16).is_valid
    );

    printf("\nRESULTAT : %d/%d TESTS PASSED\n",
        reussis, total);

    return reussis == total ? 0 : 1;
}