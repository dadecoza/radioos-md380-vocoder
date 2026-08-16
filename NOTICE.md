# Notices and provenance

RadioOS MD-380 vocoder is distributed under GNU GPL version 3.

## Incorporated components

| Component | Source | Revision | License |
| --- | --- | --- | --- |
| MD-380 Dynarmic vocoder | charlieh0tel/md380_vocoder_dynarmic | 55c9a2c6d502567380c7dfaf4a2e3cc4dd6d1dd5 | GPLv3 / GPL-2.0-or-later source headers |
| Native ARM vocoder reference | nostar/md380_vocoder | master inspected 2026-08-16 | GPL-2.0-or-later |
| Runtime-loader reference | greyfoxsolid/vocoder | 6e06469667e9ffbb506b408c56c57277904145f5 | GPLv3 |
| Dynarmic | yuzu-mirror/dynarmic | 9d4582339990d4eae53f1dc7160686920fc2075c | 0BSD and permissive dependencies |
| PicoSHA2 | okdshin/PicoSHA2 | vendored header | MIT |

The MD-380 codec source and tables are vendored so their exact reviewed
revision and GPL notices travel with the library. Dynarmic is fetched at its
pinned revision. PicoSHA2 validates operator-supplied firmware before it is
made executable by the guest JIT.

Local changes to the Dynarmic vocoder source are limited to:

- runtime-provided firmware and SRAM symbols instead of generated embedded
  firmware arrays;
- explicit emulator teardown;
- retaining the byte value on guest writes to the mapped firmware window;
- an explicit standard-library algorithm include.

The native backend is a new narrow adapter informed by the nostar ARM Linux
implementation. It reuses the vendored symbol addresses and FEC tables, adds
checked anonymous mappings, RW-to-RX protection, cache invalidation, Android
build support and fault containment, and does not copy or embed firmware.

## Firmware exclusion

The following files contain TYT firmware-derived bytes and must never be
committed or included in release archives:

- D002.032.bin
- d02032-core.img

They are supplied by the operator at runtime. The library validates the exact
known sizes and SHA-256 digests before initializing Dynarmic.

## RadioOS separation

This repository is an optional GPL shared-library implementation of a generic
voice-codec capability. It is not part of the RadioOS core, DMR protocol
backend, UI, or platform layer. Consumers must independently evaluate the
licensing consequences of loading or distributing this library.
