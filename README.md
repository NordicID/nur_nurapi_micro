# NurMicroApi
This is lightweight API implementeation for NUR module. 
It is meant to use with devices with limited resources, such as micro controllers.

# Examples
* WinMicroTest
  * Win32 visual studio sample console project provided under WinMicroTest folder. 
  
# Porting notes

## What to implement
The API is driven through `struct NUR_API_HANDLE` (see [source/NurMicroApi.h](source/NurMicroApi.h)).
Provide the transport functions for your platform's physical link (UART, USB or Ethernet):

* `TransportReadDataFunction`
* `TransportWriteDataFunction`

Also assign the `TxBuffer`/`RxBuffer` buffers and their lengths.
See [WinMicroTest/uAPITest/SerialTransport.c](WinMicroTest/uAPITest/SerialTransport.c) for a Win32 serial example.

## Unsolicited notifications
Set the `UnsolEventHandler` function in `struct NUR_API_HANDLE`, then call `NurApiWaitEvent()` to wait for
unsolicited notifications from the module. The handler is called when a notification is received.

Streaming functions are not recommended with the micro API.

## Configuration
[source/NurApiConfig.h](source/NurApiConfig.h) controls which functions are included, excluded or implemented
by the API, e.g. `nurMemcpy`, `nurMemset` and `nurStrncpy` versus the C library equivalents, the CRC-16
implementation, the generic read/write functions and default timeouts.
To customize the build without modifying the API sources, define `NUR_INCLUDE_CONFIG` to the name of your own
configuration header (e.g. `-DNUR_INCLUDE_CONFIG=my_nur_config.h`).

## Memory and alignment
* If your MCU allows unaligned access to 2-, 4- or 8-byte variables, handling command parameters in packed
  structures makes the code more readable. On architectures that do not, define `CONFIG_MEMBER_ACCESS` to use
  byte-by-byte copying.
* At the time of writing, the module firmware does not support fetching single tags from the module's buffer.
  To keep the amount of inventory data small for the MCU, use a low Q value (e.g. 2 or 3) and a higher
  session value (2 or 3).

# NUR Low level protocol docs
see [nur_sdk/Embedded MCU](https://github.com/NordicID/nur_sdk/tree/master/embedded)

# Versioning
This project follows [Semantic Versioning](https://semver.org). The current version is defined in
[source/NurMicroApi.h](source/NurMicroApi.h) (`NUR_MICRO_API_VERSION_*`) and changes are listed in [CHANGELOG.md](CHANGELOG.md).

## Releasing
1. Move the `[Unreleased]` entries in `CHANGELOG.md` under a new `## [X.Y.Z] - YYYY-MM-DD` heading and update the compare links.
2. Bump `NUR_MICRO_API_VERSION_MAJOR/MINOR/PATCH` and `NUR_MICRO_API_VERSION_STR` in `source/NurMicroApi.h`.
3. Run `scripts/version.sh check` and merge the change to `master`.
4. Tag and push: `git tag vX.Y.Z && git push origin vX.Y.Z`.

The release workflow verifies the tag against the header and changelog, builds, and publishes a GitHub release with source archives and the notes from `CHANGELOG.md`.

### License
All source files in this repository is provided under terms specified in [LICENSE](LICENSE) file.
