#include "radioos_md380_vocoder.h"

#include <array>
#include <chrono>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
using Clock = std::chrono::steady_clock;

void usage(const char *program)
{
    std::fprintf(stderr,
        "usage: %s [--deterministic] [--benchmark FRAMES] "
        "D002.032.bin d02032-core.img "
        "[frame.s16le]\n"
        "       %s --help\n", program, program);
}

bool parse_count(const char *text, size_t& result)
{
    errno = 0;
    char *end = nullptr;
    unsigned long value = std::strtoul(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' || value == 0 ||
        value > 10000000UL) return false;
    result = static_cast<size_t>(value);
    return true;
}

void print_frame(const std::array<uint8_t, 9>& ambe)
{
    for (uint8_t byte : ambe) std::printf("%02x", byte);
    std::putchar('\n');
}
}

int main(int argc, char **argv)
{
    if (argc == 2 && (std::strcmp(argv[1], "--help") == 0 ||
            std::strcmp(argv[1], "-h") == 0)) {
        usage(argv[0]);
        return 0;
    }
    size_t frames = 1;
    int first_path = 1;
    bool deterministic = false;
    if (argc >= 2 && std::strcmp(argv[1], "--deterministic") == 0) {
        deterministic = true;
        ++first_path;
    }
    if (argc > first_path &&
            std::strcmp(argv[first_path], "--benchmark") == 0) {
        if (argc < first_path + 4 ||
                !parse_count(argv[first_path + 1], frames)) {
            usage(argv[0]);
            return 2;
        }
        first_path += 2;
    }
    const int path_count = argc - first_path;
    if (path_count != 2 && path_count != 3) {
        usage(argv[0]);
        return 2;
    }

    std::array<int16_t, RMDV_PCM_SAMPLES_PER_FRAME> pcm{};
    std::array<uint8_t, RMDV_AMBE_BYTES_PER_FRAME> ambe{};
    if (deterministic) {
        for (size_t i = 0; i < pcm.size(); ++i)
            pcm[i] = static_cast<int16_t>((static_cast<int>(i) * 521) %
                24000 - 12000);
    }
    if (path_count == 3) {
        FILE *input = std::fopen(argv[first_path + 2], "rb");
        if (input == nullptr || std::fread(pcm.data(), sizeof(pcm[0]),
                pcm.size(), input) != pcm.size()) {
            if (input != nullptr) std::fclose(input);
            std::fprintf(stderr, "cannot read one 160-sample PCM frame\n");
            return 2;
        }
        std::fclose(input);
    }

    rmdv_vocoder_t *vocoder = nullptr;
    auto status = rmdv_create(argv[first_path], argv[first_path + 1],
        &vocoder);
    if (status != RMDV_OK) {
        std::fprintf(stderr, "initialization failed: %s\n",
            rmdv_status_string(status));
        return 1;
    }

    std::chrono::nanoseconds worst{};
    const auto total_start = Clock::now();
    for (size_t i = 0; i < frames; ++i) {
        const auto start = Clock::now();
        status = rmdv_encode(vocoder, pcm.data(), pcm.size(), ambe.data(),
            ambe.size());
        const auto elapsed = Clock::now() - start;
        if (elapsed > worst) worst = elapsed;
        if (status != RMDV_OK) break;
    }
    const auto total = Clock::now() - total_start;
    rmdv_destroy(vocoder);
    if (status != RMDV_OK) {
        std::fprintf(stderr, "encoding failed: %s\n",
            rmdv_status_string(status));
        return 1;
    }

    const double total_ms =
        std::chrono::duration<double, std::milli>(total).count();
    const double worst_ms =
        std::chrono::duration<double, std::milli>(worst).count();
    std::printf("ambe=");
    print_frame(ambe);
    std::printf("frames=%zu total_ms=%.3f average_ms=%.3f worst_ms=%.3f "
        "deadline_20ms=%s\n", frames, total_ms, total_ms / frames, worst_ms,
        worst_ms <= 20.0 ? "met" : "missed");
    return 0;
}
