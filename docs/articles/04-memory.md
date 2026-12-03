# Memory and Buffers

NurMicroApi allocates no memory. Its RAM use is the handle, the two buffers the application
provides, and the parameter structures the application passes in. Sizing the buffers for the
commands you actually use is the main way to keep the footprint small.

## RX buffer

The RX buffer holds one complete response: a 6-byte header, the command and status bytes, the
payload and a 2-byte CRC, so 10 bytes plus the payload. `hApi->resp` points into it. If a
response does not fit, the API drops it and returns `NUR_ERROR_BUFFER_TOO_SMALL`.

| Response | Approximate size |
| --- | --- |
| Ping, clear tags, inventory counts | under 20 bytes |
| One tag from `NurApiFetchTagAt()` with metadata | 23 bytes + EPC (up to 62 bytes) |
| The same with inventory read data | up to about 150 bytes |
| Module setup (all fields) | about 105 bytes |
| Reader info | up to about 130 bytes |
| `NurApiReadTag()` | 10 bytes + 2 per word read (up to 520) |
| All tags from `NurApiFetchTags()` | grows with the tag count, up to `NUR_MAX_RCV_SZ` (8 KB) |

The [MCU template](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/mcu_template/nur_port.c)
uses 512 bytes. To keep the RX buffer small:

- Fetch tags one at a time with `NurApiFetchTagAt()` instead of all at once with
  `NurApiFetchTags()`.
- Keep the number of tags per inventory down with [Select filters](08-select-filters.md), a low
  Q (e.g. 2 or 3) and session 2 or 3, in which tags answer only once (see [Inventory](07-inventory.md)).
- Read tag memory in small blocks.

## TX buffer

The TX buffer holds one outgoing command: 9 bytes plus the payload. **The API does not check
`TxBufferLen` when it builds a command**: a command larger than the buffer overruns it. Size it
for the largest command your application sends.

| Command | Approximate size |
| --- | --- |
| Ping, clear, inventory, fetch | under 16 bytes |
| `NurApiInventoryEx()` | 18 bytes + 9 per filter + the mask bytes |
| `NurApiSetModuleSetup()` with `NUR_SETUP_ALL` | about 100 bytes |
| `NurApiReadTag()`, `NurApiKillTag()` | about 30 bytes + the singulation mask |
| `NurApiWriteTag()` | about 30 bytes + the mask + the data (up to 254 bytes of data) |
| `NurApiPermalock()` (setting) | about 30 bytes + the mask + 2 per mask word |
| A firmware page in `NurApiProgramApp()` | about 270 bytes |

The API also uses the TX buffer to stage received bytes, which it reads in chunks of up to
`TxBufferLen`. A larger TX buffer means fewer read calls, but any size works.

## Parameter structures

Some parameter structures are large because they have room for the protocol maximums. Keep them
`static` (or global) rather than on a small stack:

| Structure | Size |
| --- | --- |
| `struct NUR_CMD_INVENTORYEX_PARAMS` | about 580 bytes (8 filters) |
| `struct NUR_CMD_WRITE_PARAMS` | about 350 bytes |
| `struct NUR_CMD_PERMALOCK_PARAM` | about 600 bytes |
| `struct NUR_CMD_READ_PARAMS` | about 90 bytes |
| `struct NUR_CMD_LOADSETUP_PARAMS` | about 95 bytes |

`NurApiWriteSingulatedTag32()` and the helpers built on it (`NurApiWriteTagByEPC()`,
`NurApiWriteEPC()`, `NurApiWriteEPCByEPC()`) build a `struct NUR_CMD_WRITE_PARAMS` on the stack,
so they need about 400 bytes of stack. Fill a static `struct NUR_CMD_WRITE_PARAMS` and call
`NurApiWriteTag()` to avoid that.

## Packed structures and compilers

The command and response structures in `NurProtocol.h` must match the protocol byte for byte,
so they are packed. The header packs them for GCC-compatible compilers (GCC, Clang, Arm Compiler
6) with `__attribute__((packed))`, and with `#pragma pack` on `_WIN32`. For other compilers, for
example IAR, add your compiler's packing there. Do not define `NURMICROAPI_ALIGNED`: it turns the
packing off.

The protocol is little-endian. Some commands are copied from, and all responses are read
through, the packed structures, so the API assumes a little-endian CPU, as common MCUs are.

## Unaligned access

Packed structures have fields at odd addresses. On a CPU that cannot do unaligned 16-, 32- or
64-bit loads and stores, define `CONFIG_MEMBER_ACCESS`: the API's `GET_*` and `SET_*` accessors
then copy multi-byte fields byte by byte. Other field accesses stay direct, so this reduces but
does not remove unaligned access.
