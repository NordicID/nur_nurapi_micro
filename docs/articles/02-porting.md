# Porting

To run NurMicroApi on a new platform, provide two transport functions and two buffers in a
`struct NUR_API_HANDLE`, and compile `source/NurMicroApi.c`. Nothing else in the API is platform
specific. (The docs call the handle pointer `hApi`; the headers name it `hNurApi`.)

## The handle

| Member | Set by | Purpose |
| --- | --- | --- |
| `TransportReadDataFunction` | application (required) | Reads from the link; also the API's clock |
| `TransportWriteDataFunction` | application (required) | Writes to the link |
| `TxBuffer`, `TxBufferLen` | application (required) | One outgoing command; also stages received bytes |
| `RxBuffer`, `RxBufferLen` | application (required) | One complete response |
| `UserData` | application (optional) | Free for the application, e.g. the UART instance |
| `UnsolEventHandler` | application (optional) | Called for notifications, see [Notifications](12-events.md) |
| `UnexpectedCmdHandler`, `IgnoredByteHandler` | application (optional) | Diagnostics of unexpected traffic |
| `resp`, `respLen`, `RxBufferUsed` | API | The last response; do not set |

Zero the handle before filling it in. Buffer sizes depend on the commands you use: see
[Memory and Buffers](04-memory.md).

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
        return NUR_ERROR_TR_TIMEOUT;         /* nothing arrived: one tick of the API clock */
    *bytesRead = (uint32_t)n;
    return NUR_SUCCESS;
}

static int port_write(struct NUR_API_HANDLE *hApi, uint8_t *buffer, uint32_t bufferLen,
                      uint32_t *bytesWritten)
{
    int n = hal_uart_write(buffer, bufferLen); /* return when all bytes are sent or copied */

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

**The read function is the API's clock.** The API has no timer: a timeout of N, such as
`DEF_TIMEOUT` (3000), means N iterations of its receive loop, about one read call each. Waiting
about 1 ms on an empty read makes the timeouts approximately milliseconds. A read that returns
at once makes every timeout far too short; with a 10 ms RTOS tick as the wait, they become ten
times longer. Typically back the read with a UART receive interrupt filling a ring buffer, and
wait for at most 1 ms when it is empty. Always set `*bytesRead`: the API keeps using the previous
value otherwise.

**The write function must send everything.** Partial writes are not retried, and the API reuses
the buffer as soon as the function returns (it also writes a short acknowledgement from a stack
buffer), so a DMA transfer must complete first or work from its own copy.

## Serial settings

The NUR module's UART defaults to 115200 baud, 8 data bits, no parity, 1 stop bit and no flow
control. `NurApiSetBaudrate()` changes the rate; reconfigure your UART to match after it
returns. Modules connected over USB appear as a virtual serial port (CDC) and ignore the baud
rate.

## Building

Compile `source/NurMicroApi.c` with `source/` on the include path. With CMake, add the
repository with `add_subdirectory()` and link the `nurmicroapi` target; the samples are then not
built. To use your own configuration header (see [Build Configuration](03-configuration.md)):

```sh
cmake -S . -B build -DNUR_CONFIG_HEADER=my_nur_config.h -DNUR_CONFIG_DIR=/path/to/config
```

## Start-up

The module needs a moment after power-up. Ping it until it answers, then check that it runs its
application firmware (mode `'A'`). RFID commands do not work in the bootloader (`'B'`); see
[Firmware Update](13-firmware-update.md).

```c
char mode;

while (NurApiPing(hApi) != NUR_SUCCESS) { }   /* each try waits up to about 3 s */
if (NurApiGetMode(hApi, &mode) == NUR_SUCCESS && mode != 'A') {
    /* bootloader */
}
```

The first exchange can fail if the module was sending something when the link was opened; the
API resynchronizes on the next packet, so a retry is enough.

## Threading, timing and recovery

- **Not re-entrant.** The packet parser keeps its state in one global variable, so the API can
  serve only one call at a time, even with several handles on different UARTs. Under an RTOS,
  call it from one task, or guard all calls with one mutex.
- **Callbacks** (`UnsolEventHandler`, the fetch callback, the programming progress callback) run
  in the task that called the API, never from an interrupt.
- **Lost bytes.** When a read returns more bytes than the response needs, the rest is dropped
  when the call returns. A notification that arrives right behind a response can therefore be
  lost; do not rely on seeing every notification.
- **RX buffer overflow.** A response larger than the RX buffer ends the call with
  `NUR_ERROR_BUFFER_TOO_SMALL`; the rest of that packet is skipped.
- **A stuck call** ends only by timeout, or when the read function returns an error. To abort a
  long wait, for example on shutdown, make the read function return `NUR_ERROR_TRANSPORT`. If the
  module stops answering altogether, reset or power-cycle it.

## Debugging the link

- Nothing answers: check the baud rate and that TX and RX are not swapped. Set
  `IgnoredByteHandler` to see bytes that do not start a packet.
- Every command times out after a few milliseconds: the read function returns at once instead of
  waiting about 1 ms.
- Bytes arrive but no packet completes: compare them with the packet layout in
  [Protocol](14-protocol.md); a wrong header checksum or CRC makes the API drop the packet.

## Reference implementations

- [transport_posix.c](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/common/transport_posix.c):
  Linux, termios with `poll()`.
- [transport_win32.c](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/common/transport_win32.c):
  Windows serial port.
- [mcu_template](https://github.com/NordicID/nur_nurapi_micro/tree/master/examples/mcu_template):
  bare-metal starting point with `hal_uart_read`, `hal_uart_write` and `hal_millis` stubs to fill
  in, static buffers and a main loop.
