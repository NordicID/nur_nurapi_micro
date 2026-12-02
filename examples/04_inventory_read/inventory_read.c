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
 * 04_inventory_read - Read tag memory (e.g. TID) together with the EPC in one inventory
 *
 * Shows:   "Inventory + read": while inventorying, the module also reads a block of memory from
 *          every tag, so you get e.g. EPC + TID per tag without a separate read per tag.
 *          The setting is module state, so the sample saves it first and restores it at the end.
 * API:     NurApiGetInventoryReadConfig, NurApiSetInventoryReadConfig, NurApiInventory,
 *          NurApiFetchTagAt
 * Memory:  Each tag entry grows by the words read (2 bytes per word); the data follows the
 *          EPC in NUR_IDBUFFER_ENTRY.epcData (dataLen bytes).
 * Usage:   example_inventory_read --port COM7 [--bank tid|user] [--address 0] [--words 4]
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sample_common.h"

static const char *usage = "--port <port> [--bank tid|user] [--address <word>] [--words <n>]\n\n"
	"Inventories tags and reads <n> words (default 4) from <bank> (default tid) at word\n"
	"<address> (default 0) of every tag in the same operation.";

static int parse_uint(const char *s, unsigned long max, unsigned long *out)
{
	char *end;
	if (!s || !*s)
		return 0;
	*out = strtoul(s, &end, 10);
	return *end == '\0' && *out <= max;
}

int main(int argc, char **argv)
{
	struct nur_sample_opts opts;
	struct NUR_API_HANDLE *hApi;
	struct NUR_CMD_IRCONFIG_PARAMS saved, ir;
	const char *bank = nur_arg_value(argc, argv, "--bank");
	const char *address = nur_arg_value(argc, argv, "--address");
	const char *words = nur_arg_value(argc, argv, "--words");
	unsigned long wAddress = 0, wLength = 4;
	int rc;

	if (!nur_sample_parse(argc, argv, usage, &opts))
		return EXIT_FAILURE;
	if ((bank && strcmp(bank, "tid") != 0 && strcmp(bank, "user") != 0) ||
	    (address && !parse_uint(address, 0xFFFFFFFFUL, &wAddress)) ||
	    (words && (!parse_uint(words, 32, &wLength) || wLength == 0))) {
		fprintf(stderr, "Invalid --bank, --address or --words (1-32)\n");
		return EXIT_FAILURE;
	}

	hApi = nur_sample_connect(&opts, 1);
	if (!hApi)
		return EXIT_FAILURE;

	/* Save the module's current setting so it can be put back. */
	rc = NurApiGetInventoryReadConfig(hApi);
	if (nur_print_error("NurApiGetInventoryReadConfig", rc) != NUR_SUCCESS)
		goto done;
	saved = hApi->resp->irconfig;

	memset(&ir, 0, sizeof(ir));
	ir.active = 1;
	ir.type = 0;    /* 0 = EPC + data; 1 = data only, returned in place of the EPC */
	ir.bank = (bank && strcmp(bank, "user") == 0) ? NUR_BANK_USER : NUR_BANK_TID;
	ir.wAddress = (uint32_t)wAddress;
	ir.wLength = (uint8_t)wLength;
	rc = NurApiSetInventoryReadConfig(hApi, &ir);
	if (nur_print_error("NurApiSetInventoryReadConfig", rc) != NUR_SUCCESS)
		goto done;

	printf("Reading %lu words from %s word address %lu during inventory\n",
	       wLength, ir.bank == NUR_BANK_USER ? "USER" : "TID", wAddress);

	rc = NurApiClearTags(hApi);
	if (nur_print_error("NurApiClearTags", rc) == NUR_SUCCESS) {
		/* Tags whose read fails (e.g. the bank is shorter than requested) are not reported. */
		rc = NurApiInventory(hApi, NULL);
		if (rc == NUR_ERROR_NO_TAG) {
			printf("No tags found\n");
			rc = NUR_SUCCESS;
		} else if (nur_print_error("NurApiInventory", rc) == NUR_SUCCESS) {
			rc = nur_print_inventory(hApi);
		}
	}

	/* Always restore, also after an error above, so other applications get the setting they expect. */
	nur_print_error("Restoring inventory read config", NurApiSetInventoryReadConfig(hApi, &saved));

done:
	nur_sample_disconnect(hApi);
	return rc == NUR_SUCCESS ? EXIT_SUCCESS : EXIT_FAILURE;
}
