# USB HID Keyboard

In keyboard mode a module connected by USB reads tags by itself and types them to the USB host
as key strokes. Any program with a text field then receives tags without RFID code. The module
is a serial port and a keyboard at the same time, so this API keeps working and can change or
switch off the mode at any time. The sample
[10_hid_keyboard](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/10_hid_keyboard/hid_keyboard.c)
shows and changes every setting.

Keyboard mode exists in the Stix and FR1 readers, and in NUR3 modules for which it was enabled
in production. A module built into another device does not have it. Every other product, and
firmware without the feature, answers `NUR_ERROR_INVALID_COMMAND` to the functions below; use
that to detect it.

## Steps

```c
struct NUR_HID_CONFIG cfg;
uint8_t state;

rc = NurApiHidGetConfig(hApi, &cfg, NULL, &state);
if (rc == NUR_ERROR_INVALID_COMMAND) {
    /* no USB keyboard in this module or firmware */
}

cfg.mode = NUR_HID_MODE_KEYBOARD;
cfg.keyDelayMs = 20;
rc = NurApiHidSetConfig(hApi, NUR_HID_FIELD_MODE | NUR_HID_FIELD_KEYDELAY, &cfg);

rc = NurApiHidSetFormat(hApi, "{EPC}{TAB}{RSSI}{ENTER}");

NurApiModuleRestart(hApi);      /* the new mode takes effect; the serial port name changes */
```

`NurApiHidSetConfig()` changes only the members named in the field mask (`NUR_HID_FIELD_*`),
so a `struct NUR_HID_CONFIG` filled only in those members is enough. The module stores every
change in its non-volatile memory at once; there is nothing to save afterwards, and each call
writes flash.

## Mode and USB identity

The module chooses its USB identity when it starts: a serial port alone, or a serial port and a
keyboard. A new `mode` therefore takes effect at the next restart, for example with
`NurApiModuleRestart()`. All other members are used at once.

