# Porting

To run NurMicroApi on a new platform, provide two transport functions and two buffers in a
`struct NUR_API_HANDLE`, and compile `source/NurMicroApi.c`. Nothing else in the API is platform
specific.

## The handle

| Member | Set by | Purpose |
| --- | --- | --- |
| `TransportReadDataFunction` | application (required) | Reads from the link; also the API's clock |
| `TransportWriteDataFunction` | application (required) | Writes to the link |
| `TxBuffer`, `TxBufferLen` | application (required) | One outgoing command; also stages received bytes |
| `RxBuffer`, `RxBufferLen` | application (required) | One complete response |
| `UserData` | application (optional) | Free for the application, e.g. the UART instance |
| `UnsolEventHandler` | application (optional) | Called for notifications, see [Notifications](11-events.md) |
| `UnexpectedCmdHandler`, `IgnoredByteHandler` | application (optional) | Diagnostics of unexpected traffic |
| `resp`, `respLen`, `RxBufferUsed` | API | The last response; do not set |

Zero the handle before filling it in. How big the buffers must be depends on the commands you
use: see [Memory and Buffers](04-memory.md).

## Transport functions

```c
static int port_read(struct NUR_API_HANDLE *hApi, uint8_t *buffer, uint32_t bufferLen,
                     uint32_t *bytesRead)
{
    int n;

    *bytesRead = 0;                          /* always set, also on timeout */
    n = hal_uart_read(buffer, bufferLen, 1); /* wait at most 1 ms for the first byte */
    if (n < 0)
        return NUR_ERROR_TRANSPORT;
    if (n == 0)
        return NUR_ERROR_TR_TIMEOUT;         /* nothing arrived: one "tick" of the API clock */
    *bytesRead = (uint32_t)n;
    return NUR_SUCCESS;
}

static int port_write(struct NUR_API_HANDLE *hApi, uint8_t *buffer, uint32_t bufferLen,
                      uint32_t *bytesWritten)
{
    int n = hal_uart_write(buffer, bufferLen); /* return when sent, or copied elsewhere */

    *bytesWritten = n < 0 ? 0 : (uint32_t)n;
    if (n < 0)
        return NUR_ERROR_TRANSPORT;
    return (uint32_t)n == bufferLen ? NUR_SUCCESS : NUR_ERROR_TR_TIMEOUT;
}
```

The read function:

| Situation | Return | `*bytesRead` |
| --- | --- | --- |
| Bytes available | `NUR_SUCCESS` | number of bytes, at most `bufferLen` |
| Nothing arrives within about 1 ms | `NUR_ERROR_TR_TIMEOUT` | 0 |
| The link is gone (e.g. USB unplugged) | `NUR_ERROR_TR_NOT_CONNECTED` or `NUR_ERROR_TRANSPORT` | 0 |

**The 1 ms wait matters.** The API has no clock of its own: a timeout of N, such as
`DEF_TIMEOUT` (3000), means N iterations of its receive loop, roughly one read call each. The
wait on an empty read is what makes those timeouts approximately milliseconds. A read that
returns immediately makes every timeout far too short; one that blocks for long makes them far
too long. Typically back the read with a UART receive interrupt filling a ring buffer, and wait
for at most 1 ms when it is empty.

**Always set `*bytesRead`.** The API keeps using the previous value otherwise.

The write function must not return before the data is sent or copied: the API reuses the TX
buffer right after it returns, so a DMA transfer must complete first or work from its own copy.

## Serial settings

The NUR module's UART defaults to 115200 baud, 8 data bits, no parity, 1 stop bit and no flow
control. The baud rate can be changed with `NurApiSetBaudrate()`. Modules connected over USB
appear as a virtual serial port (CDC) and ignore the baud rate.

## Building

Compile `source/NurMicroApi.c` with `source/` on the include path. With CMake, add the
repository with `add_subdirectory()` and link the `nurmicroapi` target; the samples are then not
built. To use your own configuration header (see [Build Configuration](03-configuration.md)):

```sh
cmake -S . -B build -DNUR_CONFIG_HEADER=my_nur_config.h -DNUR_CONFIG_DIR=/path/to/config
```

## Start-up

The module needs a moment after power-up. Ping it until it answers, then check that it runs its
application firmware (mode `'A'`); RFID commands do not work in the bootloader (`'B'`).

```c
char mode;

while (NurApiPing(hApi) != NUR_SUCCESS) { }
if (NurApiGetMode(hApi, &mode) == NUR_SUCCESS && mode != 'A') {
    /* bootloader: see Firmware Update */
}
```

The first exchange can fail if the module was sending something when the link was opened; the
API resynchronizes on the next packet, so a retry is enough.

## Reference implementations

- [transport_posix.c](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/common/transport_posix.c):
  Linux, termios with `poll()`.
- [transport_win32.c](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/common/transport_win32.c):
  Windows serial port.
- [mcu_template](https://github.com/NordicID/nur_nurapi_micro/tree/master/examples/mcu_template):
  bare-metal starting point with `hal_uart_read`, `hal_uart_write` and `hal_millis` stubs to fill
  in, static buffers and a main loop.
