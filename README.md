# NurMicroApi
A lightweight C API for Nordic ID NUR UHF RFID modules, meant for devices with limited resources
such as microcontrollers. It is C99 (plus anonymous unions) with no dependencies: no OS, no heap allocation and,
by default, no C library calls. The application provides the serial link and the buffers.

# Documentation
The developer documentation is at **https://nordicid.github.io/nur_nurapi_micro/**: a guide (porting, configuration, memory,
inventory, tag access, notifications, firmware update, errors) and a reference of every function
and the structures and constants they use, generated from the headers. It is a single Markdown file,
[nurmicroapi.api.md](https://nordicid.github.io/nur_nurapi_micro/nurmicroapi.api.md), that AI coding assistants can read directly;
[llms.txt](https://nordicid.github.io/nur_nurapi_micro/llms.txt) is a short summary for them.

To build it locally, run `python scripts/build_docs.py` (Python 3.8 or newer, no packages needed)
and open the result through a web server: `python -m http.server -d docs/output`.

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
* [examples/](examples/): console samples for Windows and Linux, one use case each; see
  [examples/README.md](examples/README.md) for the list, requirements and how to run them.
* [examples/mcu_template/](examples/mcu_template/): bare-metal starting point for a
  microcontroller, with UART stubs to fill in.

# Porting notes
A summary; the [Porting](https://nordicid.github.io/nur_nurapi_micro/viewer.html#porting) chapter of the documentation has the details.

## What to implement
The API is driven through `struct NUR_API_HANDLE` (see [source/NurMicroApi.h](source/NurMicroApi.h)).
Provide the transport functions for your platform's physical link (UART, USB or Ethernet):

* `TransportReadDataFunction`
* `TransportWriteDataFunction`

Also assign the `TxBuffer`/`RxBuffer` buffers and their lengths.

The read function also acts as the API's clock (wait ~1 ms when no data is available);
[examples/common/transport.h](examples/common/transport.h) describes the contract.
[transport_win32.c](examples/common/transport_win32.c),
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
* Commands and responses are handled as packed structures, which must match the protocol byte for
  byte. `source/NurProtocol.h` packs them for GCC-compatible compilers (GCC, Clang, Arm Compiler 6)
  and on `_WIN32` (`#pragma pack`); with other compilers (e.g. IAR) add your compiler's packing
  there.
* On a CPU that cannot do unaligned 2-, 4- or 8-byte accesses, define `CONFIG_MEMBER_ACCESS`: the
  `GET_*`/`SET_*` accessors then copy those fields byte by byte. Other field accesses stay direct,
  so this reduces but does not remove unaligned accesses.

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
Windows and Linux. It then deploys the documentation to GitHub Pages. If that step fails, re-run
it, or run Actions > Deploy docs > Run workflow from the release tag.

New or changed public functions need a doc comment in the header: CI runs
`python scripts/build_docs.py --check`, which fails on a missing or inconsistent one.

### License
All source files in this repository are provided under the terms specified in the [LICENSE](LICENSE) file.
