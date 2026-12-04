# Select Filters and Inventory Read

Two ways to get more out of one inventory: Select filters make only matching tags answer, and
inventory read returns tag memory (for example the TID) together with each EPC.

## Select filters

`NurApiInventoryEx()` sends Gen2 Select commands before the inventory, so only matching tags
answer. This is faster and needs less memory than inventorying everything and discarding tags on
the host. From the sample
[03_select](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/03_select/select.c),
inventorying only tags whose EPC starts with a prefix:

```c
static struct NUR_CMD_INVENTORYEX_PARAMS params;   /* ~580 bytes: keep it off the stack */
struct NUR_CMD_INVENTORYEX_FILTER *filter = &params.filters[0];

memset(&params, 0, sizeof(params));
params.Q = 0;                                /* automatic */
params.rounds = 0;                           /* automatic */
params.session = NUR_SESSION_S0;
params.inventoryTarget = NUR_INVTARGET_A;
params.inventorySelState = NUR_SELSTATE_SL;  /* only tags with SL asserted answer */
params.filterCount = 1;

filter->target = NUR_SESSION_SL;             /* the filter sets the SL flag ... */
filter->action = NUR_FACTION_0;              /* ... on matching tags, and clears it on the others */
filter->bank = NUR_BANK_EPC;
filter->address = 32;                        /* bit address: the EPC starts after CRC and PC */
memcpy(filter->maskdata, prefix, prefixLen);
filter->maskbitlen = (uint8_t)(prefixLen * 8);

NurApiClearTags(hApi);
rc = NurApiInventoryEx(hApi, &params);       /* then fetch as after NurApiInventory() */
```

- **Mask**: `maskbitlen` bits of `maskdata`, compared from bit `address` of `bank`. Addresses are
  in bits: in the EPC bank the CRC is bits 0-15, the PC word 16-31 and the EPC starts at bit 32.
  `maskbitlen` is 8 bits wide, so a mask is at most 255 bits.
- **Target**: the flag the filter changes, `NUR_SESSION_SL` (the "selected" flag) or a session
  flag `NUR_SESSION_S0` to `NUR_SESSION_S3`.
- **Action**: what happens to matching and non-matching tags, `NUR_FACTION_0` to
  `NUR_FACTION_7`. `NUR_FACTION_0` (match: set, no match: clear) is the usual choice for one
  filter; with several filters, combine actions to build AND, OR or NOT conditions.
- **inventorySelState** and **inventoryTarget** pick which tags the inventory queries:
  `NUR_SELSTATE_SL` or `NUR_SELSTATE_NOTSL` by the SL flag, `NUR_SELSTATE_ALL` ignoring it, and
  `NUR_INVTARGET_A` or `NUR_INVTARGET_B` by the session flag.
- Up to `NUR_MAX_FILTERS` (8) filters, applied in order. Only the used bytes of each mask are
  sent.

The results are as for `NurApiInventory()`, except that the call succeeds with `numTagsFound` 0
when nothing matched. Each call uses only the next enabled antenna: with several antennas, call it
once per antenna. Do not pass NULL parameters: the module then runs no inventory.

## Inventory read

Inventory read makes the module also read a block of memory from every tag it inventories, so
you get, for example, EPC and TID per tag without a separate read per tag. It is module state:
set it, run inventories, and restore the previous configuration when done. From the sample
[04_inventory_read](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/04_inventory_read/inventory_read.c):

```c
struct NUR_CMD_IRCONFIG_PARAMS saved, ir;

rc = NurApiGetInventoryReadConfig(hApi);
if (rc != NUR_SUCCESS)
    return rc;
if (hApi->respLen < sizeof(saved))
    return NUR_ERROR_INVALID_LENGTH;
saved = hApi->resp->irconfig;        /* to restore it afterwards */

memset(&ir, 0, sizeof(ir));
ir.active = 1;
ir.type = NUR_IR_EPCDATA;            /* NUR_IR_DATAONLY: the data replaces the EPC */
ir.bank = NUR_BANK_TID;
ir.wAddress = 0;                     /* word address */
ir.wLength = 4;                      /* words */
NurApiSetInventoryReadConfig(hApi, &ir);

NurApiClearTags(hApi);
NurApiInventory(hApi, NULL);         /* then fetch the tags */

NurApiSetInventoryReadConfig(hApi, &saved);
```

Fetch the tags with `includeMeta` set: without it the module leaves the data out. In the fetch
callback the data follows the EPC: `tag->dataLen` bytes from `tag->epcData + tag->epcLen`. Tags
whose read fails, for example because the bank is shorter than requested, are not reported. At
most `NUR_MAX_IRDATA_LENGTH` (64) bytes can be read per tag. Inventory read needs firmware support
(`NUR_DC_INVREAD`).
