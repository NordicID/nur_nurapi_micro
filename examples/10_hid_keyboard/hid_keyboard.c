/*
	Copyright (c) 2026 Nordic ID.

	Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"),
	to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense,
	and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

	The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
	WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
*/


/*
 * 10_hid_keyboard - Configure the USB HID keyboard mode
 *
 * Shows:   In keyboard mode a module connected by USB reads tags by itself and types them to
 *          the USB host as key strokes, so any program with a text field receives tags without
 *          RFID code. The module is then a serial port and a keyboard at the same time: this
 *          sample reads and changes the keyboard settings over the serial port.
 * API:     NurApiHidGetConfig, NurApiHidSetConfig, NurApiHidGetFormat, NurApiHidSetFormat,
 *          NurApiHidTest, NurApiModuleRestart
 * Notes:   - The module stores every change at once, so changes need --confirm.
 *          - A new mode takes effect when the module restarts (--restart). The module then has
 *            another USB identity and its serial port gets another name: find the port again.
 *          - The keyboard types into whatever has the keyboard focus on the USB host.
 *          - The Stix and FR1 readers have the keyboard, and NUR3 modules for which it was
 *            enabled in production; others answer NUR_ERROR_INVALID_COMMAND.
 * Memory:  NurApiHidSetConfig sends only the members up to the last one named in the field
 *          mask; the format string needs up to NUR_HID_FORMAT_MAX_LEN + 1 bytes.
 * Usage:   example_hid_keyboard --port COM7                                  (show settings)
 *          example_hid_keyboard --port COM7 --mode keyboard --restart --confirm
 *          example_hid_keyboard --port COM7 --key-delay 20 --hold-off 5000 --confirm
 *          example_hid_keyboard --port COM7 --format "{EPC}{TAB}{RSSI}{ENTER}" --confirm
 *          example_hid_keyboard --port COM7 --test Hello
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sample_common.h"

static const char *usage = "--port <port> [options]\n\n"
	"Without options, prints the keyboard settings. Changes are stored in the module at once\n"
	"and need --confirm.\n"
	"  --mode off|keyboard     Keyboard mode; takes effect when the module restarts.\n"
	"  --restart               Restart the module after the changes. Its serial port may get\n"
	"                          another name.\n"
	"  --triggers <list>       What starts reading: auto, gpio, led (comma separated) or none.\n"
	"  --layout <name>         Host keyboard layout: us, de, fr, uk or nordic.\n"
	"  --options <list>        numpad, capslock, upper (comma separated) or none.\n"
	"  --key-delay <ms>        Pause after each key, 0..255.\n"
	"  --led-key num|caps|scroll      Lock key of the led trigger.\n"
	"  --led-action single|inventory  What the led trigger starts.\n"
	"  --hold-off <ms>         Time a tag must be out of the field before it is typed again.\n"
	"  --host-quiet <ms>       Time without NUR commands before typing resumes, 500 or more.\n"
	"  --auto-interval <ms>    Pause after a read round that typed no new tag.\n"
	"  --format <string>       What is typed for a tag, e.g. \"{EPC}{ENTER}\". Tokens: {EPC}\n"
	"                          {ASCIIEPC} {PC} {RSSI} {ANT} {FREQ} {TAB} {ENTER} {CR} {LF}\n"
	"                          {READ:bank,address,words} {ASCIIREAD:bank,address,words}.\n"
	"  --default-format        Restore the default format string.\n"
	"  --test [text]           Type the text now, or the format with a sample tag. Needs no\n"
	"                          --confirm; the keys go to the window that has the focus.";

struct name_value {
	const char *name;
	unsigned value;
};

static const struct name_value modes[] = {
	{ "off", NUR_HID_MODE_OFF }, { "keyboard", NUR_HID_MODE_KEYBOARD }, { NULL, 0 } };
static const struct name_value triggers[] = {
	{ "auto", NUR_HID_TRIGGER_AUTO }, { "gpio", NUR_HID_TRIGGER_GPIO }, { "led", NUR_HID_TRIGGER_LED }, { NULL, 0 } };
static const struct name_value layouts[] = {
	{ "us", NUR_HID_LAYOUT_US }, { "de", NUR_HID_LAYOUT_DE }, { "fr", NUR_HID_LAYOUT_FR },
	{ "uk", NUR_HID_LAYOUT_UK }, { "nordic", NUR_HID_LAYOUT_NORDIC }, { NULL, 0 } };
static const struct name_value options[] = {
	{ "numpad", NUR_HID_OPTION_NUMPAD_DIGITS }, { "capslock", NUR_HID_OPTION_CAPSLOCK_COMP },
	{ "upper", NUR_HID_OPTION_UPPERCASE_HEX }, { NULL, 0 } };
static const struct name_value led_keys[] = {
	{ "num", NUR_HID_LEDKEY_NUMLOCK }, { "caps", NUR_HID_LEDKEY_CAPSLOCK }, { "scroll", NUR_HID_LEDKEY_SCROLLLOCK }, { NULL, 0 } };
static const struct name_value led_actions[] = {
	{ "single", NUR_HID_LEDACTION_SINGLE }, { "inventory", NUR_HID_LEDACTION_INVENTORY }, { NULL, 0 } };

static const char *name_of(const struct name_value *table, unsigned value)
{
	for (; table->name; table++) {
		if (table->value == value)
			return table->name;
	}
	return "?";
}

static void print_bits(const struct name_value *table, unsigned bits)
{
	const char *sep = "";

	if (bits == 0)
		printf("none");
	for (; table->name; table++) {
		if (bits & table->value) {
			printf("%s%s", sep, table->name);
			sep = ",";
		}
	}
	printf("\n");
}

/* Look up one name of `len` characters. Returns 1 and sets *value, or 0. */
static int find_name(const struct name_value *table, const char *name, size_t len, unsigned *value)
{
	for (; table->name; table++) {
		if (strlen(table->name) == len && strncmp(table->name, name, len) == 0) {
			*value = table->value;
			return 1;
		}
	}
	return 0;
}

