#include "radioos_md380_vocoder.h"

#include <array>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string>
#include <unistd.h>
#include <vector>

namespace {
std::string temporary_path(const char *suffix)
{
    return std::string("/tmp/rmdv-test-") + std::to_string(getpid()) + suffix;
}

std::vector<uint8_t> read_file(const char *path)
{
    std::ifstream input(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>()};
}

void write_file(const std::string& path, const std::vector<uint8_t>& data)
{
    std::ofstream output(path, std::ios::binary);
    output.write(reinterpret_cast<const char *>(data.data()), data.size());
    assert(output.good());
}
}

int main(int argc, char **argv)
{
    assert(argc == 3);
    auto firmware = read_file(argv[1]);
    auto core = read_file(argv[2]);
    assert(firmware.size() == 994304);
    assert(core.size() == 131072);

    const auto short_firmware = temporary_path("-short-firmware");
    const auto bad_firmware = temporary_path("-bad-firmware");
    const auto short_core = temporary_path("-short-core");
    const auto bad_core = temporary_path("-bad-core");
    auto altered_firmware = firmware;
    auto altered_core = core;
    altered_firmware.back() ^= 1;
    altered_core.back() ^= 1;
    write_file(short_firmware, std::vector<uint8_t>(firmware.begin(),
        firmware.end() - 1));
    write_file(bad_firmware, altered_firmware);
    write_file(short_core, std::vector<uint8_t>(core.begin(), core.end() - 1));
    write_file(bad_core, altered_core);

    rmdv_vocoder_t *vocoder = nullptr;
    assert(rmdv_create(short_firmware.c_str(), argv[2], &vocoder) ==
        RMDV_ERR_FIRMWARE_SIZE);
    assert(rmdv_create(bad_firmware.c_str(), argv[2], &vocoder) ==
        RMDV_ERR_FIRMWARE_HASH);
    assert(rmdv_create(argv[1], short_core.c_str(), &vocoder) ==
        RMDV_ERR_CORE_SIZE);
    assert(rmdv_create(argv[1], bad_core.c_str(), &vocoder) ==
        RMDV_ERR_CORE_HASH);

    assert(rmdv_create(argv[1], argv[2], &vocoder) == RMDV_OK);
    rmdv_vocoder_t *second = nullptr;
    assert(rmdv_create(argv[1], argv[2], &second) == RMDV_ERR_ALREADY_ACTIVE);
    std::array<int16_t, 160> pcm{};
    std::array<uint8_t, 9> ambe{};
    assert(rmdv_encode(vocoder, pcm.data(), 159, ambe.data(), ambe.size()) ==
        RMDV_ERR_PCM_LENGTH);
    assert(rmdv_encode(vocoder, pcm.data(), pcm.size(), ambe.data(), 8) ==
        RMDV_ERR_OUTPUT_LENGTH);
    assert(rmdv_encode(vocoder, pcm.data(), pcm.size(), ambe.data(),
        ambe.size()) == RMDV_OK);
    const std::array<uint8_t, 9> expected_silence =
        {0xbb, 0xea, 0x81, 0x72, 0x42, 0x72, 0x00, 0x6a, 0x6f};
    assert(ambe == expected_silence);
    rmdv_destroy(vocoder);
    vocoder = nullptr;
    assert(rmdv_create(argv[1], argv[2], &vocoder) == RMDV_OK);
    for (size_t i = 0; i < pcm.size(); ++i)
        pcm[i] = static_cast<int16_t>((static_cast<int>(i) * 521) % 24000 -
            12000);
    assert(rmdv_encode(vocoder, pcm.data(), pcm.size(), ambe.data(),
        ambe.size()) == RMDV_OK);
    const std::array<uint8_t, 9> expected_fixture =
        {0x99, 0xcc, 0xa3, 0x70, 0x8f, 0xae, 0x5d, 0xea, 0xab};
    assert(ambe == expected_fixture);
    std::printf("fixture=");
    for (auto byte : ambe) std::printf("%02x", byte);
    std::putchar('\n');
    rmdv_destroy(vocoder);
    assert(rmdv_encode(vocoder, pcm.data(), pcm.size(), ambe.data(),
        ambe.size()) == RMDV_ERR_NOT_ACTIVE);

    std::remove(short_firmware.c_str());
    std::remove(bad_firmware.c_str());
    std::remove(short_core.c_str());
    std::remove(bad_core.c_str());
    return 0;
}
