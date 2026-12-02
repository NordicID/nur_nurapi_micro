# NurMicroApi
A lightweight C API for Nordic ID NUR UHF RFID modules, meant for devices with limited resources
such as microcontrollers. It is plain C99 with no dependencies: no OS, no heap allocation and,
by default, no C library calls. The application provides the serial link and the buffers.

# Quick start
Build the library and the console samples (Linux: GCC or Clang; Windows: MinGW-w64):

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
build/examples/example_connect --port COM7          # or /dev/ttyACM0 on Linux
```

To use the API in your own build, compile [source/NurMicroApi.c](source/NurMicroApi.c) with
[source/](source/) on the include path, or add this repository with CMake's `add_subdirectory`
and link the `nurmicroapi` target (samples are then not built).

# Examples
* [examples/](examples/): console samples for Windows and Linux, one use case each
  (connect, inventory, select filter, inventory + read, tag memory, lock/kill, events, module
  setup, firmware update). See [examples/README.md](examples/README.md).
* [examples/mcu_template/](examples/mcu_template/): bare-metal starting point for a
  microcontroller, with UART stubs to fill in.

# Porting notes

## What to implement
The API is driven through `struct NUR_API_HANDLE` (see [source/NurMicroApi.h](source/NurMicroApi.h)).
Provide the transport functions for your platform's physical link (UART, USB or Ethernet):

* `TransportReadDataFunction`
* `TransportWriteDataFunction`

Also assign the `TxBuffer`/`RxBuffer` buffers and their lengths.

The API has no clock: a timeout passed to it counts calls to the read function, so the read
function should wait about 1 ms when no data is available. It must also set `*bytesRead`
(0 on timeout). [examples/common/transport.h](examples/common/transport.h) describes the full
contract; [transport_win32.c](examples/common/transport_win32.c),
[transport_posix.c](examples/common/transport_posix.c) and
[mcu_template/nur_port.c](examples/mcu_template/nur_port.c) implement it.

## Unsolicited notifications
Set the `UnsolEventHandler` function in `struct NUR_API_HANDLE`, then call `NurApiWaitEvent()` to wait for
unsolicited notifications from the module. The handler is also called for notifications that
arrive while another command is waiting for its response.

Streaming functions are not recommended with the micro API.

## Configuration
[source/NurApiConfig.h](source/NurApiConfig.h) controls which functions are included, excluded or implemented
by the API, e.g. `nurMemcpy`, `nurMemset` and `nurStrncpy` versus the C library equivalents, the CRC-16
implementation, the generic read/write functions and default timeouts.
To customize the build without modifying the API sources, define `NUR_INCLUDE_CONFIG` to the name of your own
configuration header (e.g. `-DNUR_INCLUDE_CONFIG=my_nur_config.h`). Compile both the library and your
application with the same definition, so both see the same options.

## Memory and alignment
* The RX buffer must hold the largest response you receive. Fetching tags one at a time
  (`NurApiFetchTagAt`) instead of all at once (`NurApiFetchTags`) keeps that small, and a low Q
  value (e.g. 2 or 3) with a higher session (2 or 3) keeps the number of tags per inventory down.
* The TX buffer must hold the largest command you send; the API does not check its length.
* If your MCU allows unaligned access to 2-, 4- or 8-byte variables, handling command parameters in packed
  structures makes the code more readable. On architectures that do not, define `CONFIG_MEMBER_ACCESS` to use
  byte-by-byte copying.

# NUR low-level protocol docs
See [nur_sdk/Embedded MCU](https://github.com/NordicID/nur_sdk/tree/master/embedded).

# Versioning
This project follows [Semantic Versioning](https://semver.org). The current version is defined in
[source/NurMicroApi.h](source/NurMicroApi.h) (`NUR_MICRO_API_VERSION_*`) and changes are listed in [CHANGELOG.md](CHANGELOG.md).

## Releasing
1. Move the `[Unreleased]` entries in `CHANGELOG.md` under a new `## [X.Y.Z] - YYYY-MM-DD` heading and update the compare links.
2. Bump `NUR_MICRO_API_VERSION_MAJOR/MINOR/PATCH` in `source/NurMicroApi.h`.
3. Run `scripts/version.sh check` and merge the change to `master`.
4. Tag and push: `git tag vX.Y.Z && git push origin vX.Y.Z`.

The release workflow verifies the tag against the header and changelog, runs CI, and publishes a
GitHub release with the notes from `CHANGELOG.md`, source archives and the sample programs for
Windows and Linux.

### License
All source files in this repository are provided under the terms specified in the [LICENSE](LICENSE) file.
