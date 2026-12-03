# Inventory

An inventory finds the tags in the field and stores them in the module's tag buffer; the host
then fetches them. The sample
[02_inventory](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/02_inventory/inventory.c)
shows the whole sequence.

## Clear, inventory, fetch

```c
static int on_tag(struct NUR_API_HANDLE *hApi, struct NUR_IDBUFFER_ENTRY *tag)
{
    /* tag->epcData: tag->epcLen bytes; valid only during this call: copy what you keep. */
    return NUR_SUCCESS;            /* non-zero stops fetching */
}

int read_tags(struct NUR_API_HANDLE *hApi)
{
    int rc, n, count;

    rc = NurApiClearTags(hApi);    /* inventories add to the buffer until it is cleared */
    if (rc != NUR_SUCCESS)
        return rc;

    rc = NurApiInventory(hApi, NULL);   /* NULL: Q, session and rounds from the module setup */
    if (rc == NUR_ERROR_NO_TAG)
        return NUR_SUCCESS;        /* an empty field, not a failure */
    if (rc != NUR_SUCCESS)
        return rc;

    count = hApi->resp->inventory.numTagsMem;   /* save it: the next call overwrites resp */
    for (n = 0; n < count && rc == NUR_SUCCESS; n++)
        rc = NurApiFetchTagAt(hApi, 1, n, on_tag);
    return rc;
}
```

`NurApiInventory()` returns the counts in `hApi->resp->inventory`: `numTagsFound` in this
inventory, `numTagsMem` in the tag buffer, `roundsDone`, `collisions` and the final `Q`. It can
take a few seconds; it waits up to `DEF_LONG_TIMEOUT`.

## Fetching tags

| | `NurApiFetchTagAt()` | `NurApiFetchTags()` |
| --- | --- | --- |
| Tags per exchange | one | all |
| RX buffer needed | one tag (under 100 bytes) | the whole tag list |
| Speed | one exchange per tag | one exchange |
| Clears the module's buffer | no | optionally (`clearModuleTags`) |

With `includeMeta` set, each tag also carries its RSSI, timestamp, frequency, PC word and
channel; without it only the EPC and antenna, which makes the response smaller.
`NurApiFetchTagAt()` needs firmware support (`NUR_DC_FETCHSINGLE`), which current modules have.

The callback gets a `struct NUR_IDBUFFER_ENTRY`:

| Field | Meaning |
| --- | --- |
| `epcData`, `epcLen` | The EPC (pointer into the RX buffer, valid during the callback only) |
| `antennaId` | Zero-based ID of the antenna that saw the tag |
| `rssi`, `scaledRssi` | Signal strength in dBm, and scaled to 0-100 (metadata) |
| `freq`, `channel`, `timestamp` | Frequency in kHz, channel index, module timestamp in ms (metadata) |
| `pc` | The tag's PC word (metadata) |
| `dataLen` | Bytes of inventory read data after the EPC (see [Inventory Read](08-select-filters.md#inventory-read)) |

## XPC words

A tag whose PC word has the XI bit (`XPC_W1_MASK`) sends XPC_W1, and XPC_W2 when XPC_W1 has the
XEB bit (`XPC_EXT_MASK`), in front of its EPC; the module reports them as part of the EPC. Call
`NurApiParseTagXPC()` in the callback to take them off, when tags may carry an XPC. It needs the
PC word, so fetch with `includeMeta` set:

```c
uint16_t xpc1, xpc2;
int n = NurApiParseTagXPC(tag, &xpc1, &xpc2);   /* 0, 1 or 2 words removed */
```

## Q, session and rounds

`params` of `NurApiInventory()` overrides the module setup's defaults for one inventory:

- **Q** sets the number of answer slots per round, 2^Q. Too low for the number of tags causes
  collisions, too high wastes time. 0 lets the module adapt Q to the tag count.
- **Session** (`NUR_SESSION_S0` to `NUR_SESSION_S3`) decides how long a tag remembers that it
  was inventoried. In S0 a tag answers every inventory. In S1 to S3 a tag that answered keeps
  quiet for a while (seconds, depending on the session and the chip), which keeps the number of
  tags per inventory down when many tags stay in the field.
- **Rounds** is the number of query rounds; 0 lets the module decide.

## Finding a single tag

`NurApiScanSingle()` waits until exactly one tag is in the field and reads its EPC; the result is
in `hApi->resp->scansingle`. It suits applications where tags are presented one at a time, such
as a desk reader. `NurApiTraceTag()` looks for one particular tag by a memory mask and reports
its RSSI, which helps when locating a tag.

## Fewer tags, less memory

To inventory only some tags, use [Select filters](08-select-filters.md): non-matching tags do
not answer at all, so they never reach the tag buffer or the RX buffer.
