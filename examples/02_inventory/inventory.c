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
 * 02_inventory - Basic inventory
 *
 * Shows:   Clearing the module's tag buffer, running a single inventory with the module's
 *          current settings and fetching the results.
 * API:     NurApiClearTags, NurApiInventory, NurApiFetchTagAt, NurApiFetchTags
 * Memory:  The module keeps the inventoried tags in its own buffer; the host fetches them.
 *          NurApiFetchTagAt fetches one tag per exchange, so the RX buffer only needs room
 *          for one tag. NurApiFetchTags (--all) fetches all of them in one response, which is
 *          faster but needs an RX buffer big enough for the whole tag list.
 * Usage:   example_inventory --port COM7 [--all]
 */

#include <stdio.h>
#include <stdlib.h>
#include "sample_common.h"

static const char *usage = "--port <port> [--all]\n\n"
	"Runs one inventory and prints the tags found.\n"
	"  --all   Fetch all tags in one response instead of one at a time.";

/* Called once per tag by the fetch functions. Return non-zero to stop fetching. */
static int on_tag(struct NUR_API_HANDLE *hApi, struct NUR_IDBUFFER_ENTRY *tag)
{
	(void)hApi;
	nur_print_tag(tag);
	return NUR_SUCCESS;
}

int main(int argc, char **argv)
{
	struct nur_sample_opts opts;
	struct NUR_API_HANDLE *hApi;
	int rc, n, tagCount = 0;
	int fetchAll = nur_arg_flag(argc, argv, "--all");

	if (!nur_sample_parse(argc, argv, usage, &opts))
		return EXIT_FAILURE;
	hApi = nur_sample_connect(&opts, 1);
	if (!hApi)
		return EXIT_FAILURE;

	/* The module accumulates tags across inventories until the buffer is cleared. */
	rc = NurApiClearTags(hApi);
	if (nur_print_error("NurApiClearTags", rc) != NUR_SUCCESS)
		goto done;

	/* NULL params: use Q, session and rounds from the module setup (see 08_module_setup).
	   NUR_ERROR_NO_TAG is not a failure here: the field is empty, or only the last of several
	   antennas saw nothing. The tag count in the response tells which. */
	rc = NurApiInventory(hApi, NULL);
	if (rc == NUR_ERROR_NO_TAG)
		rc = NUR_SUCCESS;
	if (nur_print_error("NurApiInventory", rc) != NUR_SUCCESS)
		goto done;

	/* hApi->resp is overwritten by the next call, so take the count out first. */
	if (hApi->respLen >= sizeof(hApi->resp->inventory))
		tagCount = hApi->resp->inventory.numTagsMem;
	if (tagCount == 0) {
		printf("No tags found\n");
		goto done;
	}
	nur_print_inventory_summary(&hApi->resp->inventory);

	if (fetchAll) {
		/* includeMeta: also fetch RSSI, antenna, frequency etc.
		   clearModuleTags: empty the module buffer after fetching. */
		rc = NurApiFetchTags(hApi, 1, 1, &tagCount, on_tag);
		nur_print_error("NurApiFetchTags", rc);
	} else {
		for (n = 0; n < tagCount && rc == NUR_SUCCESS; n++) {
			rc = NurApiFetchTagAt(hApi, 1, n, on_tag);
			nur_print_error("NurApiFetchTagAt", rc);
		}
	}

done:
	nur_sample_disconnect(hApi);
	return rc == NUR_SUCCESS ? EXIT_SUCCESS : EXIT_FAILURE;
}
