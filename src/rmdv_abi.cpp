#define RMDV_BUILDING 1
#include "radioos_md380_vocoder.h"

#include "firmware_runtime.h"
#include "md380_vocoder.h"

#include <exception>
#include <new>

struct rmdv_vocoder {
    uint32_t marker;
};

const char *rmdv_firmware_sha256(void);
const char *rmdv_core_sha256(void);

namespace {
constexpr uint32_t kMarker = 0x524d4456u;
rmdv_vocoder_t g_vocoder{};
bool g_active = false;
}

extern "C" {

uint32_t rmdv_abi_version(void) { return RMDV_ABI_VERSION; }

const char *rmdv_build_id(void)
{
    return "radioos-md380-vocoder/0.1.0 abi1 "
        "md380-vocoder-dynarmic GPLv3 dynarmic@9d45823";
}

const char *rmdv_expected_firmware_sha256(void)
{
    return rmdv_firmware_sha256();
}

const char *rmdv_expected_core_sha256(void)
{
    return rmdv_core_sha256();
}

const char *rmdv_status_string(rmdv_status_t status)
{
    switch (status) {
    case RMDV_OK: return "success";
    case RMDV_ERR_NULL_ARGUMENT: return "null argument";
    case RMDV_ERR_ALREADY_ACTIVE: return "vocoder already active";
    case RMDV_ERR_FIRMWARE_OPEN: return "cannot open firmware";
    case RMDV_ERR_FIRMWARE_SIZE: return "unsupported firmware size";
    case RMDV_ERR_FIRMWARE_READ: return "cannot read firmware";
    case RMDV_ERR_FIRMWARE_HASH: return "unsupported firmware SHA-256";
    case RMDV_ERR_CORE_OPEN: return "cannot open core image";
    case RMDV_ERR_CORE_SIZE: return "unsupported core image size";
    case RMDV_ERR_CORE_READ: return "cannot read core image";
    case RMDV_ERR_CORE_HASH: return "unsupported core image SHA-256";
    case RMDV_ERR_EMULATOR: return "cannot initialize emulator";
    case RMDV_ERR_NOT_ACTIVE: return "vocoder is not active";
    case RMDV_ERR_PCM_LENGTH: return "PCM frame must contain 160 samples";
    case RMDV_ERR_OUTPUT_LENGTH: return "AMBE output needs 9 bytes";
    }
    return "unknown status";
}

rmdv_status_t rmdv_create(const char *firmware_path, const char *core_path,
    rmdv_vocoder_t **out_vocoder)
{
    rmdv_status_t status;
    if (firmware_path == nullptr || core_path == nullptr ||
            out_vocoder == nullptr)
        return RMDV_ERR_NULL_ARGUMENT;
    *out_vocoder = nullptr;
    if (g_active) return RMDV_ERR_ALREADY_ACTIVE;

    status = rmdv_runtime_load(firmware_path, core_path);
    if (status != RMDV_OK) {
        rmdv_runtime_clear();
        return status;
    }
    try {
        if (md380_init() != 0) {
            rmdv_runtime_clear();
            return RMDV_ERR_EMULATOR;
        }
    } catch (const std::exception&) {
        rmdv_runtime_clear();
        return RMDV_ERR_EMULATOR;
    } catch (...) {
        rmdv_runtime_clear();
        return RMDV_ERR_EMULATOR;
    }

    g_vocoder.marker = kMarker;
    g_active = true;
    *out_vocoder = &g_vocoder;
    return RMDV_OK;
}

rmdv_status_t rmdv_encode(rmdv_vocoder_t *vocoder, const int16_t *pcm,
    size_t pcm_sample_count, uint8_t *ambe, size_t ambe_capacity)
{
    if (vocoder == nullptr || pcm == nullptr || ambe == nullptr)
        return RMDV_ERR_NULL_ARGUMENT;
    if (!g_active || vocoder != &g_vocoder || vocoder->marker != kMarker)
        return RMDV_ERR_NOT_ACTIVE;
    if (pcm_sample_count != RMDV_PCM_SAMPLES_PER_FRAME)
        return RMDV_ERR_PCM_LENGTH;
    if (ambe_capacity < RMDV_AMBE_BYTES_PER_FRAME)
        return RMDV_ERR_OUTPUT_LENGTH;
    try {
        md380_encode_fec(ambe, const_cast<int16_t *>(pcm));
    } catch (...) {
        return RMDV_ERR_EMULATOR;
    }
    return RMDV_OK;
}

void rmdv_destroy(rmdv_vocoder_t *vocoder)
{
    if (!g_active || vocoder != &g_vocoder) return;
    md380_deinit();
    g_vocoder.marker = 0;
    g_active = false;
    rmdv_runtime_clear();
}

}
