# Protocol and Raw Commands

NurMicroApi implements the NUR binary protocol, documented in
[nur_sdk Embedded MCU](https://github.com/NordicID/nur_sdk/tree/master/embedded). You do not need
it to use the API's functions, but it helps when debugging the link, and it lets you send
commands the API has no function for.

## Packets

All multi-byte values are little-endian.

| Part | Size | Contents |
| --- | --- | --- |
| Start | 1 | 0xA5 |
| Payload length | 2 | Bytes after the header: command, data and CRC |
| Flags | 2 | `PACKET_FLAG_*` bits |
| Header checksum | 1 | 0xFF XOR the five bytes before it |
| Command | 1 | `NUR_CMD_*` code |
| Data | n | Command parameters, or in a response the status byte and the result |
| CRC | 2 | CRC-16/CCITT (polynomial 0x1021, initial 0xFFFF) of the command and data |

The header is `HDR_SIZE` (6) bytes, so a command packet is 9 bytes plus its data. A response has
the same command code and a status byte (`NUR_SUCCESS` or a module error) before its result.

Header flags in responses:

- `PACKET_FLAG_UNSOL`: a notification, not a response (see [Notifications](11-events.md)).
- `PACKET_FLAG_IRDATA`: the tag data includes inventory read data.
- `PACKET_FLAG_ACK`: the module wants an acknowledgement; the API sends it.

## Sending a raw command

`NurApiXchPacket()` sends a command whose data you have written to the TX buffer, after the header
and the command byte, and waits for its response:

```c
/* Beep, on readers with a beeper (NUR_DC_HASBEEP in the device caps). */
struct NUR_CMD_BEEP_PARAMS *p = (struct NUR_CMD_BEEP_PARAMS *)(hApi->TxBuffer + HDR_SIZE + 1);

p->freq = 2000;    /* Hz */
p->time = 100;     /* ms */
p->duty = 50;      /* % */
rc = NurApiXchPacket(hApi, NUR_CMD_BEEP, sizeof(*p), DEF_TIMEOUT);
```

- The return value is the module's status for the command, or an API error such as
  `NUR_ERROR_TR_TIMEOUT`.
- The response is in `hApi->resp`: `hApi->resp->rawdata` holds `hApi->respLen` bytes of result.
- Notifications that arrive meanwhile go to `UnsolEventHandler`, as with any function.
- `timeout` counts iterations of the receive loop, about milliseconds (see [Porting](02-porting.md)).

The command and response structures in `NurProtocol.h` (`NUR_CMD_*_PARAMS`, `NUR_CMD_*_RESP`)
describe the data of many commands that have no function in this API. They are packed and
little-endian, so filling them in place works on little-endian CPUs.

## Debugging the link

- Nothing answers: check the baud rate (115200 by default) and that TX and RX are not swapped.
  Set `IgnoredByteHandler` to see bytes that do not start a packet.
- Every command times out after a few milliseconds: the read function returns at once instead of
  waiting about 1 ms (see [Porting](02-porting.md)).
- Bytes arrive but no packet completes: compare the received bytes with the packet layout above;
  a wrong header checksum or CRC makes the API drop the packet.
