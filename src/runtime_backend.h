#ifndef RMDV_RUNTIME_BACKEND_H
#define RMDV_RUNTIME_BACKEND_H

#include "radioos_md380_vocoder.h"

#include <cstddef>
#include <cstdint>

rmdv_status_t rmdv_backend_init(const uint8_t *firmware, size_t firmware_size,
    const uint8_t *core, size_t core_size);
rmdv_status_t rmdv_backend_encode(const int16_t *pcm, uint8_t *ambe);
void rmdv_backend_clear(void);
const char *rmdv_backend_name(void);

#endif
