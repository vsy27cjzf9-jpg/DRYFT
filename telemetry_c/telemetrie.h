#ifndef DRYFT_TELEMETRIE_H
#define DRYFT_TELEMETRIE_H

#include <stdint.h>
#include <inttypes.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DRYFT_OBD_TAILLE 16
#define DRYFT_OBD_HEADER 0x5944u

#pragma pack(push, 1)

typedef struct {

    uint16_t header;
    uint32_t vehicle_id;
    uint32_t timestamp;

    uint8_t speed_kmh;
    uint16_t engine_rpm;
    int8_t engine_temp_c;

    uint8_t dtc_code;
    uint8_t checksum;

} FrameOBD;

#pragma pack(pop)

/* Verification de la taille a la compilation en C99 */

typedef char VerificationTailleOBD[
    sizeof(FrameOBD) == DRYFT_OBD_TAILLE ? 1 : -1
];

typedef struct {

    bool is_valid;

    char error_message[64];

    FrameOBD frame;

} ResultatDecodageOBD;


uint8_t calculate_checksum_obd(
    const uint8_t *buffer,
    size_t length
);

bool validate_frame_structure(
    const FrameOBD *frame
);

ResultatDecodageOBD decode_obd_frame(
    const uint8_t *raw_buffer,
    size_t buffer_len
);

#ifdef __cplusplus
}
#endif

#endif