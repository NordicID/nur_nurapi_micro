# Overview

NurMicroApi is a C API for Nordic ID NUR UHF RFID modules, made for devices with limited
resources such as microcontrollers. It is plain C99 with no dependencies: no operating system,
no heap allocation and, by default, no C library calls. The application provides the serial
link and two buffers; the API builds the commands, parses the responses and hands back the
results.

```c
#include "NurMicroApi.h"

static uint8_t rxBuf[512], txBuf[128];
static struct NUR_API_HANDLE api;

static int on_tag(struct NUR_API_HANDLE *hApi, struct NUR_IDBUFFER_ENTRY *tag)
{
    /* tag->epcData holds tag->epcLen bytes of EPC; tag->rssi is in dBm. */
    return NUR_SUCCESS;
}

void read_tags(void)
{
    struct NUR_API_HANDLE *hApi = &api;
    int n, count;

    hApi->TransportReadDataFunction = my_uart_read;    /* see Porting */
    hApi->TransportWriteDataFunction = my_uart_write;
    hApi->RxBuffer = rxBuf;  hApi->RxBufferLen = sizeof(rxBuf);
    hApi->TxBuffer = txBuf;  hApi->TxBufferLen = sizeof(txBuf);

    while (NurApiPing(hApi) != NUR_SUCCESS) { }        /* wait for the module to start */

    NurApiClearTags(hApi);
    if (NurApiInventory(hApi, NULL) == NUR_SUCCESS) {  /* NUR_ERROR_NO_TAG: nothing in the field */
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
- Unsolicited notifications: boot, frequency hop, auto-tune, diagnostics and others.
- Antenna tuning, custom hop tables, GPIO, diagnostics and Impinj Gen2X configuration.
- Firmware update of the module.

Not included: inventory streaming (the module reports tags continuously, which needs more
buffering than the API is designed for), network discovery and the higher-level helpers of the
full NurApi for desktop operating systems.

## How it works

```text
application                NurMicroApi                         NUR module
-----------                -----------                         ----------
NurApiInventory(hApi) ---> command packet in TxBuffer --write--> runs the inventory
                                                                 |
return code         <---- response parsed in RxBuffer <--read--- response packet
hApi->resp->inventory      (hApi->resp points into it)
```

Each function sends one command and waits for its response. The application's read function is
called repeatedly while waiting; it is also the API's only clock (see
[Porting](02-porting.md)). Packets the module sends on its own, notifications, are passed to a
callback (see [Notifications](11-events.md)).

| File | Contents |
| --- | --- |
| `source/NurMicroApi.h` | The API: functions, `struct NUR_API_HANDLE`, enums and error codes |
| `source/NurProtocol.h` | Command and response structures, command and notification codes |
| `source/NurApiConfig.h` | Build options (see [Build Configuration](03-configuration.md)) |
| `source/NurMicroApi.c` | The implementation: compile this one file |

## Conventions

- **Return codes.** Every function returns `NUR_SUCCESS` (0) or a `NUR_ERROR_*` code. Codes
  below 0x1000 come from the module; codes from 0x1000 up come from the API or the transport.
  See [Error Handling](13-errors.md).
- **Results are in `hApi->resp`.** `resp` points to the last response in the RX buffer; each
  function documents which member of the union holds its result (for example
  `hApi->resp->inventory`). The next call overwrites it, so copy what you need first.
- **One handle, one thread.** Calls block until the response arrives. The packet parser has a
  single global state, so use one handle at a time, from one thread or task.
- **Volatile settings.** Setup changes last until the module restarts, unless stored with
  `NurApiStoreCurrentSetup()`.
- **Constants by name.** Use the `NUR_*` names from the headers, not numbers.
- **Irreversible operations** are marked in their documentation: permanent locks, kill, block
  permalock and firmware programming.

## Where to start

- [examples/](https://github.com/NordicID/nur_nurapi_micro/tree/master/examples): console samples
  for Windows and Linux, one use case each, and a bare-metal MCU template.
- [Porting](02-porting.md): what to implement for a new platform.
- [Memory and Buffers](04-memory.md): sizing the buffers for a small MCU.

Next: [Porting](02-porting.md).
