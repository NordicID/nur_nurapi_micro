# Plan: Cross-platform samples, tools/ console and build/CI rework

Branch: `versioning-and-ci` (all phases land on this one branch, one commit per phase or task group).

## Goal
Replace the monolithic Windows-only `WinMicroTest/uAPITest` with:
- small, use-case-specific, well documented console samples under `examples/` that build and run on **Windows and Linux**,
- a bare-metal `mcu_template` showing how to port the API to a microcontroller,
- the existing interactive test console moved to `tools/nur_console/`, cross-platform and with known bugs fixed,
- a single CMake build at the repository root, built in CI on Linux (gcc, clang), MinGW-w64 (Windows) and arm-none-eabi.

> **Decision (2026-12-02):** MSVC is not supported. Windows builds use MinGW-w64 (CI: cross-compiled on Ubuntu;
> local: WinLibs GCC). No MSVC-specific flags, defines or project files.

## Constraints and decisions
- The library (`source/`) stays platform independent and is not changed except where a bug blocks the samples.
- All platform-specific code (serial port, console I/O) lives in `examples/common/` and `tools/nur_console/`.
- Samples are non-interactive: configured by command-line arguments (`--port COM3` / `--port /dev/ttyUSB0`, `--baud 115200`), so they can be run from scripts.
- Destructive operations (kill, lock, permalock, firmware update) refuse to run without an explicit `--confirm`.
- The transport keeps its state in `hApi->UserData` (no file-level globals), so the pattern works with more than one handle.
- The library and all samples/tools are compiled with the same `NUR_INCLUDE_CONFIG=examples/common/nur_sample_config.h`
  so configuration options (e.g. `HAVE_ERROR_MESSAGES`) are visible to both. (`NurMicroApi.c` includes `NurApiConfig.h`
  but applications only see the defaults block in `NurMicroApi.h`; mixing them silently mismatches.)
- Use `NUR_ERROR_*` names, never numeric error codes.
- 0.9.0 is not tagged yet, so this work is part of the initial release: `CHANGELOG.md` stays "Initial versioned release."
- Hardware verification cannot run in CI; tasks marked **(manual)** need a NUR reader and are done by a developer.

## Sample file convention
Every sample is one `.c` file of roughly 100–200 lines that starts with a header comment in this shape:

```c
/*
 * 02_inventory - Basic inventory
 *
 * Shows:   Clearing the module tag buffer, running a single inventory with the
 *          module's default settings and fetching the results one tag at a time.
 * API:     NurApiClearTags, NurApiInventory, NurApiFetchTagAt
 * Memory:  Fetching one tag at a time needs only one NUR_IDBUFFER_ENTRY of RX buffer;
 *          NurApiFetchTags fetches all at once but needs room for the whole response.
 * Usage:   example_inventory --port COM3 [--baud 115200]
 */
```

Comments in the body explain *why* (parameter meaning, Gen2 concepts, memory trade-offs), not just *what*.

---

## Phase 0 - Commit pending work
- [x] **P0.1** Commit the staged versioning/CI/Arduino-removal changes as one commit.
- [x] **P0.2** Commit this plan file.

## Phase 1 - Build infrastructure
- [x] **P1.1** Add root `CMakeLists.txt` (CMake >= 3.20, C99): static library target `nurmicroapi` from `source/`,
  public include dir `source/`, options `NUR_BUILD_EXAMPLES` (ON) and `NUR_BUILD_TOOLS` (ON).
- [x] **P1.2** Add `examples/common/nur_sample_config.h` (enables `HAVE_ERROR_MESSAGES`, keeps other defaults) and apply
  `NUR_INCLUDE_CONFIG` to `nurmicroapi` and everything linking it.
- [x] **P1.3** Warnings: `-Wall -Wextra -Werror` (gcc/clang) for examples and tools only
  (not the library yet).
- [x] **P1.4** Add `build/` to `.gitignore` if not already covered.

**Done when:** `cmake -S . -B build && cmake --build build` builds the library on Linux and Windows.

