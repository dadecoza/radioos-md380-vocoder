#include "radioos_md380_vocoder.h"

#include <array>
#include <cstdio>
#include <cstdlib>

int main(int argc, char **argv)
{
    std::array<int16_t, RMDV_PCM_SAMPLES_PER_FRAME> pcm{};
    std::array<uint8_t, RMDV_AMBE_BYTES_PER_FRAME> ambe{};
    rmdv_vocoder_t *vocoder = nullptr;
    rmdv_status_t status;

    if (argc != 3 && argc != 4) {
        std::fprintf(stderr,
            "usage: %s D002.032.bin d02032-core.img [frame.s16le]\n",
            argv[0]);
        return 2;
    }
    if (argc == 4) {
        FILE *input = std::fopen(argv[3], "rb");
        if (input == nullptr ||
                std::fread(pcm.data(), sizeof(pcm[0]), pcm.size(), input) !=
                    pcm.size()) {
            if (input != nullptr) std::fclose(input);
            std::fprintf(stderr, "cannot read one 160-sample PCM frame\n");
            return 2;
        }
        std::fclose(input);
    }

    status = rmdv_create(argv[1], argv[2], &vocoder);
    if (status != RMDV_OK) {
        std::fprintf(stderr, "initialization failed: %s\n",
            rmdv_status_string(status));
        return 1;
    }
    status = rmdv_encode(vocoder, pcm.data(), pcm.size(), ambe.data(),
        ambe.size());
    rmdv_destroy(vocoder);
    if (status != RMDV_OK) {
        std::fprintf(stderr, "encoding failed: %s\n",
            rmdv_status_string(status));
        return 1;
    }
    for (uint8_t byte : ambe) std::printf("%02x", byte);
    std::putchar('\n');
    return 0;
}
