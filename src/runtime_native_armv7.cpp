#include "runtime_backend.h"

#include "tables.h"

#include <cerrno>
#include <csignal>
#include <csetjmp>
#include <cstdint>
#include <cstring>
#include <sys/mman.h>

namespace {
constexpr uintptr_t kFirmwareAddress = 0x0800c000u;
constexpr size_t kFirmwareCapacity = 0x100000u;
constexpr size_t kFirmwareSize = 994304u;
constexpr uintptr_t kTcramAddress = 0x10000000u;
constexpr size_t kTcramSize = 0x20000u;
constexpr uintptr_t kSramAddress = 0x20000000u;
constexpr size_t kSramSize = 0x20000u;
constexpr uintptr_t kEncodeAddress = 0x08050d90u;

void *g_firmware = MAP_FAILED;
void *g_tcram = MAP_FAILED;
void *g_sram = MAP_FAILED;
sigjmp_buf g_signal_return;
volatile sig_atomic_t g_executing_firmware = 0;

void firmware_signal_handler(int)
{
    if (g_executing_firmware) siglongjmp(g_signal_return, 1);
}

void *map_exact(uintptr_t address, size_t size)
{
    void *wanted = reinterpret_cast<void *>(address);
    void *mapped = MAP_FAILED;
#if defined(MAP_FIXED_NOREPLACE)
    mapped = mmap(wanted, size, PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (mapped == MAP_FAILED && errno == EINVAL)
#endif
    {
        mapped = mmap(wanted, size, PROT_READ | PROT_WRITE,
            MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    }
    if (mapped == MAP_FAILED) return MAP_FAILED;
    if (mapped != wanted) {
        munmap(mapped, size);
        errno = EADDRNOTAVAIL;
        return MAP_FAILED;
    }
    return mapped;
}

void unmap_all()
{
    if (g_firmware != MAP_FAILED) {
        munmap(g_firmware, kFirmwareCapacity);
        g_firmware = MAP_FAILED;
    }
    if (g_tcram != MAP_FAILED) {
        munmap(g_tcram, kTcramSize);
        g_tcram = MAP_FAILED;
    }
    if (g_sram != MAP_FAILED) {
        munmap(g_sram, kSramSize);
        g_sram = MAP_FAILED;
    }
}

using EncodeFunction = int (*)(int16_t *, int, int16_t *, int, int, int,
    int, uintptr_t);

bool call_encoder(int16_t *bits, int16_t *pcm, int slot)
{
    const uintptr_t thumb_entry = kEncodeAddress | uintptr_t{1};
    auto encode = reinterpret_cast<EncodeFunction>(thumb_entry);
    struct sigaction action{};
    struct sigaction old_ill{}, old_segv{}, old_bus{};
    action.sa_handler = firmware_signal_handler;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGILL, &action, &old_ill) != 0 ||
        sigaction(SIGSEGV, &action, &old_segv) != 0 ||
        sigaction(SIGBUS, &action, &old_bus) != 0) return false;
    bool ok = false;
    if (sigsetjmp(g_signal_return, 1) == 0) {
        g_executing_firmware = 1;
        ok = encode(bits, 0, pcm, 0x50, 0x1840, slot, 0x2000,
            ambe_en_mystery) >= 0;
    }
    g_executing_firmware = 0;
    sigaction(SIGBUS, &old_bus, nullptr);
    sigaction(SIGSEGV, &old_segv, nullptr);
    sigaction(SIGILL, &old_ill, nullptr);
    return ok;
}

void pack_ambe(const int16_t *bits, uint8_t *packed)
{
    uint8_t raw[9]{};
    for (unsigned i = 0; i < 6; ++i)
        for (unsigned j = 0; j < 8; ++j)
            raw[i] |= static_cast<uint8_t>(bits[i * 8 + 7 - j] << j);
    raw[6] = bits[48] ? 0x80 : 0;

    unsigned a_orig = 0, b_orig = 0, c_orig = 0;
    unsigned mask = 0x800;
    for (unsigned i = 0; i < 12; ++i, mask >>= 1) {
        if (READ_BIT(raw, i)) a_orig |= mask;
        if (READ_BIT(raw, i + 12)) b_orig |= mask;
    }
    mask = 0x1000000;
    for (unsigned i = 0; i < 25; ++i, mask >>= 1)
        if (READ_BIT(raw, i + 24)) c_orig |= mask;

    const unsigned a = ENCODING_TABLE_24128[a_orig];
    const unsigned b = (ENCODING_TABLE_23127[b_orig] >> 1) ^
        (PRNG_TABLE[a_orig] >> 1);
    mask = 0x800000;
    for (unsigned i = 0; i < 24; ++i, mask >>= 1)
        WRITE_BIT(packed, A_TABLE[i], a & mask);
    mask = 0x400000;
    for (unsigned i = 0; i < 23; ++i, mask >>= 1)
        WRITE_BIT(packed, B_TABLE[i], b & mask);
    mask = 0x1000000;
    for (unsigned i = 0; i < 25; ++i, mask >>= 1)
        WRITE_BIT(packed, C_TABLE[i], c_orig & mask);
}
}

rmdv_status_t rmdv_backend_init(const uint8_t *firmware_bytes,
    size_t firmware_size, const uint8_t *core_bytes, size_t core_size)
{
    if (firmware_bytes == nullptr || core_bytes == nullptr ||
        firmware_size != kFirmwareSize || core_size != kSramSize)
        return RMDV_ERR_EMULATOR;
    unmap_all();
    g_firmware = map_exact(kFirmwareAddress, kFirmwareCapacity);
    if (g_firmware == MAP_FAILED) return RMDV_ERR_EMULATOR;
    g_tcram = map_exact(kTcramAddress, kTcramSize);
    if (g_tcram == MAP_FAILED) {
        unmap_all();
        return RMDV_ERR_EMULATOR;
    }
    g_sram = map_exact(kSramAddress, kSramSize);
    if (g_sram == MAP_FAILED) {
        unmap_all();
        return RMDV_ERR_EMULATOR;
    }
    std::memcpy(g_firmware, firmware_bytes, firmware_size);
    std::memcpy(g_sram, core_bytes, core_size);
    auto *begin = static_cast<char *>(g_firmware);
    __builtin___clear_cache(begin, begin + firmware_size);
    if (mprotect(g_firmware, kFirmwareCapacity, PROT_READ | PROT_EXEC) != 0) {
        unmap_all();
        return RMDV_ERR_EMULATOR;
    }
    return RMDV_OK;
}

rmdv_status_t rmdv_backend_encode(const int16_t *pcm, uint8_t *ambe)
{
    if (g_firmware == MAP_FAILED || g_sram == MAP_FAILED)
        return RMDV_ERR_EMULATOR;
    auto *input0 = reinterpret_cast<int16_t *>(wav_inbuffer0);
    auto *input1 = reinterpret_cast<int16_t *>(wav_inbuffer1);
    auto *bits = reinterpret_cast<int16_t *>(ambe_outbuffer);
    std::memcpy(input0, pcm, 80 * sizeof(*pcm));
    std::memcpy(input1, pcm + 80, 80 * sizeof(*pcm));
    std::memset(bits, 0, 50 * sizeof(*bits));
    std::memset(ambe, 0, RMDV_AMBE_BYTES_PER_FRAME);
    if (!call_encoder(bits, input0, 0) || !call_encoder(bits, input1, 1))
        return RMDV_ERR_EMULATOR;
    pack_ambe(bits, ambe);
    return RMDV_OK;
}

void rmdv_backend_clear(void) { unmap_all(); }

const char *rmdv_backend_name(void) { return "native-armv7"; }
