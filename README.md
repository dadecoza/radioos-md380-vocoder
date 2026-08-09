# RadioOS MD-380 vocoder

Optional Dynarmic-based AMBE+2 encoder for RadioOS.

The project runs selected functions from user-supplied TYT MD-380 firmware
inside the Dynarmic ARMv7 JIT. It converts one 20 ms frame of 8 kHz mono
signed-16 PCM (160 samples) into one 9-byte DMR AMBE+2/FEC frame.

It is deliberately a separate shared library:

- RadioOS remains usable without it.
- Platforms can choose another codec provider.
- No MD-380 firmware is built into RadioOS or this library.
- GPL and firmware provenance remain isolated and explicit.

This is an experimental amateur-radio interoperability project. AMBE and
AMBE+2 are trademarks of Digital Voice Systems, Inc. No affiliation or
endorsement is implied.

## Status

Milestone 1 provides:

- a versioned C ABI;
- x86-64 and ARM64 host support through Dynarmic;
- runtime loading of operator-supplied firmware;
- exact size and SHA-256 validation;
- PCM-to-DMR-frame encoding;
- a command-line probe;
- no networking, audio-device access, RadioOS dependency, or firmware
  downloader.

The current ABI supports one active vocoder instance per process. Calls must
be serialized by the consumer.

## Firmware

This repository and its build products contain **no TYT firmware**.

The operator supplies:

| File | Size | Required SHA-256 |
| --- | ---: | --- |
| D002.032.bin | 994,304 bytes | c0351f250a834660641bca3b06be931c80cc1ed0ef808356c550b99cd0f4c632 |
| d02032-core.img | 131,072 bytes | d40398183e9aa8db6288a62d9a0e0c233cb143ef5633680abd829cc03c719f66 |

D002.032.bin is the unwrapped MD-380 D2.32 application image. The upstream
md380tools project contains the tool used to unwrap an OEM update file. The
SRAM core image originates from the Dynarmic vocoder research project.

Do not commit either file. Both filenames are ignored.

## Build

Requirements:

- CMake 3.20 or newer
- a C++20 compiler
- Git
- Boost headers
- a supported Dynarmic host (currently x86-64 or ARM64)

Dynarmic is fetched at a pinned commit during configuration.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j
    ctest --test-dir build --output-on-failure

The products are:

- libradioos_md380_vocoder.so (or the platform equivalent)
- rmdv_probe

## Probe

Encode one silent frame:

    ./build/rmdv_probe D002.032.bin d02032-core.img

Encode the first 160 samples from a raw signed-16 little-endian PCM file:

    ./build/rmdv_probe D002.032.bin d02032-core.img frame.s16le

The utility prints the resulting nine bytes as one hexadecimal line. This is
intended for comparison against the native ARMv7 md380_vocoder library.

## C ABI

See include/radioos_md380_vocoder.h. The central call is rmdv_encode(), which
requires exactly 160 PCM samples and at least nine output bytes.

RadioOS integration is intentionally deferred until the standalone output is
verified against a known-good native encoder.

## License and provenance

This complete module is distributed under GPLv3. See LICENSE and NOTICE.md.
The user-supplied firmware is not covered by this repository's license and is
not distributed here.
