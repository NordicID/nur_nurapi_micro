# Module Setup

The module setup holds the radio and inventory settings: TX level, region, antennas, link
frequency, inventory Q, session and rounds, RSSI filters, auto-tune and more. The sample
[08_module_setup](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/08_module_setup/module_setup.c)
reads and changes it.

## Reading and changing the setup

`struct NUR_CMD_LOADSETUP_PARAMS` has one field per setting, and each field has a `NUR_SETUP_*`
flag. The flags select which fields are transferred, so read and write only what you need:

```c
struct NUR_CMD_LOADSETUP_PARAMS setup;

/* Read: only the flagged fields are filled in hApi->resp->loadsetup. */
rc = NurApiGetModuleSetup(hApi, NUR_SETUP_TXLEVEL | NUR_SETUP_ANTMASKEX);
if (rc == NUR_SUCCESS)
    printf("TX level %u\n", hApi->resp->loadsetup.txLevel);

/* Write: only the flagged fields are sent; the others are not changed. */
memset(&setup, 0, sizeof(setup));
setup.flags = NUR_SETUP_TXLEVEL | NUR_SETUP_ANTMASKEX;
setup.txLevel = 5;              /* 0 = maximum power */
setup.antennaMaskEx = 0x1;      /* antenna 1 only */
rc = NurApiSetModuleSetup(hApi, &setup);
```

When the module does not support a value it returns `NUR_ERROR_INVALID_PARAMETER`, but still
applies the valid fields of the same call. Some out-of-range values are corrected without an
error, for example antennas the reader does not have. After `NurApiSetModuleSetup()` the values
the module now uses are in `hApi->resp->loadsetup`.

## Volatile or stored

Setup changes, like the GPIO, Gen2X and baud rate settings, last until the module restarts or
loses power (except those of `NurApiDiagSetConfig()`, which the module stores at once). Then it
sends `NUR_NOTIFY_BOOT` and uses its stored settings again. Two ways to deal with that:

- **Store the settings** in the module's non-volatile memory once, after configuring:

  ```c
  rc = NurApiStoreCurrentSetup(hApi, NUR_STORE_ALL);
  ```

  The flags select what is stored: `NUR_STORE_RF` the module setup, with `opFlags`, the Gen2X
  configuration and the custom hop table on current modules, `NUR_STORE_GPIO` the GPIO settings
  and `NUR_STORE_BAUDRATE` the baud rate (not all modules use it at start-up). This writes flash
  in the module: do not do it on every start-up.
- **Apply them at every start**, and again after `NUR_NOTIFY_BOOT` (see
  [Notifications](12-events.md)). The MCU template does this.

## Common settings

| Field (flag) | Meaning |
| --- | --- |
| `txLevel` (`NUR_SETUP_TXLEVEL`) | TX power: 0 is the maximum, each step lowers it by `txAttnStep` dB (see [Connecting](05-connecting.md#device-capabilities)) |
| `antennaMaskEx` (`NUR_SETUP_ANTMASKEX`) | Enabled antennas, bit 0 = antenna 1, up to 32 antennas |
| `regionId` (`NUR_SETUP_REGION`) | Regulatory region, a `NUR_REGIONID_*` value. Use the region where the device operates |
| `inventoryQ`, `inventorySession`, `inventoryRounds` | Used by inventories without parameters (see [Inventory](08-inventory.md#q-session-and-rounds)) |
| `inventoryTarget` (`NUR_SETUP_INVTARGET`) | Which inventoried flag value is queried, normally `NUR_INVTARGET_A` |
| `linkFreq`, `rxDecoding`, `rfProfile` | Tag link speed and encoding; the defaults suit most uses. On NUR2 and NUR3 modules use `rfProfile`: `linkFreq` only selects a matching profile and `rxDecoding` has no effect |
| `readRssiFilter`, `writeRssiFilter`, `inventoryRssiFilter` | Ignore tags weaker or stronger than given RSSI limits (0 = off) |
| `opFlags` (`NUR_SETUP_OPFLAGS`) | Feature bits, for example `NUR_OPFLAGS_EN_HOPEVENTS` to receive hop notifications |
| `autotune` (`NUR_SETUP_AUTOTUNE`) | Automatic antenna re-tuning, see below |

## Antenna tuning

On modules with antenna tuning, `NurApiTuneAntenna()` tunes one antenna for the lowest reflected
power and applies the result; it takes up to about 25 seconds. With `bSaveResults` the result is
also stored in the module. NUR2 and NUR3 modules only measure the reflected power, of the first
enabled antenna.

```c
int dBm[NR_TUNEBANDS];   /* reflected power per band in dBm * 1000; lower is better */

rc = NurApiTuneAntenna(hApi, 0, 1, 0, dBm);   /* antenna 1 (ID 0), wide tune, do not save */
```

`AUTOTUNE_MODE_ENABLE` in `autotune.mode` turns on automatic re-tuning on modules that support it,
which helps when the antenna's surroundings change; NUR2 and NUR3 modules store the setting but do
not use it. To re-tune only when the reflected power is worse than `autotune.threshold_dBm`, also
set `AUTOTUNE_MODE_THRESHOLD_ENABLE`.

## Other radio settings

- `NurApiSetCustomHoptableEx()` sets a custom frequency hop table (region
  `NUR_REGIONID_CUSTOM`), for example for a country without a predefined region. Use only
  frequencies your local regulations allow.
- `NurApiGetReflectedPowerEx()` measures the reflected power of the antenna at a frequency.
- `NurApiContCarrier()`, `NurApiSetExtCarrier()` and `NurApiSetConstantChannelIndex()` are for RF
  testing and certification.
- `NurApiGetGen2XConfig()` and `NurApiSetGen2XConfig()` configure Impinj Gen2X features on
  modules that support them (`NUR_DC_GEN2X`).
- `NurApiSetGPIOConfig()`, `NurApiSetGPIOStatus()` and `NurApiGetGPIOStatus()` configure,
  drive and read the module's GPIO pins; an input change can send `NUR_NOTIFY_IOCHANGE`.
