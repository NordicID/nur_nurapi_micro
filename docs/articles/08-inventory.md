# Inventory

An inventory finds the tags in the field and stores them in the module's tag buffer; the host
then fetches them. The sample
[02_inventory](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/02_inventory/inventory.c)
shows the whole sequence.

## Clear, inventory, fetch

```c
static int on_tag(struct NUR_API_HANDLE *hApi, struct NUR_IDBUFFER_ENTRY *tag)
{
    /* tag->epcData: tag->epcLen bytes, valid only during this call: copy what you keep */
    return NUR_SUCCESS;            /* non-zero stops NurApiFetchTags(); NurApiFetchTagAt() ignores it */
}

int read_tags(struct NUR_API_HANDLE *hApi)
{
    int rc, n, count;

    rc = NurApiClearTags(hApi);    /* inventories add to the buffer until it is cleared */
    if (rc != NUR_SUCCESS)
        return rc;

    rc = NurApiInventory(hApi, NULL);   /* NULL: Q, session and rounds from the module setup */
    if (rc != NUR_SUCCESS && rc != NUR_ERROR_NO_TAG)
        return rc;

    /* NO_TAG is not a failure: the field is empty, or only the last of several antennas saw nothing. */
    rc = NUR_SUCCESS;
    count = 0;
    if (hApi->respLen >= sizeof(hApi->resp->inventory))
        count = hApi->resp->inventory.numTagsMem;   /* save it: the next call overwrites resp */
    for (n = 0; n < count && rc == NUR_SUCCESS; n++)
        rc = NurApiFetchTagAt(hApi, 1, n, on_tag);
    return rc;
}
```

## Fetching tags

| | `NurApiFetchTagAt()` | `NurApiFetchTags()` |
| --- | --- | --- |
| Tags per exchange | one | all |
| RX buffer needed | one tag: under 100 bytes, up to about 150 with inventory read | the whole tag list |
| Speed | one exchange per tag | one exchange |
| Clears the module's buffer | no | optionally (`clearModuleTags`) |

With `includeMeta` set, each tag also carries its RSSI, timestamp, frequency, PC word and
channel; without it only the EPC and antenna. `NurApiFetchTagAt()` needs firmware support
(`NUR_DC_FETCHSINGLE`), which current modules have.

The callback gets a `struct NUR_IDBUFFER_ENTRY`:

| Field | Meaning |
| --- | --- |
| `epcData`, `epcLen` | The EPC (points into the RX buffer, valid during the callback only) |
| `antennaId` | Zero-based ID of the antenna that saw the tag with the strongest RSSI |
| `rssi`, `scaledRssi` | Signal strength in dBm, and scaled to 0-100 (metadata) |
| `freq`, `channel`, `timestamp` | Frequency in kHz, channel index, and time in ms from the start of the inventory, 16 bits (metadata) |
| `pc` | The tag's PC word (metadata) |
| `dataLen` | Bytes of inventory read data after the EPC (see [inventory read](09-select-filters.md#inventory-read)) |

If tags may carry XPC words, call `NurApiParseTagXPC()` in the callback to take them off the
EPC; it needs the PC word, so fetch with `includeMeta` set.

## Q, session and rounds

`params` of `NurApiInventory()` overrides the module setup's values for one inventory:

- **Q**: 2^Q answer slots per round. Too low for the number of tags causes collisions, too high
  wastes time. 0 = automatic: the module adapts Q to the tag count.
- **Session** (`NUR_SESSION_S0` to `NUR_SESSION_S3`): in S0 a tag answers every inventory. In S1
  to S3 a tag that answered stays quiet for a while (from seconds to as long as it is powered,
  depending on the session and the chip), which keeps the number of tags per inventory down when
  many tags stay in the field.
- **Rounds**: query rounds per inventory; 0 = automatic.

To inventory only some tags, use [Select filters](09-select-filters.md): non-matching tags do not
answer at all.

## Finding a single tag

`NurApiScanSingle()` searches until the first tag answers and returns its EPC in
`hApi->resp->scansingle`. With several tags in the field it can be any of them. It suits
applications where tags are presented one at a time, such as a desk reader. `NurApiTraceTag()`
looks for one particular tag by a memory mask and reports its RSSI, which helps when locating a
tag.