/* Option with one name from `table`. Returns 1 when given and valid, 0 when absent,
   -1 after printing an error. */
static int arg_name(int argc, char **argv, const char *opt, const struct name_value *table, uint8_t *out)
{
	const char *arg;
	unsigned value;

	if (!nur_arg_string(argc, argv, opt, &arg))
		return -1;
	if (!arg)
		return 0;
	if (!find_name(table, arg, strlen(arg), &value)) {
		fprintf(stderr, "Invalid %s value '%s'\n", opt, arg);
		return -1;
	}
	*out = (uint8_t)value;
	return 1;
}

/* Option with a comma separated list of names from `table`, or "none". Returns as arg_name. */
static int arg_bits(int argc, char **argv, const char *opt, const struct name_value *table, uint8_t *out)
{
	const char *arg, *end;
	unsigned bits = 0, value;

	if (!nur_arg_string(argc, argv, opt, &arg))
		return -1;
	if (!arg)
		return 0;
	if (strcmp(arg, "none") != 0) {
		for (;; arg = end + 1) {
			end = strchr(arg, ',');
			if (!find_name(table, arg, end ? (size_t)(end - arg) : strlen(arg), &value)) {
				fprintf(stderr, "Invalid %s value '%s'\n", opt, arg);
				return -1;
			}
			bits |= value;
			if (!end)
				break;
		}
	}
	*out = (uint8_t)bits;
	return 1;
}

/* Option with a number of milliseconds. Returns as arg_name. */
static int arg_ms(int argc, char **argv, const char *opt, unsigned long max, unsigned long *out)
{
	if (!nur_arg_flag(argc, argv, opt))
		return 0;
	if (!nur_arg_value(argc, argv, opt)) {
		fprintf(stderr, "Option %s needs a value\n", opt);
		return -1;
	}
	return nur_arg_uint(argc, argv, opt, max, out) ? 1 : -1;
}

static int print_settings(struct NUR_API_HANDLE *hApi)
{
	struct NUR_HID_CONFIG cfg;
	char format[NUR_HID_FORMAT_MAX_LEN + 1];
	uint8_t state = 0;
	int rc;

	rc = NurApiHidGetConfig(hApi, &cfg, NULL, &state);
	if (rc == NUR_ERROR_INVALID_COMMAND) {
		fprintf(stderr, "This module or its firmware has no USB HID keyboard mode.\n");
		return rc;
	}
	if (nur_print_error("NurApiHidGetConfig", rc) != NUR_SUCCESS)
		return rc;

	printf("Keyboard mode:      %s\n", name_of(modes, cfg.mode));
	printf("USB identity now:   %s\n", (state & NUR_HID_STATE_USB_KEYBOARD) ? "serial port and keyboard" : "serial port only");
	if (((state & NUR_HID_STATE_USB_KEYBOARD) != 0) != (cfg.mode == NUR_HID_MODE_KEYBOARD))
		printf("                    (the mode takes effect when the module restarts)\n");
	printf("Keyboard in use:    %s\n", (state & NUR_HID_STATE_READY) ? "yes" : "no");
	printf("Triggers:           ");
	print_bits(triggers, cfg.triggers);
	printf("Layout:             %s\n", name_of(layouts, cfg.layout));
	printf("Options:            ");
	print_bits(options, cfg.options);
	printf("Key delay:          %u ms\n", cfg.keyDelayMs);
	printf("Lock key trigger:   %s key, %s\n", name_of(led_keys, cfg.ledKey), name_of(led_actions, cfg.ledAction));
	printf("Hold-off:           %u ms\n", cfg.holdOffMs);
	printf("Host quiet time:    %u ms\n", cfg.hostQuietMs);
	printf("Auto interval:      %u ms\n", cfg.autoIntervalMs);

	rc = NurApiHidGetFormat(hApi, format, sizeof(format));
	if (nur_print_error("NurApiHidGetFormat", rc) == NUR_SUCCESS)
		printf("Format:             %s\n", format);
	return rc;
}

