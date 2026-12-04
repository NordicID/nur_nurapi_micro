# Overview

NurMicroApi is a C API for Nordic ID NUR UHF RFID modules, made for devices with limited resources
such as microcontrollers. It is C99 (plus anonymous unions, which C11 and common C99 compilers
have) with no dependencies: no operating system, no heap allocation and, by default, no C library
calls. The application provides the serial link and two buffers; the API builds the commands,
parses the responses and hands back the results.

```c
#include "NurMicroApi.h"

static uint8_t rxBuf[512], txBuf[128];
static struct NUR_API_HANDLE api;

static int on_tag(struct NUR_API_HANDLE *hApi, struct NUR_IDBUFFER_ENTRY *tag)
{
    /* tag->epcData: tag->epcLen bytes of EPC; tag->rssi: dBm */
    return NUR_SUCCESS;
}

void read_tags(void)
{
    struct NUR_API_HANDLE *hApi = &api;
    int rc, n, count;

    hApi->TransportReadDataFunction = my_uart_read;    /* see Porting */
    hApi->TransportWriteDataFunction = my_uart_write;
    hApi->RxBuffer = rxBuf;  hApi->RxBufferLen = sizeof(rxBuf);
    hApi->TxBuffer = txBuf;  hApi->TxBufferLen = sizeof(txBuf);

    while (NurApiPing(hApi) != NUR_SUCCESS) { }        /* wait for the module to start */

    NurApiClearTags(hApi);
    rc = NurApiInventory(hApi, NULL);
    /* NO_TAG: the field is empty, or only the last of several antennas saw nothing */
    if ((rc == NUR_SUCCESS || rc == NUR_ERROR_NO_TAG) &&
        hApi->respLen >= sizeof(hApi->resp->inventory)) {
        count = hApi->resp->inventory.numTagsMem;
        for (n = 0; n < count; n++)
            NurApiFetchTagAt(hApi, 1, n, on_tag);
    }
}
```

## Features

- Module information: versions, reader info, device capabilities, region info, antenna map.
- Module setup: TX level, region, antennas, inventory Q, session and rounds, RSSI filters,
  auto-tune and more, volatile or stored in the module.
- Inventory, inventory with Gen2 Select filters, and inventory with a memory read (e.g. TID).
- Tag memory read and write, EPC write, by EPC or by any memory mask.
- Lock, kill and block permalock.
- Notifications from the module: boot, frequency hop, auto-tune, diagnostics and others.
- Antenna tuning, custom hop tables, GPIO, diagnostics and Impinj Gen2X configuration.
- Firmware update of the module.

Not included: inventory streaming (it needs more buffering than the API is designed for), network
discovery, and the higher-level helpers of the full NurApi for desktop operating systems.

## How it works

```text
application                NurMicroApi                         NUR module
-----------                -----------                         ----------
NurApiInventory(hApi, NULL) -> command packet in TxBuffer --write--> runs the inventory
                                                                 |
return code         <---- response parsed in RxBuffer <--read--- response packet
hApi->resp->inventory      (hApi->resp points into it)
```

Each function sends one command and waits for its response, calling the application's read
function until the response is complete. Packets the module sends on its own, notifications, are
passed to a callback (see [Notifications](12-events.md)).

| File | Contents |
| --- | --- |
| `source/NurMicroApi.h` | The API: functions, `struct NUR_API_HANDLE`, enums and error codes |
| `source/NurProtocol.h` | Command and response structures, command and notification codes |
| `source/NurApiConfig.h` | Build options (see [Build Configuration](03-configuration.md)) |
| `source/NurMicroApi.c` | The implementation: compile this one file |

## Conventions

- **Return codes.** Functions that talk to the module return `NUR_SUCCESS` (0) or a `NUR_ERROR_*`
  code. See [Error Handling](06-errors.md).
- **Results are in `hApi->resp`.** `resp` points to the last response in the RX buffer; each
  function documents which member of the union holds its result, for example
  `hApi->resp->inventory`. The next call overwrites it, so copy what you need first.
- **One call at a time.** Calls block until the response arrives, and the API is not re-entrant
  (see [Porting](02-porting.md#threading-timing-and-recovery)).
- **Volatile settings.** Setup changes last until the module restarts, unless stored (see
  [Module Setup](07-module-setup.md#volatile-or-stored)).
- **Constants by name.** Use the `NUR_*` names from the headers, not numbers.
- **Irreversible operations** are marked in their documentation: permanent locks, kill, block
  permalock and firmware programming.

The samples in
[examples/](https://github.com/NordicID/nur_nurapi_micro/tree/master/examples) show one use case
each on Windows and Linux; `mcu_template` is a bare-metal starting point.

Next: [Porting](02-porting.md).
