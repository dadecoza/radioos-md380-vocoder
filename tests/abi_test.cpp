#include "radioos_md380_vocoder.h"

#include <cassert>
#include <cstring>
#include <array>

int main()
{
    rmdv_vocoder_t *vocoder = reinterpret_cast<rmdv_vocoder_t *>(1);
    assert(rmdv_abi_version() == RMDV_ABI_VERSION);
    assert(std::strstr(rmdv_build_id(), "radioos-md380-vocoder") != nullptr);
    assert(std::strlen(rmdv_expected_firmware_sha256()) == 64);
    assert(std::strlen(rmdv_expected_core_sha256()) == 64);
    assert(rmdv_create(nullptr, nullptr, &vocoder) == RMDV_ERR_NULL_ARGUMENT);
    std::array<int16_t, RMDV_PCM_SAMPLES_PER_FRAME> pcm{};
    std::array<uint8_t, RMDV_AMBE_BYTES_PER_FRAME> ambe{};
    assert(rmdv_encode(nullptr, pcm.data(), pcm.size(), ambe.data(),
        ambe.size()) == RMDV_ERR_NULL_ARGUMENT);
    assert(rmdv_encode(reinterpret_cast<rmdv_vocoder_t *>(1), nullptr,
        pcm.size(), ambe.data(), ambe.size()) == RMDV_ERR_NULL_ARGUMENT);
    assert(rmdv_create("/does/not/exist", "/does/not/exist", &vocoder) ==
        RMDV_ERR_FIRMWARE_OPEN);
    assert(vocoder == nullptr);
    assert(std::strcmp(rmdv_status_string(static_cast<rmdv_status_t>(999)),
        "unknown status") == 0);
    rmdv_destroy(nullptr);
    return 0;
}
