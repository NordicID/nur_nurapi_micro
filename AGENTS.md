# AGENTS.md

## Project Overview

NurMicroApi is a lightweight C host API for Nordic ID NUR UHF RFID modules, intended for resource-constrained targets (microcontrollers, Arduino). It builds NUR protocol packets, sends them over a user-supplied transport (UART/USB/Ethernet), and parses/validates responses and unsolicited notifications. The repository root is also a publishable Arduino library (`NurMicroApi`). Protocol reference: [nur_sdk/embedded](https://github.com/NordicID/nur_sdk/tree/master/embedded).

## Tech Stack

- **Language:** C (C89-compatible style: declarations at top of block, no VLAs, no dynamic allocation). Headers are `extern "C"`-safe for Arduino C++.
- **Library dependencies:** none beyond `<stdint.h>` (and `<string.h>` only if the `nur*` replacements are disabled).
- **Arduino:** `library.properties` (version `1.1.0`, `architectures=*`), example tested on Arduino Pro Mini (`arduino:avr:pro`).
- **Windows test app:** Visual Studio 2022 solution (`WinMicroTest.sln`, Win32) or CMake ≥ 3.20 + Ninja, cross-compiled with MinGW-w64 (gcc) in Docker.
- **Build tooling:** Docker (`debian:bookworm-slim` images), `arduino-cli` 1.1.1, `arduino-lint` 1.3.0.

## Project Structure

```
src/                      Single copy of the API (used by Arduino and WinMicroTest)
  NurMicroApi.h           Public API, NUR_API_HANDLE, constants, GET_/SET_ access macros
  NurMicroApi.c           Packet framing/state machine + all NurApi* command implementations
  NurProtocol.h           Wire protocol: command IDs, error codes, packed param/resp structs, Packet* macros
  NurApiConfig.h          Compile-time feature switches (HAVE_*, CONFIG_*, timeouts)
examples/NurExample/      Arduino sketch: inventory loop over SoftwareSerial
WinMicroTest/
  CMakeLists.txt          CMake build of uAPITest (pulls sources from ../src)
  WinMicroTest.sln        VS solution
  uAPITest/uAPITest.c     Interactive console test menu (handle_* functions)
  uAPITest/SerialTransport.c  Win32 COM-port transport implementation
docker/                   arduino.Dockerfile, mingw.Dockerfile, common.sh (run_in_docker helper)
build_arduino.sh, build_x86.sh, build_x64.sh   Docker-based build entry points
build/                    Build output (generated; do not edit)
library.properties, keywords.txt   Arduino Library Manager metadata
notes_to_developer.txt    Porting notes (transport, events, alignment)
```

## Key Architecture Patterns

- **Handle-based, caller-owned memory.** All state lives in `struct NUR_API_HANDLE` (in [src/NurMicroApi.h](src/NurMicroApi.h)). The application supplies `TxBuffer`/`RxBuffer` and their lengths, plus callbacks. The library never allocates.
- **Pluggable transport.** The app implements `TransportReadDataFunction` / `TransportWriteDataFunction` (`pTransportReadDataFunction` signature). Read returns `NUR_ERROR_TR_TIMEOUT` when no data; see `nur_serial_read` in [examples/NurExample/NurExample.ino](examples/NurExample/NurExample.ino) and [WinMicroTest/uAPITest/SerialTransport.c](WinMicroTest/uAPITest/SerialTransport.c).
- **Callbacks:** `UnsolEventHandler` (unsolicited notifications), `UnexpectedCmdHandler` (response for a different cmd), `IgnoredByteHandler` (non-packet bytes). `NurApiWaitEvent()` waits for unsolicited events only (`cmd == 0`).
- **Command flow** (every `NurApiXxx` function follows this):
  1. Serialize parameters into `TxPayloadDataPtr` with `PacketByte/PacketWord/PacketDword/PacketBytes` (from [src/NurProtocol.h](src/NurProtocol.h)), accumulating `payloadLen`.
  2. Call `NurApiXchPacket(hNurApi, NUR_CMD_xxx, payloadLen, DEF_TIMEOUT)` — builds header + CRC16 (`NurApiSetupPacket`), writes, then reads and feeds `NurApiHandlePacketData()` until a packet for `cmd` arrives; sends ACK if requested; dispatches unsolicited packets.
  3. On `NUR_SUCCESS`, read from `hNurApi->resp` (union `struct NUR_CMD_RESP`) with length `hNurApi->respLen` (payload excluding cmd, status, CRC). **Always bounds-check against `respLen`** before reading.
- **Receive state machine** in `NurApiHandlePacketData()`: `STATE_IDLE → STATE_HDR → STATE_PAYLOAD → STATE_PACKETREADY` (`STATE_RXBUFERROR` on overflow). Header checksum is XOR; payload uses CRC-16/CCITT. Note: `packetHandlerState` is a file-static, so the API is single-instance/not thread-safe.
- **TxBuffer is reused as the raw read buffer** in `NurApiXchPacket`; responses are assembled in `RxBuffer`. Don't hold pointers into TxBuffer across an exchange.
- **Wire structs** in `NurProtocol.h` are packed (`#pragma pack(1)` on `_WIN32`, `NUR_PACKED` elsewhere). Multi-byte wire values are little-endian; use `GET_WORD/GET_DWORD` (byte-wise when `CONFIG_MEMBER_ACCESS` is defined for alignment-strict MCUs) or `BytesToWord/BytesToDword`.
- **Configuration:** `NurApiConfig.h` toggles features (`HAVE_NUR_MEMSET/MEMCPY/STRNCPY`, `IMPLEMENT_CRC16`, `HAVE_CRC16_LOOKUP`, `HAVE_ERROR_MESSAGES`, `CONFIG_GENERIC_READ/WRITE`, `CONFIG_MEMBER_ACCESS`). Users can inject their own config without editing the library via `-DNUR_INCLUDE_CONFIG=myconfig.h`.
- **Logging hooks:** `LOGIFERROR(x)` / `RETLOGERROR(x)` are no-ops by default; can be predefined to print.

## Coding Rules

- Keep it small: this targets 8-bit MCUs with ~2 KB RAM. No `malloc`, no `printf` in library code, no large stack buffers, no new static tables unless guarded by a config flag.
- Use `nurMemcpy` / `nurMemset` / `nurStrncpy` in `src/`, never the libc functions directly.
- Use fixed-width types (`uint8_t`, `uint16_t`, `uint32_t`, `int32_t`). Return `int` error codes (`NUR_SUCCESS` / `NUR_ERROR_*` from `NurProtocol.h`).
- Validate every length coming from the module against `respLen` and destination sizes; return `NUR_ERROR_INVALID_PACKET` / `NUR_ERROR_INVALID_LENGTH` / `NUR_ERROR_BUFFER_TOO_SMALL` rather than over-reading. Guard against unsigned underflow.
- C89-compatible: declare variables at the start of a block; `/* */` or `//` comments both exist, `//` is fine.
- Tabs for indentation in `src/`; braces on their own line for functions (match surrounding code).
- New public functions: prototype in `NurMicroApi.h` with `NUR_API int NURAPICONV`, definition in `NurMicroApi.c` with `int NURAPICONV`.
- Keep `src/` as the only copy of sources. Do not duplicate into `examples/` or `WinMicroTest/`.
- Keep the repository root a valid Arduino library (must pass `arduino-lint --library-manager submit --compliance strict`). Don't put executables or stray build output outside `build/`.
- Don't change wire structs in `NurProtocol.h` unless matching the module firmware protocol.
- Streaming (continuous inventory) functions are discouraged for MCU usage (see `notes_to_developer.txt`).

## Naming Conventions

- Public API: `NurApi<Verb><Noun>` (e.g. `NurApiGetReaderInfo`, `NurApiSetGen2XConfig`). First parameter is always `struct NUR_API_HANDLE *hNurApi`.
- Protocol commands: `NUR_CMD_<NAME>`; params/resp structs: `struct NUR_CMD_<NAME>_PARAMS` / `struct NUR_CMD_<NAME>_RESP`; response union members in `struct NUR_CMD_RESP` (e.g. `resp->gen2x`, `resp->diagreport`, `resp->rawdata`).
- Errors: `NUR_ERROR_*`; success: `NUR_SUCCESS` / `NUR_NO_ERROR`.
- Callback typedefs: `p<Name>Function` / `p<Name>Handler`.
- Config switches: `HAVE_*` (provide/replace implementation), `CONFIG_*` (feature inclusion), `IMPLEMENT_*`.
- Static helpers in `.c`: PascalCase (`TranslateTagError`, `CalculateHeaderCheckSum`). Test app handlers: `handle_<feature>()` in `uAPITest.c`.

## Common Operations

### Add a new module command

1. Add/verify `NUR_CMD_xxx` and its `_PARAMS` / `_RESP` structs (and the `struct NUR_CMD_RESP` union member) in [src/NurProtocol.h](src/NurProtocol.h).
2. Add the prototype to [src/NurMicroApi.h](src/NurMicroApi.h).
3. Implement in [src/NurMicroApi.c](src/NurMicroApi.c) following the existing pattern, e.g. `NurApiDiagGetConfig`:
   ```c
   uint16_t payloadLen = 0;
   uint8_t *payloadBuffer = TxPayloadDataPtr;
   PacketByte(payloadBuffer, NUR_CMD_DIAG_CFG, &payloadLen);
   error = NurApiXchPacket(hNurApi, NUR_CMD_DIAG, payloadLen, DEF_TIMEOUT);
   if (error == NUR_SUCCESS) {
       if (hNurApi->respLen >= sizeof(struct NUR_CMD_DIAG_CFG_PARAMS)) { /* read resp */ }
       else error = NUR_ERROR_INVALID_LENGTH;
   }
   ```
4. If optional/large, wrap in a `CONFIG_*` flag in `NurApiConfig.h`.
5. Add a `handle_xxx()` menu entry in [WinMicroTest/uAPITest/uAPITest.c](WinMicroTest/uAPITest/uAPITest.c) (`options()` + `do_command()`).
6. Add new public identifiers to [keywords.txt](keywords.txt) for Arduino IDE highlighting.
7. Build all three targets (below).

### Port to a new MCU

Implement the read/write transport callbacks, allocate Rx/Tx buffers, fill `NUR_API_HANDLE` (see `nur_init_handle` in the example), and enable `CONFIG_MEMBER_ACCESS` if the CPU faults on unaligned access.

### Release a new Arduino library version

Bump `version=` in [library.properties](library.properties), run `LINT=1 ./build_arduino.sh`, tag the release.

## Build & Test Commands

All scripts run in Docker (Git Bash on Windows works); output goes to `build/`.

```bash
./build_arduino.sh                  # compile examples/NurExample for arduino:avr:pro -> build/arduino
FQBN=arduino:avr:uno ./build_arduino.sh   # other board
LINT=1 ./build_arduino.sh           # also run arduino-lint (Library Manager, strict)
./build_x86.sh                      # MinGW i686 cross-compile of uAPITest -> build/x86
./build_x64.sh                      # MinGW x86_64 cross-compile of uAPITest -> build/x64
```

Native Windows (Visual Studio 2022):

```powershell
& "C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe" WinMicroTest\WinMicroTest.sln /p:Platform=Win32
```

Plain CMake: `cmake -S WinMicroTest -B build/local && cmake --build build/local`.

### Testing

- There is **no automated unit test framework**. Verification is:
  1. All targets compile cleanly (Arduino AVR is the strictest for RAM/size and C++ compatibility).
  2. `arduino-lint` passes for library changes.
  3. Manual hardware testing with `uAPITest.exe` (interactive menu; connection set up in `InitNurApiHandle`) or the Arduino sketch against a real NUR module.
- Known issue: `uAPITest.c` `handle_readTag()` calls `NurApiReadTag` with a missing argument and fails to compile; `NurMicroApi.c` itself compiles.
- When changing packet parsing, reason carefully about malformed/short packets (see bounds checks in `NurApiHandlePacketData` and `NurApiGetReaderInfo`).

## Commit Conventions

Short lowercase prefix messages, optionally with Jira key: `ELP-461: feat: Gen2X support`, `fix: header dependency`, `add: missing error codes`, `docs: ...`.
