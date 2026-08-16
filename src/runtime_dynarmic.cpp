#include "runtime_backend.h"

#include "md380_vocoder.h"

#include <algorithm>
#include <exception>
#include <iterator>

namespace {
constexpr size_t kFirmwareCapacity = 0x100000;
constexpr size_t kCoreSize = 0x20000;
}

/* Symbols consumed by the vendored Dynarmic source. */
unsigned char firmware[kFirmwareCapacity] = {};
unsigned char sram[kCoreSize] = {};
unsigned int firmware_len = 0;
unsigned int sram_len = 0;

rmdv_status_t rmdv_backend_init(const uint8_t *firmware_bytes,
    size_t firmware_size, const uint8_t *core_bytes, size_t core_size)
{
    if (firmware_bytes == nullptr || core_bytes == nullptr ||
        firmware_size != 994304 || core_size != kCoreSize)
        return RMDV_ERR_EMULATOR;
    std::fill(std::begin(firmware), std::end(firmware), 0);
    std::copy_n(firmware_bytes, firmware_size, firmware);
    std::copy_n(core_bytes, core_size, sram);
    firmware_len = static_cast<unsigned int>(firmware_size);
    sram_len = static_cast<unsigned int>(core_size);
    try {
        return md380_init() == 0 ? RMDV_OK : RMDV_ERR_EMULATOR;
    } catch (...) {
        return RMDV_ERR_EMULATOR;
    }
}

rmdv_status_t rmdv_backend_encode(const int16_t *pcm, uint8_t *ambe)
{
    try {
        md380_encode_fec(ambe, const_cast<int16_t *>(pcm));
        return RMDV_OK;
    } catch (...) {
        return RMDV_ERR_EMULATOR;
    }
}

void rmdv_backend_clear(void)
{
    md380_deinit();
    std::fill(std::begin(firmware), std::end(firmware), 0);
    std::fill(std::begin(sram), std::end(sram), 0);
    firmware_len = 0;
    sram_len = 0;
}

const char *rmdv_backend_name(void) { return "dynarmic"; }
