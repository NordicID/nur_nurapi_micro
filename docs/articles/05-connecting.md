# Connecting and Module Information

Once the handle is set up and the module answers (see [Porting](02-porting.md#start-up)), read
what it is. The sample
[01_connect](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/01_connect/connect.c)
shows all of this.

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
count and channel time; pass `NUR_REGIONID_CURRENT` for the current region, which is set in the module setup (see
[Module Setup](07-module-setup.md)). `NurApiGetAntennaMap()` gives the antenna names of readers
that have them, such as "Internal" and "Beam1".

## Restart

`NurApiModuleRestart()` restarts the module. It sends `NUR_NOTIFY_BOOT` when it is up again,
and settings that were not stored are lost (see
[Module Setup](07-module-setup.md#volatile-or-stored)).
