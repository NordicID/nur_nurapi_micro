# Reading and Writing Tags

Tag access functions read and write the memory of one tag. The sample
[05_tag_memory](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/05_tag_memory/tag_memory.c)
reads any bank, writes a new EPC and writes raw words. They need `CONFIG_GENERIC_READ` and
`CONFIG_GENERIC_WRITE` (both on by default, see [Build Configuration](03-configuration.md)).

## Tag memory

Gen2 tag memory has four banks (`enum NUR_BANK`), addressed in 16-bit words:

| Bank | Contents |
| --- | --- |
| `NUR_BANK_PASSWD` (0) | Kill password (words 0-1) and access password (words 2-3) |
| `NUR_BANK_EPC` (1) | CRC (word 0), PC word (word 1), then the EPC from word 2 |
| `NUR_BANK_TID` (2) | Chip identification, usually read-only |
| `NUR_BANK_USER` (3) | Optional user memory; its size depends on the chip |

Reads and writes are in whole words. Singulation masks are addressed in **bits**, reads and
writes in **words**.

## Singulation

A tag access command goes to whichever tag answers first, unless it is singulated: restricted to
the tag whose memory matches a mask. With several tags in the field, always singulate. The usual
way is by the tag's EPC, as the samples do:

```c
static void singulate_by_epc(uint8_t *flags, struct NUR_SINGULATIONBLOCK *sb,
                             const uint8_t *epc, int epcLen)
{
    *flags |= RW_SBP;                       /* use the singulation block */
    sb->bank = NUR_BANK_EPC;
    sb->address32 = 32;                     /* bit address of the EPC */
    sb->maskbitlen = (uint16_t)(epcLen * 8);
    memcpy(sb->maskdata, epc, epcLen);
}
```

For a tag with an access password, also set `RW_SEC` in the flags and the access password in
`passwd`.

## Reading

```c
static struct NUR_CMD_READ_PARAMS rd;
uint16_t words;

memset(&rd, 0, sizeof(rd));
singulate_by_epc(&rd.flags, &rd.sb, epc, epcLen);
rd.rb.bank = NUR_BANK_TID;
rd.rb.address32 = 0;                        /* word address */
rd.rb.wordcount = 6;                        /* 0: to the end of the bank, on modules that support it */

rc = NurApiReadTag(hApi, &rd, NULL, 6 * 2, &words);
/* NULL buffer: the data stays in hApi->resp->rawdata (words * 2 bytes) until the next call;
   the byte count still caps words, so do not pass 0 */
```

## Writing

```c
static struct NUR_CMD_WRITE_PARAMS wr;

memset(&wr, 0, sizeof(wr));
singulate_by_epc(&wr.flags, &wr.sb, epc, epcLen);
wr.wb.bank = NUR_BANK_USER;
wr.wb.address32 = 0;                        /* word address */
wr.wb.wordcount = 2;                        /* 1-124 words; NUR2 accepts up to 32 */
memcpy(wr.wb.data, data, 4);

rc = NurApiWriteTag(hApi, &wr);
```

`NurApiWriteTagByEPC()` and `NurApiWriteSingulatedTag32()` do the same with the parameters as
arguments, at a cost in stack (see [Memory and Buffers](04-memory.md#parameter-structures-and-stack)).

## Writing a new EPC

`NurApiWriteEPCByEPC()` writes a new EPC and updates the length in the PC word, so the EPC can
change length:

```c
rc = NurApiWriteEPCByEPC(hApi, 0, 0, oldEpc, oldEpcLen, newEpc, newEpcLen);
```

It rewrites the whole PC word with only the new length: the PC word's other bits (UMI, XI and
the numbering system bits) are cleared. The new EPC must be whole words, at most
`NUR_MAX_EPC_LENGTH` bytes. `NurApiWriteEPC()` does the same with any singulation mask.

## Errors from tags

| Code | Meaning |
| --- | --- |
| `NUR_ERROR_G2_SELECT` (`NUR_ERROR_NO_TAG` on some modules) | No tag answered: it is out of range, or the singulation mask matched nothing |
| `NUR_ERROR_G2_TAG_MEM_OVERRUN` | The address range does not exist, e.g. no user memory on this chip |
| `NUR_ERROR_G2_TAG_MEM_LOCKED` | The memory is locked: give the access password, or it cannot be written |
| `NUR_ERROR_G2_TAG_INSUF_POWER` | The tag did not get enough power to write: move it closer |
| `NUR_ERROR_G2_TAG_RESP` | Another Gen2 tag error; the tag's error code is in `hApi->resp->rawdata[0]` |
| `NUR_ERROR_G2_READ`, `NUR_ERROR_G2_WRITE` | The operation failed in the air; retry. Some modules also use `NUR_ERROR_G2_WRITE` for a failed lock, permalock or kill |
| `NUR_ERROR_G2_RD_PART`, `NUR_ERROR_G2_WR_PART` | Only part of the data was read or written |
| `NUR_ERROR_G2_ACCESS` | The tag access failed, usually because of a wrong access password |
