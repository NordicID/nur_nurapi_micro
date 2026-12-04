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
	Helpers shared by the samples: command line handling, connecting to the reader and printing.
	Nothing here is needed to use NurMicroApi; it only keeps the samples focused on the API calls.
*/

#ifndef NUR_SAMPLE_COMMON_H
#define NUR_SAMPLE_COMMON_H

#include <stddef.h>
#include <stdint.h>
#include "NurMicroApi.h"

#define NUR_SAMPLE_DEFAULT_BAUD 115200

struct nur_sample_opts {
	const char *port;   /* --port, or the NUR_PORT environment variable */
	uint32_t baud;      /* --baud, default NUR_SAMPLE_DEFAULT_BAUD */
	int confirm;        /* --confirm given: allow operations that change tags or the module */
};

/* Parse the common options (--port, --baud, --confirm, --help) and leave the rest to the sample.
   usage: sample-specific usage text, printed for --help (then exits with success) and on errors.
   Returns 1 to continue, 0 on invalid arguments (the sample should exit with failure). */
int nur_sample_parse(int argc, char **argv, const char *usage, struct nur_sample_opts *opts);

/* Value following option `name` (e.g. "--epc"), or NULL when not given or followed by another option. */
const char *nur_arg_value(int argc, char **argv, const char *name);

/* String option: sets *value to its value, or NULL when the option is absent.
   Returns 0 after printing an error if the option is given without a value. */
int nur_arg_string(int argc, char **argv, const char *name, const char **value);

/* Nonzero if flag `name` (e.g. "--all") is present. */
int nur_arg_flag(int argc, char **argv, const char *name);

/* Unsigned decimal option. Leaves *value (the default) unchanged when the option is absent.
   Returns 0 after printing an error if the value is missing, not a number or above `max`. */
int nur_arg_uint(int argc, char **argv, const char *name, unsigned long max, unsigned long *value);

/* Memory bank option: passwd, epc, tid or user (NUR_BANK_*). Leaves *bank unchanged when absent.
   Returns 0 after printing an error for any other value. */
int nur_arg_bank(int argc, char **argv, const char *name, int *bank);

/* Hex data option (e.g. --data, --epc). Returns the byte count, 0 when absent,
   or -1 after printing an error (odd length, not hex, longer than cap). */
int nur_arg_hex(int argc, char **argv, const char *name, uint8_t *out, size_t cap);

/* Required --epc <hex> of the target tag, up to NUR_MAX_EPC_LENGTH bytes.
   Returns the EPC length, or -1 after printing an error (missing or invalid). */
int nur_arg_epc(int argc, char **argv, uint8_t epc[NUR_MAX_EPC_LENGTH]);

/* --password <8 hex digits>: the 32-bit access/kill password. Returns 1 and sets *password
   (0 when absent), or 0 after printing an error. */
int nur_arg_password(int argc, char **argv, uint32_t *password);

/* Singulation: make a tag operation apply only to the tag whose EPC is `epc`. Tag operations
   (read, write, lock, kill...) go to whichever tag answers first unless singulated, so always
   singulate in real use. Sets RW_SBP in *flags and fills *sb: EPC bank, bit address 32 (after
   CRC-16 and PC), mask = the EPC. */
void nur_singulate_by_epc(uint8_t *flags, struct NUR_SINGULATIONBLOCK *sb, const uint8_t *epc, int epcLen);

/* Open the port, set up the API handle with static RX/TX buffers and check that the module answers.
   requireAppMode: fail unless the module runs its application firmware (mode 'A'), which is what
   all RFID operations need; pass 0 only for bootloader work such as firmware updates.
   Always returns the same static handle (one connection at a time), or NULL after printing the reason. */
struct NUR_API_HANDLE *nur_sample_connect(const struct nur_sample_opts *opts, int requireAppMode);

/* Close the port opened by nur_sample_connect. */
void nur_sample_disconnect(struct NUR_API_HANDLE *hApi);

/* Sleep for `ms` milliseconds. */
void nur_sleep_ms(unsigned ms);

/* Print "<what> failed: <message> (<code>)" to stderr when rc is not NUR_SUCCESS. Returns rc. */
int nur_print_error(const char *what, int rc);

/* Convert a hex string ("3000E2...") to bytes. Returns the byte count, or -1 if the string has an
   odd length, non-hex characters or does not fit in `cap` bytes. */
int nur_hex_to_bin(const char *hex, uint8_t *out, size_t cap);

/* Print bytes as contiguous upper-case hex (no newline). */
void nur_print_hex(const uint8_t *data, size_t len);

/* Print one inventoried tag on a line: antenna, RSSI, EPC and any data read with it. */
void nur_print_tag(const struct NUR_IDBUFFER_ENTRY *tag);

/* Print the counters of an inventory response (hApi->resp->inventory). */
void nur_print_inventory_summary(const struct NUR_CMD_INVENTORY_RESP *inv);

/* Pass the result of NurApiInventory/NurApiInventoryEx: prints the summary, then fetches and
   prints the tags one at a time (as 02_inventory shows step by step). NUR_ERROR_NO_TAG is not
   an error: tags that other antennas found are still printed. Returns NUR_SUCCESS or the API error code. */
int nur_print_inventory(struct NUR_API_HANDLE *hApi, int inventoryRc);

#endif
