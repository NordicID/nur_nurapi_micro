# NurMicroApi examples

Small, self-contained console programs that each show one use of the API, plus a bare-metal
template for porting the API to a microcontroller. Every sample starts with a comment that
explains what it shows, which API calls it uses and what it costs in memory. The
[documentation](https://nordicid.github.io/nur_nurapi_micro/) explains the concepts behind each sample and lists every API call.

| Sample | Shows | Main API calls |
|---|---|---|
| [01_connect](01_connect/connect.c) | Connect, check the link, read versions, reader info and capabilities | `NurApiPing`, `NurApiGetVersions`, `NurApiGetReaderInfo`, `NurApiGetDeviceCaps` |
| [02_inventory](02_inventory/inventory.c) | Basic inventory; fetching tags one at a time vs all at once | `NurApiClearTags`, `NurApiInventory`, `NurApiFetchTagAt`, `NurApiFetchTags` |
| [03_select](03_select/select.c) | Inventory only tags whose EPC starts with a prefix (Gen2 Select) | `NurApiInventoryEx` |
| [04_inventory_read](04_inventory_read/inventory_read.c) | Read TID/USER memory together with the EPC in one inventory | `NurApiSetInventoryReadConfig` |
| [05_tag_memory](05_tag_memory/tag_memory.c) | Read any bank, write a new EPC, write raw words | `NurApiReadTag`, `NurApiWriteTag`, `NurApiWriteEPCByEPC` |
| [06_lock_kill](06_lock_kill/lock_kill.c) | Lock memory, block permalock, kill a tag (changes need `--confirm`) | `NurApiSetLockRaw`, `NurApiPermalock`, `NurApiKillTag` |
| [07_events](07_events/events.c) | Unsolicited notifications (frequency hops, auto-tune, boot) | `UnsolEventHandler`, `NurApiWaitEvent` |
| [08_module_setup](08_module_setup/module_setup.c) | Show and change TX level, antennas, AutoTune; tune the antenna | `NurApiGetModuleSetup`, `NurApiSetModuleSetup`, `NurApiTuneAntenna` |
| [09_fw_update](09_fw_update/fw_update.c) | Switch between application and bootloader; program firmware | `NurApiEnterBoot`, `NurApiProgramApp` |
| [10_hid_keyboard](10_hid_keyboard/hid_keyboard.c) | Show and change the USB HID keyboard mode, in which the module types the tags it reads | `NurApiHidGetConfig`, `NurApiHidSetConfig`, `NurApiHidSetFormat`, `NurApiHidTest` |
| [mcu_template](mcu_template/main.c) | Bare-metal starting point: UART stubs, small static buffers, main loop | (see below) |

Shared code in [common/](common/) is not needed to use the API; it keeps the samples short:

- [transport.h](common/transport.h) documents what the API expects from the read/write functions,
  with implementations for [Windows](common/transport_win32.c) and [Linux](common/transport_posix.c).
- [sample_common.c](common/sample_common.c) handles command-line options, connecting and printing.
- [nur_sample_config.h](common/nur_sample_config.h) is the API configuration used by the samples.

## Building

Requirements: CMake 3.20 or newer, Ninja (or make) and a C compiler: GCC or Clang on Linux,
MinGW-w64 GCC on Windows (for example [WinLibs](https://winlibs.com) or MSYS2). MSVC is not supported.

Build from the repository root as shown in the [Quick start](../README.md#quick-start); the
programs are written to `build/examples/` as `example_<name>`. To cross-compile the Windows
programs on Linux, add `-DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake`
(needs the `gcc-mingw-w64-x86-64` package).

## Running

Every sample takes the serial port with `--port`, or from the `NUR_PORT` environment variable,
and prints its options with `--help`:

```sh
example_connect --port COM7                 # Windows
example_inventory --port /dev/ttyACM0       # Linux
NUR_PORT=/dev/ttyACM0 example_select --epc-prefix E280
```

Finding the port:

- **Windows:** Device Manager → *Ports (COM & LPT)* lists the reader, e.g. *NUR Module (COM7)*.
- **Linux:** USB-connected readers appear as `/dev/ttyACM*` (or `/dev/ttyUSB*` with a USB-serial
  adapter); `ls /dev/serial/by-id/` shows stable names. Your user needs access to the device,
  usually by being in the `dialout` group: `sudo usermod -aG dialout $USER`, then log in again.

`--baud` is only needed for readers connected through a real UART (default 115200); USB readers
ignore it.

Samples that change tags or the module are careful about it: nothing permanent happens without
`--confirm` (`05_tag_memory write`/`write-epc`, `06_lock_kill`, `09_fw_update`,
`08_module_setup tune --save`, every change of `10_hid_keyboard`). `04_inventory_read`
and `07_events` restore the settings they change; `08_module_setup` changes the setup only until
power-off (it never stores it).

## Porting to a microcontroller

[mcu_template/](mcu_template/) is a board-independent starting point with no OS, heap or printf.
The documentation's [Porting](https://nordicid.github.io/nur_nurapi_micro/viewer.html#porting) and
[Memory and Buffers](https://nordicid.github.io/nur_nurapi_micro/viewer.html#memory-and-buffers) chapters explain the choices it makes.


1. Implement `hal_uart_write`, `hal_uart_read` and `hal_millis` in
   [nur_port.c](mcu_template/nur_port.c) for your board.
2. Compile `source/NurMicroApi.c`, `nur_port.c` and `main.c` with
   `-DNUR_INCLUDE_CONFIG=nur_mcu_config.h` and include paths for `source/` and `mcu_template/`.
3. Replace `on_tag()` in [main.c](mcu_template/main.c) with your application logic.

[nur_mcu_config.h](mcu_template/nur_mcu_config.h) leaves out unused API parts. Compiled for
Cortex-M0 with `arm-none-eabi-gcc -Os`, the library's code is about 8 KB with this configuration
and about 10 KB with all features (CI's Cortex-M0 job reports the current sizes); the
template's buffers take 640 bytes of RAM. Read the buffer-size notes in
`nur_port.c` before sending larger commands.