The two identities have different USB product IDs (`0x0112` without and `0x0911` with the
keyboard), so the operating system gives the serial port another name after the change: close
the port and find it again. `NUR_HID_STATE_USB_KEYBOARD` in the state tells which identity is
in use now, and `NUR_HID_STATE_READY` that the USB host has taken the keyboard into use. The
bootloader always uses the identity without the keyboard, see
[Firmware Update](13-firmware-update.md#switching-modes).

## What is typed

Each tag is typed as one line built from the format string: literal text (characters `0x20` to
`0x7E`) with tokens in braces. The default is `{EPC}{ENTER}`. `NurApiHidSetFormat()` with `NULL`
or an empty string restores it.

| Token | Typed as |
|---|---|
| `{EPC}` | The EPC as hexadecimal digits, without separators |
| `{ASCIIEPC}` | The EPC bytes as characters; bytes outside `0x21`..`0x7E` are left out |
| `{PC}` | The PC word as four hexadecimal digits |
| `{RSSI}` | The RSSI in dBm, as a signed decimal number |
| `{ANT}` | The antenna number, starting from 0 |
| `{FREQ}` | The frequency in kHz |
| `{READ:bank,address,words}` | Tag memory, read together with the EPC, as hexadecimal digits: `bank` 0..3 (`NUR_BANK_PASSWD`, `NUR_BANK_EPC`, `NUR_BANK_TID`, `NUR_BANK_USER`), `address` the first word, `words` 1..32 |
| `{ASCIIREAD:bank,address,words}` | The same memory as characters; bytes outside `0x21`..`0x7E` are left out |
| `{TAB}` | The Tab key |
| `{ENTER}`, `{CR}`, `{LF}` | The Enter key |

An opening brace always starts a token, so it cannot be typed as text. A format string may
contain one `{READ}` or `{ASCIIREAD}` token; the module then reads that memory from every tag
in the same read round. This does not use or change the inventory read configuration
(`NurApiSetInventoryReadConfig()`).

## Layout and options

A keyboard sends key positions, and the host turns them into characters with its own keyboard
layout. Set `layout` (`NUR_HID_LAYOUT_*`) to the layout the host uses, or the host shows other
characters than the module means. The layouts follow those of Windows. Check the result with
`NurApiHidTest()`.

- `NUR_HID_OPTION_NUMPAD_DIGITS` types the digits with the numeric keypad keys, which give the
  same digit in every layout. If Num Lock is off in the host, the module presses Num Lock
  before the first digit and again when everything has been typed. A host without Num Lock
  gets the digits from the main keys after the first attempt.
- `NUR_HID_OPTION_CAPSLOCK_COMP` (on by default) types the same characters while Caps Lock is
  on in the host: it covers the letters, and in the German and French layouts also the digits
  and the other keys that Caps Lock changes in Windows. A host that applies Caps Lock to the
  letters only gets wrong digits in those two layouts while Caps Lock is on; use
  `NUR_HID_OPTION_NUMPAD_DIGITS` there.
- `NUR_HID_OPTION_UPPERCASE_HEX` (on by default) types the hexadecimal digits A-F in upper
  case.

Keys are sent one at a time, with a pause of `keyDelayMs` after each. Raise it when the host
loses keys; lower it for speed. At the default 10 ms a 96-bit EPC with Enter takes about 0.3 s,
so the keyboard suits a few tags at a time, not a large tag population.

## Reading

The module reads with the stored module setup (TX level, region, antennas, session, Q: see
[Module Setup](07-module-setup.md)). `triggers` selects what starts a read; the bits can be
combined:

- `NUR_HID_TRIGGER_AUTO`: the module reads all the time. A tag is typed once when it is found,
  and again only after it has been out of the field for `holdOffMs`. A tag counts as out of
  the field only when the read rounds have also missed it twice in a row on every antenna in
  use, so a short hold-off time does not type a tag that stays again and again. After a read
  round that typed no new tag the module pauses for `autoIntervalMs`.
- `NUR_HID_TRIGGER_GPIO`: a GPIO or sensor input configured to scan a single tag or to
  inventory (see `NurApiSetGPIOConfig()`) starts that read, and the tags are typed instead of
  being sent as notifications. A GPIO input starts the read only on its configured edge.
- `NUR_HID_TRIGGER_LED`: pressing the lock key selected with `ledKey` twice within 500 ms, on
  any keyboard of the USB host, starts the read selected with `ledAction`. The two presses
  leave the lock state as it was; one press alone starts nothing. Some KVM switches use a
  double press of Scroll Lock themselves: select another key then.

A single read (`NUR_HID_LEDACTION_SINGLE`, or a GPIO input that scans a single tag) reads
until a round finds a tag, for at most the scan single trigger timeout of the module setup,
and types the strongest tag. An inventory read types every tag once and ends when no new tag
has been typed for the inventory trigger timeout of the module setup.

The module remembers the tags it has typed in its tag buffer, the one `NurApiInventory()` fills
and `NurApiFetchTags()` reads. It takes the buffer when it has a tag to remember: tags left there
by an earlier inventory are removed at that moment. The tags typed are removed again when your
application sends a command, so it never fetches them. A single read does not use the buffer. So
with keyboard mode on, fetch the tags right after an inventory.

## A host using this API has priority

Any command sent with this API stops the reading, drops the keys not typed yet and sets
`NUR_HID_STATE_PAUSED`. Reading resumes when no command has arrived for `hostQuietMs`; tags
still in the field are then typed again. Until then the triggers are ignored, and GPIO and
sensor inputs send their notifications as without keyboard mode. An open serial port alone
does not pause the keyboard.

## Testing

`NurApiHidTest()` types a text, or with `NULL` the format string filled with a sample tag. Use
it to check that the host's keyboard layout gives the characters you expect. The keys go to
whatever has the keyboard focus on the USB host. The function returns `NUR_ERROR_NOT_READY`
when the host does not have the keyboard in use, which is always the case before the restart
that makes the keyboard mode take effect.
