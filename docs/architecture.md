# Architecture

The module has one narrow responsibility:

    160 PCM samples -> MD-380 firmware under Dynarmic -> 9-byte DMR AMBE frame

## Boundaries

- The public header is C11-compatible and contains no C++ or Dynarmic types.
- rmdv_abi.cpp owns lifecycle and translates failures into stable status
  values. C++ exceptions do not cross the ABI.
- firmware_runtime.cpp transactionally reads and validates both images before
  copying either into the guest buffers.
- The vendored codec owns the guest ARM register setup, memory map, AMBE call,
  and DMR FEC/interleaving.
- Dynarmic owns ARMv7 execution and host JIT generation.

## Bounds

- Firmware: exactly 994,304 bytes.
- SRAM core: exactly 131,072 bytes.
- PCM input: exactly 160 signed 16-bit samples.
- Encoded output: exactly 9 bytes.
- One active instance per process.
- No firmware download, network access, audio device, or background thread.

The initialization path allocates emulator/JIT state. The per-frame encoding
API performs synchronous bounded work and does not retain the caller's PCM or
output pointers.

## Planned RadioOS adapter

RadioOS should load the shared library through a platform-owned optional codec
adapter. The DMR backend will receive only a generic synchronous encoder
operation. It will collect three 9-byte frames into the existing 27-byte
Rewind packet without learning about Dynarmic, firmware files, dynamic-library
APIs, or platform paths.
