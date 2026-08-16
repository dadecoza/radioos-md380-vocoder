#include "firmware_runtime.h"
#include "runtime_backend.h"

#include "picosha2.h"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace {
constexpr size_t kFirmwareSize = 994304;
constexpr size_t kCoreSize = 0x20000;
constexpr char kFirmwareSha256[] =
    "c0351f250a834660641bca3b06be931c80cc1ed0ef808356c550b99cd0f4c632";
constexpr char kCoreSha256[] =
    "d40398183e9aa8db6288a62d9a0e0c233cb143ef5633680abd829cc03c719f66";

bool read_file(const char *path, std::vector<unsigned char>& bytes)
{
    std::ifstream input(path, std::ios::binary);
    if (!input) return false;
    bytes.assign(std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>());
    return !input.bad();
}

bool has_hash(const std::vector<unsigned char>& bytes, const char *expected)
{
    return picosha2::hash256_hex_string(bytes.begin(), bytes.end()) == expected;
}
}

const char *rmdv_firmware_sha256(void) { return kFirmwareSha256; }
const char *rmdv_core_sha256(void) { return kCoreSha256; }

rmdv_status_t rmdv_runtime_load(const char *firmware_path,
    const char *core_path)
{
    std::vector<unsigned char> firmware_bytes;
    std::vector<unsigned char> core_bytes;

    {
        std::ifstream probe(firmware_path, std::ios::binary);
        if (!probe) return RMDV_ERR_FIRMWARE_OPEN;
    }
    if (!read_file(firmware_path, firmware_bytes))
        return RMDV_ERR_FIRMWARE_READ;
    if (firmware_bytes.size() != kFirmwareSize)
        return RMDV_ERR_FIRMWARE_SIZE;
    if (!has_hash(firmware_bytes, kFirmwareSha256))
        return RMDV_ERR_FIRMWARE_HASH;

    {
        std::ifstream probe(core_path, std::ios::binary);
        if (!probe) return RMDV_ERR_CORE_OPEN;
    }
    if (!read_file(core_path, core_bytes))
        return RMDV_ERR_CORE_READ;
    if (core_bytes.size() != kCoreSize)
        return RMDV_ERR_CORE_SIZE;
    if (!has_hash(core_bytes, kCoreSha256))
        return RMDV_ERR_CORE_HASH;

    return rmdv_backend_init(firmware_bytes.data(), firmware_bytes.size(),
        core_bytes.data(), core_bytes.size());
}

void rmdv_runtime_clear(void)
{
    rmdv_backend_clear();
}

const char *rmdv_runtime_backend_name(void) { return rmdv_backend_name(); }
