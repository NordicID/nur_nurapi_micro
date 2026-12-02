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
 * 03_select - Inventory only the tags whose EPC starts with a given prefix
 *
 * Shows:   NurApiInventoryEx with a Gen2 Select filter, so non-matching tags never answer.
 *          Filtering in the air is faster and needs less memory than inventorying everything
 *          and discarding tags on the host.
 * API:     NurApiClearTags, NurApiInventoryEx, NurApiFetchTagAt
 * Memory:  Only matching tags end up in the module's tag buffer and in the RX buffer.
 * Usage:   example_select --port COM7 --epc-prefix E280
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sample_common.h"

static const char *usage = "--port <port> --epc-prefix <hex>\n\n"
	"Inventories only tags whose EPC starts with <hex> (e.g. 30 for SGTIN-96).";

int main(int argc, char **argv)
{
	struct nur_sample_opts opts;
	struct NUR_API_HANDLE *hApi;
	struct NUR_CMD_INVENTORYEX_PARAMS params;
	struct NUR_CMD_INVENTORYEX_FILTER *filter;
	const char *prefix = nur_arg_value(argc, argv, "--epc-prefix");
	uint8_t mask[31]; /* maskbitlen is 8 bits: at most 255 bits = 31 whole bytes */
	int maskLen, rc;

	if (!nur_sample_parse(argc, argv, usage, &opts))
		return EXIT_FAILURE;
	maskLen = prefix ? nur_hex_to_bin(prefix, mask, sizeof(mask)) : -1;
	if (maskLen <= 0) {
		fprintf(stderr, "--epc-prefix needs 1-%u bytes of hex, e.g. --epc-prefix E280\n", (unsigned)sizeof(mask));
		return EXIT_FAILURE;
	}

	hApi = nur_sample_connect(&opts, 1);
	if (!hApi)
		return EXIT_FAILURE;

	rc = NurApiClearTags(hApi);
	if (nur_print_error("NurApiClearTags", rc) != NUR_SUCCESS)
		goto done;

	/*
		A Gen2 Select command sets a flag in the tags that match a mask; the inventory that follows
		then only asks tags with that flag set to answer. Here the flag is SL ("selected"):
		  - the filter sets SL on matching tags and clears it on the others (action 0), and
		  - the inventory only queries tags with SL set (inventorySelState = SL).
	*/
	memset(&params, 0, sizeof(params));
	params.Q = 0;                               /* 0 = let the module adapt Q to the tag count */
	params.rounds = 0;                          /* 0 = module default */
	params.session = NUR_SESSION_S0;            /* S0 flags reset at once, so tags answer again next time */
	params.inventoryTarget = NUR_INVTARGET_A;   /* query tags whose session flag is A (all tags at rest) */
	params.inventorySelState = NUR_SELSTATE_SL; /* ...and only those with SL asserted */
	params.filterCount = 1;

	filter = &params.filters[0];
	filter->target = NUR_SESSION_SL;            /* the filter modifies the SL flag */
	filter->action = NUR_FACTION_0;             /* match -> assert SL, no match -> deassert SL */
	filter->bank = NUR_BANK_EPC;
	/* EPC bank layout: CRC-16 (bits 0-15), PC word (16-31), then the EPC from bit 32. */
	filter->address = 32;
	filter->maskbitlen = (uint8_t)(maskLen * 8);
	memcpy(filter->maskdata, mask, (size_t)maskLen);
	filter->truncate = 0;                       /* truncated replies are not supported */

	printf("Select EPC prefix %s\n", prefix);
	rc = NurApiInventoryEx(hApi, &params);
	if (rc == NUR_ERROR_NO_TAG) {
		printf("No matching tags found\n");
		rc = NUR_SUCCESS;
		goto done;
	}
	if (nur_print_error("NurApiInventoryEx", rc) != NUR_SUCCESS)
		goto done;

	rc = nur_print_inventory(hApi);

done:
	nur_sample_disconnect(hApi);
	return rc == NUR_SUCCESS ? EXIT_SUCCESS : EXIT_FAILURE;
}