## Phase 2 - Shared platform layer (`examples/common/`)
- [ ] **P2.1** `transport.h`: `int nur_transport_open(struct NUR_API_HANDLE *h, const char *port, uint32_t baud)`,
  `void nur_transport_close(struct NUR_API_HANDLE *h)`. Port is a name (`COM3`, `/dev/ttyUSB0`), not a number.
- [ ] **P2.2** `transport_win32.c`: port of `SerialTransport.c` (handle in `UserData`, `\\.\COMn` for all ports,
  check `GetCommState`/`SetCommState` results, 8N1, no flow control).
- [ ] **P2.3** `transport_posix.c`: termios raw mode (`cfmakeraw`), 8N1, `poll()`-based read with ~1 ms timeout
  returning `NUR_ERROR_TR_TIMEOUT` when nothing arrives (same contract as Win32), `EIO`/`ENXIO`/`ENODEV` ->
  `NUR_ERROR_TR_NOT_CONNECTED`, baud mapping incl. 38400/115200/230400/500000/1000000 where the platform defines them.
- [ ] **P2.4** `sample_common.h/.c`:
  - `nur_sample_init(argc, argv, &opts)` parses `--port`, `--baud`, `--confirm`, `--help` and prints usage;
  - static RX/TX buffers (`NUR_MAX_RCV_SZ` / `NUR_MAX_SEND_SZ`) and handle setup;
  - `nur_sample_connect()` opens transport, pings, checks the module is in application mode ('A');
  - `nur_hex_to_bin()` with explicit output capacity, rejects odd length/non-hex input;
  - `nur_print_error(const char *what, int rc)` using `NurApiGetErrorMessage`;
  - `nur_print_hex()`, `nur_sleep_ms()`.
- [ ] **P2.5** Select transport source in CMake by platform (`WIN32` vs `UNIX`); link `ws2_32` only where needed.

**Done when:** common library builds on Linux and MinGW-w64 with zero warnings.

## Phase 3 - Basic samples
- [ ] **P3.1** `examples/01_connect/`: connect, ping, versions, reader info, device caps; prints TX power range.
- [ ] **P3.2** `examples/02_inventory/`: clear tags, inventory, fetch one by one; `--all` switches to `NurApiFetchTags`
  and the comments explain the memory trade-off.
- [ ] **P3.3** `examples/03_select/`: `NurApiInventoryEx` with an EPC prefix from `--epc-prefix 30`; explain
  SL flag, session/target, `address = 32` (skip CRC + PC), filter action.
- [ ] **P3.4** `examples/04_inventory_read/`: EPC + TID in one inventory via `NurApiSetInventoryReadConfig`;
  always restores the previous config, also on error.
- [ ] **P3.5 (manual)** Run 01-04 against a reader on Windows and Linux.

## Phase 4 - Tag access samples
- [ ] **P4.1** `examples/05_tag_memory/`: subcommands `read`, `write-epc`, `write-user`; singulation by `--epc`,
  optional `--password`; explains banks, word addressing and word-aligned writes (`NUR_ERROR_*` for alignment).
- [ ] **P4.2** `examples/06_lock_kill/`: subcommands `lock`, `kill`, `permalock-get`, `permalock-set`; requires
  `--confirm` for anything that changes the tag; documents lock mask/action bits with a reference to the Gen2 spec section.
- [ ] **P4.3 (manual)** Run 05-06 against test tags (use sacrificial tags for kill/permalock).

## Phase 5 - Module samples
- [ ] **P5.1** `examples/07_events/`: register `UnsolEventHandler`, enable hop/tune events, run inventories and
  `NurApiWaitEvent`; restores original opFlags on exit.
- [ ] **P5.2** `examples/08_module_setup/`: get setup; `--tx-level`, `--antenna-mask`, `tune --antenna N
  [--autotune]`; prints dBm/mW from device caps.
