# RadioOS MD-380 vocoder

Standalone AMBE+2 encoder using operator-supplied TYT MD-380 firmware. It
converts exactly one 20 ms frame of 8 kHz mono signed-16 PCM (160 samples) into
one nine-byte DMR AMBE+2/FEC frame. RadioOS, networking, audio devices and a UI
are deliberately outside this repository.

## Backends and status

The public versioned `rmdv_*` C ABI is unchanged. CMake selects one internal
backend:

| Target | Backend | Status |
| --- | --- | --- |
| x86-64 Linux | Dynarmic ARMv7 JIT | Supported |
| ARM64 Linux | Dynarmic ARMv7 JIT | Supported |
| ARMv7 Linux / Android `armeabi-v7a` | direct Thumb-2 execution | Experimental |

The native backend was executed on the physical Android 8.1 BQ268 on
2026-08-16. Silence and deterministic non-silent outputs matched Dynarmic; a
100-frame run averaged 0.535 ms with a 0.911 ms worst frame, so every observed
frame met the 20 ms deadline. Results can vary with device load and must not be
treated as a hard real-time guarantee.

`RMDV_BACKEND=AUTO` makes this selection; `DYNARMIC` and `NATIVE_ARMV7` can be
selected explicitly. The native backend contains no JIT or full-system
emulator. It maps only the validated application image, 128 KiB TCRAM and
128 KiB SRAM at the addresses used by the isolated encoder.

Native execution is technically plausible because the selected MD-380 routine
uses the ARMv7 Thumb-2/AAPCS subset available to ARMv7-A user mode. It is not
enough that both CPUs are “ARM32”: the entry address must have its Thumb bit
set, the Cortex-M memory addresses must be recreated, and firmware that touches
privileged or radio-peripheral state would not work. The selected encoder and
captured SRAM image avoid those dependencies in the upstream ARMv7 Linux
implementation.

Android remains device-policy dependent. The process must reserve
`0x0800c000`, `0x10000000` and `0x20000000`, and Android/SELinux must allow the
validated anonymous firmware mapping to transition from writable to
read/execute. The implementation never holds a W+X mapping, explicitly flushes
the instruction cache, validates exact sizes/hashes before mapping, and reports
mapping, protection, illegal-instruction and memory-fault failures through the
existing emulator error. It performs no allocation or file I/O during encode.

## Firmware

This repository and its build products contain **no TYT firmware**. The
operator supplies:

| File | Size | Required SHA-256 |
| --- | ---: | --- |
| `D002.032.bin` | 994,304 bytes | `c0351f250a834660641bca3b06be931c80cc1ed0ef808356c550b99cd0f4c632` |
| `d02032-core.img` | 131,072 bytes | `d40398183e9aa8db6288a62d9a0e0c233cb143ef5633680abd829cc03c719f66` |

The first file is the unwrapped D2.32 application. `md380tools` provides the
OEM-update unwrapping tool; the SRAM core comes from the cited Dynarmic
research. Files are ignored by Git and are never downloaded by this project.
Host compatibility does not grant a firmware licence or establish provenance:
operators remain responsible for lawful acquisition and use.

## Host build and tests

Requirements are CMake 3.20+, C++20, Git and Boost headers. Dynarmic is fetched
at a pinned revision.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DRMDV_TEST_FIRMWARE=/path/to/D002.032.bin \
  -DRMDV_TEST_CORE=/path/to/d02032-core.img
cmake --build build -j
ctest --test-dir build --output-on-failure
```

The firmware-backed test covers silence, deterministic non-silent PCM,
reference output, invalid files/sizes/hashes, nulls, inactive handles and short
buffers. Without the two test cache variables, firmware-free ABI tests still
run.

## BQ268 (Android 8.1/API 27) probe

Enable USB debugging, connect exactly one BQ268 (or set `ANDROID_SERIAL`), then
run from the repository root:

```sh
./tools/run_bq268_probe.sh /path/to/D002.032.bin /path/to/d02032-core.img
```

The script finds the NDK through `ANDROID_NDK_HOME`, `ANDROID_NDK_ROOT`, SDK
environment variables or common SDK paths; builds an Android API-27 PIE for
`armeabi-v7a`; validates both images before transfer; and uses only
`/data/local/tmp/rmdv-bq268-probe`. Its exit trap removes the two remote images,
probe and directory using explicit paths. Root is not required.

Expected silence is `ambe=bbea81724272006a6f`; the deterministic equivalence
fixture is `ambe=99cca3708fae5deaab`. The final report includes 100 frames,
total/average/worst encode time, and whether every observed call met 20 ms.
Failure to reserve the exact addresses or obtain RX permission is an Android
kernel/SELinux limitation, not an instruction emulator failure.

## C ABI and limitations

See `include/radioos_md380_vocoder.h`. There is one active instance per process
and calls must be serialized. The native signal guard is process-global for
the duration of each firmware call, reinforcing that restriction. Only the
known D2.32 encoder path is supported; decoding, other firmware revisions,
radio peripherals and a complete Cortex-M environment are not.

The project is GPLv3; see `NOTICE.md` for source provenance and `LICENSE` for
terms. AMBE and AMBE+2 are trademarks of Digital Voice Systems, Inc.; no
affiliation or endorsement is implied.
