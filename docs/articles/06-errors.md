# Error Handling

Functions that talk to the module return `NUR_SUCCESS` (0) or a `NUR_ERROR_*` code from
`enum NUR_ERRORCODES`. (`NurApiParseTagXPC()` returns a count and `NurApiGetErrorMessage()` a
string.) Check it on every call: when it is not `NUR_SUCCESS`, `hApi->resp` may not hold the
result you expect.

## Where errors come from

| Range | Source | Examples |
| --- | --- | --- |
| 0x01-0x0F | The module rejected the command, or the API rejected an argument | `NUR_ERROR_INVALID_PARAMETER`, `NUR_ERROR_INVALID_COMMAND` |
| 0x10-0x6F | The module, the radio or the tag | `NUR_ERROR_NO_TAG`, `NUR_ERROR_G2_READ`, `NUR_ERROR_BAD_ANTENNA` |
| 0x1000 and up | The API, the transport, or a tag error code translated by the API | `NUR_ERROR_TR_TIMEOUT`, `NUR_ERROR_BUFFER_TOO_SMALL`, `NUR_ERROR_G2_TAG_MEM_LOCKED` |

## Common errors

| Code | Usual cause | What to do |
| --- | --- | --- |
| `NUR_ERROR_TR_TIMEOUT` | No response in time: wrong port or baud rate, module off or restarting, or a read function that returns at once | Check the link; retry; see [Porting](02-porting.md#debugging-the-link) |
| `NUR_ERROR_TR_NOT_CONNECTED`, `NUR_ERROR_TRANSPORT` | Returned by your transport functions: the link failed | Reopen the link |
| `NUR_ERROR_BUFFER_TOO_SMALL` | A response did not fit in the RX buffer, or in the buffer passed to `NurApiGetFWINFO()` | Enlarge that buffer or fetch less per call; see [Memory and Buffers](04-memory.md) |
| `NUR_ERROR_NO_TAG` | No tag answered; after an inventory with several antennas, possibly only on the last one | Normal in an empty field. Check `numTagsMem`: tags found by other antennas are in the tag buffer |
| `NUR_ERROR_G2_SELECT` | Tag access found no matching tag | Check the singulation mask; move the tag closer |
| `NUR_ERROR_INVALID_PARAMETER` | A value is out of range, checked by the API or by the module | Check the function's documentation |
| `NUR_ERROR_NOT_WORD_BOUNDARY` | Tag data is not whole 16-bit words | Use an even byte count |
| `NUR_ERROR_G2_TAG_MEM_OVERRUN`, `NUR_ERROR_G2_TAG_MEM_LOCKED`, `NUR_ERROR_G2_TAG_INSUF_POWER` | The tag refused the operation | See [Reading and Writing Tags](10-tag-access.md#errors-from-tags) |
| `NUR_ERROR_BAD_ANTENNA` | The antenna is disconnected or badly matched | Check the antenna; tune it |
| `NUR_ERROR_OVER_TEMP`, `NUR_ERROR_LOW_VOLTAGE` | The module is too hot or its supply too low | Pause RF operations; check the power supply |
| `NUR_ERROR_INVALID_LENGTH` | The module got a command of unexpected length, or a response was too short | Check the parameters; the firmware may not support this form of the command |
| `NUR_ERROR_INVALID_PACKET` | A response did not have the expected format | Usually a firmware mismatch |

## Error messages

With `HAVE_ERROR_MESSAGES` defined (see [Build Configuration](03-configuration.md)),
`NurApiGetErrorMessage()` returns a description, for example "Transport timeout". It adds the
message strings to flash, so on small devices log the numeric code instead and look it up in
the [error code table](#enum-nur_errorcodes).

```c
static int check(const char *what, int rc)
{
    if (rc != NUR_SUCCESS)
        printf("%s failed: %s (%d)\n", what, NurApiGetErrorMessage(rc), rc);
    return rc;
}
```

## After a timeout

A timeout does not break the API, but the module may still send the late response. The API
matches responses by command code only:

- If the next call sends a different command, the late response is skipped (and passed to
  `UnexpectedCmdHandler`, if set).
- If the next call repeats the same command, for example a retry, the late response is taken as
  its answer.
- During `NurApiWaitEvent()` it is consumed without calling a handler.

So after a timeout, treat the result of an immediate retry of the same command with care. If the
module restarted, for example after a brown-out, it sends `NUR_NOTIFY_BOOT` and its unsaved
settings are gone (see [Notifications](12-events.md)).
