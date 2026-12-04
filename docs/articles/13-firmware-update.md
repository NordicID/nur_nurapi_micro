# Firmware Update

The module has two firmwares: the application (mode `'A'`, all RFID functions) and the bootloader
(mode `'B'`, firmware programming). An application update switches the module to the bootloader,
programs the new image page by page, and switches back. The sample
[09_fw_update](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/09_fw_update/fw_update.c)
does the whole sequence. Use only firmware images made for your module.

## Steps

```c
static int on_progress(struct NUR_API_HANDLE *hApi, struct NUR_PRGPROGRESS_DATA *prg)
{
    /* prg->curPage of prg->totalPages done; prg->error set on failure */
    return 0;                                   /* non-zero stops programming */
}

char mode;

NurApiGetMode(hApi, &mode);
if (mode == 'A') {
    NurApiEnterBoot(hApi);                      /* restarts the module into the bootloader */
    /* USB: close the port now. Wait for the restart, reopen, and continue only in mode 'B' */
}

rc = NurApiProgramApp(hApi, on_progress, image, imageLen);

if (rc == NUR_SUCCESS) {
    NurApiEnterBoot(hApi);                      /* in the bootloader: back to the application */
    /* close, wait and reopen as above, then check for mode 'A' and NurApiGetVersions() */
}
```

## Switching modes

`NurApiEnterBoot()` answers, then restarts the module into its other firmware: from the
application into the bootloader, and from the bootloader back into the application, if the
application image is valid. Some modules answer but stay in the application, so always check the
mode with `NurApiGetMode()` before programming. Wait for the restart before the next command. A
USB-connected module re-enumerates when it restarts: its serial port disappears and comes back.
Close the port right after `NurApiEnterBoot()` returns and reopen it after the restart: on Linux,
a port still open then comes back under another name. On a plain UART the link stays open. The
sample retries `NurApiGetMode()` for up to 15 seconds.

## Programming

`NurApiProgramApp()` writes the image in `NUR_FLASH_PAGE_SIZE` (256-byte) pages and then validates
it with a CRC-32; its documentation lists the costs. The image only needs to be readable: on an
MCU, pass a pointer to it in flash (cast a `const` image to `uint8_t *`; the API does not change
it). The TX buffer must hold one page write, about 270 bytes.

If programming is interrupted, for example by a power loss, the module stays in the bootloader,
which survives. Start the update again to finish it.

## Bootloader update

`NurApiProgramBootloader()` programs the bootloader itself. If this is interrupted, the module may
not start at all. Update the bootloader only when told to, with a stable link and power.