- [ ] **P5.3** `examples/09_fw_update/`: `--file app.bin --confirm`; enter boot, program with progress,
  return to app mode; notes USB re-enumeration. Frees buffers on all error paths.
- [ ] **P5.4 (manual)** Run 07-09 against a reader (firmware update with a known-good image).

## Phase 6 - MCU porting template
- [ ] **P6.1** `examples/mcu_template/`: `main.c` + `nur_port.c` with stubbed UART HAL (`uart_write`,
  `uart_read_timeout`, `millis`), static buffers, minimal config header (no error messages, no generic read/write),
  main loop doing ping + inventory. Heavily commented, board independent.
- [ ] **P6.2** Not part of the host CMake build; compiled in CI with `arm-none-eabi-gcc -mcpu=cortex-m0 -mthumb -Os -c`
  and size reported (`arm-none-eabi-size`).

## Phase 7 - Move the interactive console to `tools/nur_console/`
- [ ] **P7.1** `git mv` `uAPITest.c` -> `tools/nur_console/nur_console.c` (keeps history); use `examples/common` transport.
- [ ] **P7.2** Add `console_io.h` with `win32` (`_getch`, `cls`) and `posix` (termios raw single key, ANSI clear)
  implementations; take port/baud from arguments or prompt.
- [ ] **P7.3** Fix known bugs: unbounded `scanf("%s")`, `HexStringToBin` over-read and wrong return value,
  `NurApiProgramFile` leak and global-handle use, numeric error codes (4106/4110), `%d` into `uint32_t`,
  missing `gConnected` checks, typos; add a y/N confirmation before kill/lock/permalock/update/carrier.
- [ ] **P7.4** Delete `WinMicroTest/` (`.sln`, `.vcproj`, `.vcxproj*`, `CMakeLists.txt`, mingw script, `targetver.h`,
  `SerialTransport.c`).
- [ ] **P7.5** `tools/README.md`: what the console is for (manual hardware testing), how to build and run.
- [ ] **P7.6 (manual)** Smoke-test the console on Windows and Linux.

## Phase 8 - CI and release
- [ ] **P8.1** `ci.yml`: replace WinMicroTest jobs with root CMake builds: ubuntu gcc, ubuntu clang, MinGW cross
  (ubuntu); no MSVC job; keep library-only matrix and version check; add `mcu_template` arm-none-eabi job.
- [ ] **P8.2** Add a CMake toolchain file `cmake/mingw-w64-x86_64.cmake` for the MinGW job.
- [ ] **P8.3** `release.yml`: attach `nur_console` for `win64` and `linux-x86_64` (zip/tar.gz) instead of `uAPITest.exe`;
  include `examples/` in the source archive; update `SHA256SUMS`.

**Done when:** CI is green on all jobs for the branch.

## Phase 9 - Documentation
- [ ] **P9.1** `examples/README.md`: table of samples (what each shows, key API calls), build instructions for
  Windows (MinGW-w64, e.g. WinLibs or MSYS2) and Linux, how to find the port name (`COMn`, `/dev/ttyUSB*`, `dialout` group).
- [ ] **P9.2** Root `README.md`: replace the WinMicroTest section with Examples / MCU template / Tools; build quick start;
  point Porting notes at `examples/mcu_template/` and `examples/common/transport_*.c`.
- [ ] **P9.3** Final review of every sample header comment against the convention above.
- [ ] **P9.4** Delete this plan file before merging (or keep it if the team wants it in history).

---

## Risks / open points
- `NUR_MAX_RCV_SZ` / `NUR_MAX_SEND_SZ` sizes on hosts vs MCUs: samples use the defaults; `mcu_template` documents
  how to shrink them.
- POSIX non-standard baud rates (500000/1000000) are Linux-specific; guard with `#ifdef B500000` etc.
- USB-connected readers re-enumerate after boot-mode switch; samples 09 and the console document that the port must
  be reopened.
- `.vscode/settings.json` (untracked, local) points CMake at `WinMicroTest/`; update locally after Phase 7.
