# Notifications

Besides answering commands, the module sends notifications on its own: after it boots, on
frequency hops, after an automatic antenna re-tune, with diagnostics reports and more. The API
passes each one to the `UnsolEventHandler` callback of the handle. The sample
[07_events](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/07_events/events.c)
enables and prints them.

## Receiving notifications

```c
static volatile int moduleRebooted;

static void on_event(struct NUR_API_HANDLE *hApi)
{
    switch (hApi->resp->cmd) {
    case NUR_NOTIFY_BOOT:
        if (hApi->resp->rawdata[0] != 'L')   /* "LOADER": the bootloader, e.g. during an update */
            moduleRebooted = 1;              /* "APP": unsaved settings are gone */
        break;
    case NUR_NOTIFY_HOPEVENT:
        /* hApi->resp->hopeventdata.freqKhz */
        break;
    }
}

hApi->UnsolEventHandler = on_event;
```

Notifications are delivered in two ways:

- **During any command.** A notification that arrives while a function waits for its response
  is passed to the handler, and the function goes on waiting.
- **When idle.** `NurApiWaitEvent()` waits for one packet; a notification is passed to the
  handler. Call it from the main loop:

```c
for (;;) {
    if (moduleRebooted) {
        moduleRebooted = 0;
        configure_module(hApi);   /* re-apply runtime settings */
    }
    /* ... periodic work, e.g. an inventory ... */
    NurApiWaitEvent(hApi, 10);    /* about 10 ms; also paces the loop */
}
```

Delivery is best effort: a notification that is still arriving when a wait ends, or that arrives
right behind a response, can be lost (see [Porting](02-porting.md#threading-timing-and-recovery)).

## In the handler

The handler runs inside the API call that received the packet, which may still be in progress.
**Do not call NurApi functions from it**: they would overwrite the TX buffer and `hApi->resp`
of the call in progress. Record what happened and act on it from the main loop, as above. The
notification data in `hApi->resp` is valid only during the handler; `hApi->respLen` gives its
length.

## Notification codes

| Code | When | Data |
| --- | --- | --- |
| `NUR_NOTIFY_BOOT` | The module has started | `rawdata`: "APP", or "LOADER" in the bootloader |
| `NUR_NOTIFY_HOPEVENT` | Frequency hop, if enabled with `NUR_OPFLAGS_EN_HOPEVENTS` | `hApi->resp->hopeventdata` |
| `NUR_NOTIFY_AUTOTUNE` | Automatic re-tune, if enabled with `NUR_OPFLAGS_EN_TUNEEVENTS`. NUR2 sends it with each inventory, with its carrier cancellation values; NUR3 does not send it | `hApi->resp->tuneeventdata` |
| `NUR_NOTIFY_DIAG` | Diagnostics report, configured with `NurApiDiagSetConfig()`; warnings are on by default | `hApi->resp->diagreport` |
| `NUR_NOTIFY_DEBUGMSG` | Debug text from the module; error messages are on by default | `hApi->respLen` characters in `rawdata` |
| `NUR_NOTIFY_IOCHANGE` | A GPIO or sensor changed, if configured | `rawdata` |
| `NUR_NOTIFY_TRIGGERREAD` | A GPIO-triggered single tag read | `rawdata` |
| `NUR_NOTIFY_INVENTORY` | Results of an inventory stream or of an inventory triggered by a GPIO or sensor | `rawdata` |

Enable hop and tune notifications through the `opFlags` field of the module setup (see
[Module Setup](07-module-setup.md)):

```c
NurApiGetModuleSetup(hApi, NUR_SETUP_OPFLAGS);
setup.flags = NUR_SETUP_OPFLAGS;
setup.opFlags = hApi->resp->loadsetup.opFlags | NUR_OPFLAGS_EN_HOPEVENTS;
NurApiSetModuleSetup(hApi, &setup);
```

## Streaming

The module can also stream inventory results continuously as `NUR_NOTIFY_INVENTORY` notifications.
A stream stops by itself after about 20 seconds, with a last notification whose `stopped` field is
1. Streaming is not recommended with NurMicroApi: the stream needs a fast host and large buffers,
and the API has no stream functions. Run inventories periodically instead, as the [MCU
template](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/mcu_template/main.c)
does. `NurApiStopContinuous()` stops any continuous operation the module is running.

## Other handlers

- `UnexpectedCmdHandler` is called for a response to a command other than the one being waited
  for, for example a late response after a timeout (see [Error Handling](06-errors.md#after-a-timeout)).
- `IgnoredByteHandler` is called for each byte between packets that is not the start byte
  (0xA5), which helps to diagnose a wrong baud rate or noise on the line.
