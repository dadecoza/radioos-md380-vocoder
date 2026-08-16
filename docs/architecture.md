# Architecture

The module has one narrow responsibility:

```text
160 PCM samples -> validated firmware runtime -> 9-byte DMR AMBE frame
```

## Stable boundary and backend selection

`include/radioos_md380_vocoder.h` is C11-compatible and exposes ABI version 1.
`rmdv_abi.cpp` owns the single-instance lifecycle and stable errors;
`firmware_runtime.cpp` reads and validates both complete images before passing
bytes to `runtime_backend.h`. C++ exceptions and native firmware faults do not
cross the ABI.

At configure time, `AUTO` selects native execution only for 32-bit ARM
(`armeabi-v7a` on Android) and Dynarmic otherwise. The Dynarmic implementation
retains the established guest register setup, memory model and FEC packing. The
native implementation reuses the same addresses and packing tables without
bringing a JIT to the constrained target.

## Why direct execution can work—and where it cannot

The MD-380 is Cortex-M4 (ARMv7E-M), while the BQ268 application CPU is ARMv7-A.
They are different profiles. Direct execution is limited to the encoder routine
because inspection of upstream native and Dynarmic implementations establishes:

- the selected routine is Thumb-2 and the call uses an odd function pointer;
- its arguments follow 32-bit AAPCS (four registers, remaining words on stack);
- its code/data accesses fit the captured flash, TCRAM and SRAM windows;
- the path does not intentionally execute privileged Cortex-M exception/control
  instructions or access radio peripherals.

This does not make arbitrary MD-380 firmware executable. Any incompatible
ARMv7E-M-only instruction, privileged operation, missing peripheral, bad memory
access or Android execution denial is trapped and returned as
`RMDV_ERR_EMULATOR` for this experimental backend.

## Native memory and protection lifecycle

| Guest address | Size | Initial | Steady state | Content |
| --- | ---: | --- | --- | --- |
| `0x0800c000` | 1 MiB | RW | RX | validated 994,304-byte application + zero tail |
| `0x10000000` | 128 KiB | RW | RW | zeroed TCRAM |
| `0x20000000` | 128 KiB | RW | RW | validated core image / working state |

Mappings must land exactly; `MAP_FIXED_NOREPLACE` is preferred and a checked
address hint supports older Android kernels. Firmware is copied while writable,
the instruction cache is invalidated, and `mprotect` removes write access while
adding execute access. Partial initialization unmaps everything. Teardown
unmaps explicit ranges. Per-frame work is synchronous, allocation-free and
filesystem-free.

Android API 27 permits a PIE executable under `/data/local/tmp`, but actual low
address availability and anonymous executable-memory SELinux policy are device
properties. The BQ268 runner is therefore the feasibility probe: successful
reference-equivalent frames prove instruction, ABI, mapping and policy
compatibility together; an initialization error isolates mapping/W^X policy,
while a caught encode fault identifies instruction or firmware-dependency
incompatibility.

## Bounds and exclusions

- Firmware: exactly 994,304 bytes and one supported SHA-256.
- SRAM core: exactly 131,072 bytes and one supported SHA-256.
- Input/output: exactly 160 signed 16-bit samples and at least nine bytes.
- One serialized active instance; no radio OS, peripherals, network, audio
  device, downloader, background thread or general firmware emulation.

Firmware licence/provenance is independent of CPU/Android compatibility. No
firmware-derived file is committed, downloaded, built in or intentionally left
on the device by the runner.
