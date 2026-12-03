# Connecting and Module Information

Once the handle is set up (see [Porting](02-porting.md)), check that the module answers, then
read what it is. The sample
[01_connect](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/01_connect/connect.c)
shows all of this.

## Checking the link

```c
int rc, attempt;
char mode;

for (attempt = 0; attempt < 3; attempt++) {
    rc = NurApiPing(hApi);
    if (rc == NUR_SUCCESS)
        break;
}
if (rc != NUR_SUCCESS)
    return rc;                     /* wrong port or baud rate, or no module */

rc = NurApiGetMode(hApi, &mode);   /* 'A' = application, 'B' = bootloader */
```

`NurApiPing()` returns `NUR_ERROR_TR_TIMEOUT` after about 3 seconds when nothing answers. RFID
functions need the application firmware (`'A'`); a module in the bootloader (`'B'`) only accepts
firmware update commands (see [Firmware Update](12-firmware-update.md)).

## Firmware versions

```c
if (NurApiGetVersions(hApi) == NUR_SUCCESS) {
    struct NUR_CMD_VERSION_RESP *v = &hApi->resp->versions;
    printf("Running %u.%u-%c, other %u.%u-%c\n", v->vMajor, v->vMinor, v->vBuild,
           v->otherMajor, v->otherMinor, v->otherBuild);
}
```

The running firmware is the application or the bootloader, as `v->mode` says; the other one is
the firmware not running now. The build fields are characters, for example `'A'`.
`NurApiGetFWINFO()` returns a longer firmware information string.

## Reader information

`NurApiGetReaderInfo()` fills `hApi->resp->readerinfo` with the serial number, module name,
FCC ID, hardware version, and the numbers of GPIO pins, regions and antennas. The strings are
**not** NUL-terminated: print them with their lengths.

```c
struct NUR_CMD_READERINFO_RESP *ri = &hApi->resp->readerinfo;

printf("Serial %.*s, name %.*s\n", ri->serialLen, ri->serial, ri->nameLen, ri->name);
```

## Device capabilities

`NurApiGetDeviceCaps()` fills `hApi->resp->devcaps`:

- `flagSet1`: `NUR_DC_*` feature bits, e.g. `NUR_DC_FETCHSINGLE` (fetching tags one at a time),
  `NUR_DC_INVREAD` (inventory read), `NUR_DC_ANTTUNE` (antenna tuning), `NUR_DC_GEN2X`.
- `maxTxdBm` and `txAttnStep`: TX level n gives `maxTxdBm - n * txAttnStep` dBm, and `txSteps`
  is the number of levels.
- `chipVersion` (`NUR_CHIPVER_*`), `moduleType` (`NUR_MODULETYPE_*`) and `szTagBuffer`, the size
  of the module's tag buffer.

Check a feature bit before using a function that needs it; functions that need one say so.

## Region and antennas

`NurApiGetRegionInfo()` gives the frequency plan of a region: first channel, spacing, channel
count and channel time. The current region is the `regionId` field of the module setup (see
[Module Setup](06-module-setup.md)). `NurApiGetAntennaMap()` gives the antenna names of readers
that have them, such as "Internal" and "Beam1".

## Baud rate and restart

`NurApiSetBaudrate()` changes the module's UART speed (`NUR_BR_115200` and others); reconfigure
your UART to match after it returns. USB-connected modules do not use the baud rate.
`NurApiModuleRestart()` restarts the module; it sends `NUR_NOTIFY_BOOT` when it is up again, and
settings that were not stored are lost.
