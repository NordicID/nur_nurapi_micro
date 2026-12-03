# Build Configuration

`source/NurApiConfig.h` holds the build options: timeouts, which parts of the API are compiled
in, and whether the C library is used. Leave that file as it is, and put your changes in your own
header.

## Using your own configuration header

Define `NUR_INCLUDE_CONFIG` to the name of your header when compiling **both** the library and
the application:

```sh
cc -DNUR_INCLUDE_CONFIG=my_nur_config.h -Isource -Imy_config_dir -c source/NurMicroApi.c
cc -DNUR_INCLUDE_CONFIG=my_nur_config.h -Isource -Imy_config_dir -c main.c
```

```c
/* my_nur_config.h: included after NurApiConfig.h, so it can #define and #undef options */
#ifndef MY_NUR_CONFIG_H
#define MY_NUR_CONFIG_H

#undef CONFIG_GENERIC_READ    /* no NurApiReadTag() */
#undef CONFIG_GENERIC_WRITE   /* no tag writes, lock, kill or permalock */

#endif
```

The same definition on both sides matters: `NurMicroApi.c` includes `NurApiConfig.h`, while an
application that includes only `NurMicroApi.h` sees a small block of defaults there. Your header
is included in both, so both see the same options. An option set on one side only, for example
`HAVE_ERROR_MESSAGES`, would make the declarations and the compiled library disagree.

With CMake, set `NUR_CONFIG_HEADER` and `NUR_CONFIG_DIR`; the `nurmicroapi` target then passes
the definition to everything that links it.

## Options

| Option | Default | Effect |
| --- | --- | --- |
| `DEF_TIMEOUT` | 3000 | Timeout of most commands, in transport read calls (about ms) |
| `DEF_LONG_TIMEOUT` | 10000 | Timeout of inventory and tag access commands |
| `HAVE_NUR_MEMSET`, `HAVE_NUR_MEMCPY`, `HAVE_NUR_STRNCPY` | defined | The API's own implementations, so no C library is needed. Undefine them to use the C library's, which may be faster if it is linked anyway |
| `IMPLEMENT_CRC16` | defined | The API's CRC-16. Undefine it to provide `NurCRC16()` yourself, e.g. using a hardware CRC unit |
| `HAVE_CRC16_LOOKUP` | not defined | Table-based CRC-16: faster, but a 512-byte table in RAM |
| `CONFIG_GENERIC_READ` | defined | `NurApiReadTag()` |
| `CONFIG_GENERIC_WRITE` | defined | `NurApiWriteTag()` and its helpers, `NurApiSetLockRaw()`, `NurApiKillTag()` and `NurApiPermalock()` |
| `HAVE_ERROR_MESSAGES` | not defined | `NurApiGetErrorMessage()` and its message strings |
| `CONFIG_MEMBER_ACCESS` | not defined | Byte-by-byte access to multi-byte fields, for CPUs without unaligned access (see [Memory and Buffers](04-memory.md)) |

## Code size

Compiled for Cortex-M0 with `arm-none-eabi-gcc -Os`, the library is about 10 KB with all
features. Leaving out `CONFIG_GENERIC_READ` and `CONFIG_GENERIC_WRITE`, as the
[MCU template](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/mcu_template/nur_mcu_config.h)
does, brings it to about 8 KB. `HAVE_ERROR_MESSAGES` adds the message strings to flash, so leave
it out on small devices and print error codes instead. The CI job "Cortex-M0" reports the exact
sizes of each build in its summary.

A function that is not called is usually removed by the linker anyway when compiling with
`-ffunction-sections` and linking with `--gc-sections`; the options above also remove code that
the remaining functions would otherwise pull in.

## Timeouts

`DEF_TIMEOUT` and `DEF_LONG_TIMEOUT` count iterations of the API's receive loop, roughly one
transport read each (see [Porting](02-porting.md)). With a 1 ms wait per empty read they are
about 3 and 10 seconds. A few functions use their own timeouts: `NurApiScanSingle()` waits its
timeout argument plus 1000, `NurApiTuneAntenna()` 25000, and `NurApiWaitEvent()` and
`NurApiXchPacket()` take the timeout as an argument.
