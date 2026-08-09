#ifndef RADIOOS_MD380_VOCODER_H
#define RADIOOS_MD380_VOCODER_H

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
#  if defined(RMDV_BUILDING)
#    define RMDV_API __declspec(dllexport)
#  else
#    define RMDV_API __declspec(dllimport)
#  endif
#else
#  define RMDV_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define RMDV_ABI_VERSION 1
#define RMDV_PCM_SAMPLES_PER_FRAME 160u
#define RMDV_AMBE_BYTES_PER_FRAME 9u

typedef struct rmdv_vocoder rmdv_vocoder_t;

typedef enum rmdv_status {
    RMDV_OK = 0,
    RMDV_ERR_NULL_ARGUMENT,
    RMDV_ERR_ALREADY_ACTIVE,
    RMDV_ERR_FIRMWARE_OPEN,
    RMDV_ERR_FIRMWARE_SIZE,
    RMDV_ERR_FIRMWARE_READ,
    RMDV_ERR_FIRMWARE_HASH,
    RMDV_ERR_CORE_OPEN,
    RMDV_ERR_CORE_SIZE,
    RMDV_ERR_CORE_READ,
    RMDV_ERR_CORE_HASH,
    RMDV_ERR_EMULATOR,
    RMDV_ERR_NOT_ACTIVE,
    RMDV_ERR_PCM_LENGTH,
    RMDV_ERR_OUTPUT_LENGTH
} rmdv_status_t;

RMDV_API uint32_t rmdv_abi_version(void);
RMDV_API const char *rmdv_build_id(void);
RMDV_API const char *rmdv_status_string(rmdv_status_t status);
RMDV_API const char *rmdv_expected_firmware_sha256(void);
RMDV_API const char *rmdv_expected_core_sha256(void);

/*
 * Loads an unwrapped D002.032.bin application image and d02032-core.img.
 * Both files are supplied by the operator and are never distributed here.
 * This ABI currently permits one active instance per process.
 */
RMDV_API rmdv_status_t rmdv_create(
    const char *firmware_path,
    const char *core_path,
    rmdv_vocoder_t **out_vocoder
);

/*
 * Encodes one 20 ms, 8 kHz mono signed-16 PCM frame to one 9-byte
 * DMR AMBE+2 frame including the DMR FEC/interleaving representation.
 */
RMDV_API rmdv_status_t rmdv_encode(
    rmdv_vocoder_t *vocoder,
    const int16_t *pcm,
    size_t pcm_sample_count,
    uint8_t *ambe,
    size_t ambe_capacity
);

RMDV_API void rmdv_destroy(rmdv_vocoder_t *vocoder);

#ifdef __cplusplus
}
#endif

#endif