int main(int argc, char **argv)
{
	struct nur_sample_opts opts;
	struct NUR_API_HANDLE *hApi;
	struct NUR_HID_CONFIG cfg;
	const char *format;
	unsigned long ms;
	uint32_t mask = 0;
	int r, rc = NUR_SUCCESS;
	int defaultFormat, restart, test;

	memset(&cfg, 0, sizeof(cfg));
	if (!nur_sample_parse(argc, argv, usage, &opts) || !nur_arg_string(argc, argv, "--format", &format))
		return EXIT_FAILURE;

	/* Collect the members to change and name them in the field mask */
	if ((r = arg_name(argc, argv, "--mode", modes, &cfg.mode)) < 0) return EXIT_FAILURE;
	if (r) mask |= NUR_HID_FIELD_MODE;
	if ((r = arg_bits(argc, argv, "--triggers", triggers, &cfg.triggers)) < 0) return EXIT_FAILURE;
	if (r) mask |= NUR_HID_FIELD_TRIGGERS;
	if ((r = arg_name(argc, argv, "--layout", layouts, &cfg.layout)) < 0) return EXIT_FAILURE;
	if (r) mask |= NUR_HID_FIELD_LAYOUT;
	if ((r = arg_bits(argc, argv, "--options", options, &cfg.options)) < 0) return EXIT_FAILURE;
	if (r) mask |= NUR_HID_FIELD_OPTIONS;
	if ((r = arg_name(argc, argv, "--led-key", led_keys, &cfg.ledKey)) < 0) return EXIT_FAILURE;
	if (r) mask |= NUR_HID_FIELD_LEDKEY;
	if ((r = arg_name(argc, argv, "--led-action", led_actions, &cfg.ledAction)) < 0) return EXIT_FAILURE;
	if (r) mask |= NUR_HID_FIELD_LEDACTION;
	if ((r = arg_ms(argc, argv, "--key-delay", 255, &ms)) < 0) return EXIT_FAILURE;
	if (r) { cfg.keyDelayMs = (uint8_t)ms; mask |= NUR_HID_FIELD_KEYDELAY; }
	if ((r = arg_ms(argc, argv, "--hold-off", 65535, &ms)) < 0) return EXIT_FAILURE;
	if (r) { cfg.holdOffMs = (uint16_t)ms; mask |= NUR_HID_FIELD_HOLDOFF; }
	if ((r = arg_ms(argc, argv, "--host-quiet", 65535, &ms)) < 0) return EXIT_FAILURE;
	if (r) { cfg.hostQuietMs = (uint16_t)ms; mask |= NUR_HID_FIELD_HOSTQUIET; }
	if ((r = arg_ms(argc, argv, "--auto-interval", 65535, &ms)) < 0) return EXIT_FAILURE;
	if (r) { cfg.autoIntervalMs = (uint16_t)ms; mask |= NUR_HID_FIELD_AUTOINTERVAL; }

	defaultFormat = nur_arg_flag(argc, argv, "--default-format");
	restart = nur_arg_flag(argc, argv, "--restart");
	test = nur_arg_flag(argc, argv, "--test");

	if ((mask || format || defaultFormat || restart) && !opts.confirm) {
		fprintf(stderr, "This changes settings stored in the module. Add --confirm to proceed.\n");
		return EXIT_FAILURE;
	}

	hApi = nur_sample_connect(&opts, 1);
	if (!hApi)
		return EXIT_FAILURE;

	if (mask)
		rc = nur_print_error("NurApiHidSetConfig", NurApiHidSetConfig(hApi, mask, &cfg));
	if (rc == NUR_SUCCESS && (format || defaultFormat))
		rc = nur_print_error("NurApiHidSetFormat", NurApiHidSetFormat(hApi, defaultFormat ? NULL : format));
	if (rc == NUR_SUCCESS)
		rc = print_settings(hApi);

	if (rc == NUR_SUCCESS && test) {
		/* NULL (no text given) types the format string with a sample tag */
		rc = NurApiHidTest(hApi, nur_arg_value(argc, argv, "--test"));
		if (rc == NUR_ERROR_NOT_READY)
			fprintf(stderr, "The USB host does not have the keyboard in use (or it is still typing).\n");
		else if (nur_print_error("NurApiHidTest", rc) == NUR_SUCCESS)
			printf("Typing...\n");
	}

	if (rc == NUR_SUCCESS && restart) {
		rc = nur_print_error("NurApiModuleRestart", NurApiModuleRestart(hApi));
		if (rc == NUR_SUCCESS)
			printf("Restarting. If the mode changed, the serial port now has another name.\n");
	}

	nur_sample_disconnect(hApi);
	return rc == NUR_SUCCESS ? EXIT_SUCCESS : EXIT_FAILURE;
}
