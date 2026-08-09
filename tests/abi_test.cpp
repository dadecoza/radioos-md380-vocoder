#include "radioos_md380_vocoder.h"

#include <cassert>
#include <cstring>

int main()
{
    rmdv_vocoder_t *vocoder = reinterpret_cast<rmdv_vocoder_t *>(1);
    assert(rmdv_abi_version() == RMDV_ABI_VERSION);
    assert(std::strstr(rmdv_build_id(), "radioos-md380-vocoder") != nullptr);
    assert(std::strlen(rmdv_expected_firmware_sha256()) == 64);
    assert(std::strlen(rmdv_expected_core_sha256()) == 64);
    assert(rmdv_create(nullptr, nullptr, &vocoder) == RMDV_ERR_NULL_ARGUMENT);
    assert(rmdv_create("/does/not/exist", "/does/not/exist", &vocoder) ==
        RMDV_ERR_FIRMWARE_OPEN);
    assert(vocoder == nullptr);
    rmdv_destroy(nullptr);
    return 0;
}
