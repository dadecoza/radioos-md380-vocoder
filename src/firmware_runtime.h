#ifndef RMDV_FIRMWARE_RUNTIME_H
#define RMDV_FIRMWARE_RUNTIME_H

#include "radioos_md380_vocoder.h"

rmdv_status_t rmdv_runtime_load(const char *firmware_path,
    const char *core_path);
void rmdv_runtime_clear(void);
const char *rmdv_runtime_backend_name(void);

#endif
