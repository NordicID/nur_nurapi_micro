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
 * 07_events - Unsolicited notifications from the module
 *
 * Shows:   Besides answering commands, the module can send notifications on its own: frequency
 *          hops, antenna auto-tune results, boot, debug messages... The API delivers them to
 *          hApi->UnsolEventHandler, both while a command is waiting for its response and from
 *          NurApiWaitEvent when the application is idle. Hop events are enabled with an opFlags
 *          bit in the module setup; the sample restores the original flags at the end.
 * API:     UnsolEventHandler, NurApiWaitEvent, NurApiGetModuleSetup, NurApiSetModuleSetup
 * Memory:  The handler runs inside the API call that received the packet; the event data in
 *          hApi->resp is only valid during the handler.
 * Usage:   example_events --port COM7 [--rounds 5] [--tune-events]
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sample_common.h"

static const char *usage = "--port <port> [--rounds <n>] [--tune-events]\n\n"
	"Enables frequency hop events, runs <n> inventories (default 5) and prints the events.\n"
	"  --tune-events  Also enable auto-tune events (needs AutoTune on, see 08_module_setup).";

static int gEventCount;

/* Called by the API for every unsolicited packet. hApi->resp->cmd tells the type. */
static void on_event(struct NUR_API_HANDLE *hApi)
{
	gEventCount++;
	switch (hApi->resp->cmd) {
	case NUR_NOTIFY_HOPEVENT:
		printf("  hop: channel %u, %.3f MHz\n", hApi->resp->hopeventdata.freqIdx,
		       hApi->resp->hopeventdata.freqKhz / 1000.0);
		break;
	case NUR_NOTIFY_AUTOTUNE:
		printf("  auto-tune: antenna %u, reflected power %.1f dBm\n", hApi->resp->tuneeventdata.antenna + 1u,
		       hApi->resp->tuneeventdata.reflPower_dBm / 1000.0);
		break;
	case NUR_NOTIFY_BOOT:
		printf("  module booted\n");
		break;
	case NUR_NOTIFY_DIAG:
		/* Periodic diagnostics report, if enabled with NurApiDiagSetConfig. */
		printf("  diagnostics report (%lu bytes)\n", (unsigned long)hApi->respLen);
		break;
	case NUR_NOTIFY_DEBUGMSG:
		printf("  debug: %.*s\n", (int)hApi->respLen, (const char *)hApi->resp->rawdata);
		break;
	default:
		printf("  notification 0x%02X (%lu bytes)\n", hApi->resp->cmd, (unsigned long)hApi->respLen);
		break;
	}
}

int main(int argc, char **argv)
{
	struct nur_sample_opts opts;
	struct NUR_API_HANDLE *hApi;
	struct NUR_CMD_LOADSETUP_PARAMS setup;
	unsigned long rounds = 5, i;
	uint32_t savedOpFlags;
	int rc, restoreRc;

	if (!nur_sample_parse(argc, argv, usage, &opts) ||
	    !nur_arg_uint(argc, argv, "--rounds", 1000, &rounds))
		return EXIT_FAILURE;

	hApi = nur_sample_connect(&opts, 1);
	if (!hApi)
		return EXIT_FAILURE;
	hApi->UnsolEventHandler = on_event;

	/* Read only the opFlags field: the flags argument selects which setup fields are transferred. */
	rc = NurApiGetModuleSetup(hApi, NUR_SETUP_OPFLAGS);
	if (nur_print_error("NurApiGetModuleSetup", rc) != NUR_SUCCESS)
		goto done;
	savedOpFlags = hApi->resp->loadsetup.opFlags;

	memset(&setup, 0, sizeof(setup));
	setup.flags = NUR_SETUP_OPFLAGS; /* only this field is written */
	setup.opFlags = savedOpFlags | NUR_OPFLAGS_EN_HOPEVENTS;
	if (nur_arg_flag(argc, argv, "--tune-events"))
		setup.opFlags |= NUR_OPFLAGS_EN_TUNEEVENTS;
	rc = NurApiSetModuleSetup(hApi, &setup);
	if (nur_print_error("NurApiSetModuleSetup", rc) != NUR_SUCCESS)
		goto done;

	/* Events arrive while each inventory runs; the handler prints them. */
	for (i = 0; i < rounds && rc == NUR_SUCCESS; i++) {
		int invRc = NurApiInventory(hApi, NULL);
		printf("Inventory %lu: %s\n", i + 1, invRc == NUR_SUCCESS || invRc == NUR_ERROR_NO_TAG ? "done" : "failed");
		if (invRc != NUR_SUCCESS && invRc != NUR_ERROR_NO_TAG)
			rc = nur_print_error("NurApiInventory", invRc);
	}

	/* When idle, NurApiWaitEvent waits for notifications; it returns NUR_ERROR_TR_TIMEOUT when
	   none arrive in time. An MCU main loop would call it (or poll the UART) between tasks. */
	printf("Waiting 500 ms for further events...\n");
	for (i = 0; i < 100; i++) { /* bounded: a chatty module could otherwise keep this going */
		int waitRc = NurApiWaitEvent(hApi, 500);
		if (waitRc == NUR_ERROR_TR_TIMEOUT)
			break;
		if (waitRc != NUR_SUCCESS) {
			rc = nur_print_error("NurApiWaitEvent", waitRc);
			break;
		}
	}

	printf("%d events received\n", gEventCount);

	/* Restore the original flags, also after an inventory error. */
	setup.opFlags = savedOpFlags;
	restoreRc = nur_print_error("Restoring opFlags", NurApiSetModuleSetup(hApi, &setup));
	if (rc == NUR_SUCCESS)
		rc = restoreRc;

done:
	nur_sample_disconnect(hApi);
	return rc == NUR_SUCCESS ? EXIT_SUCCESS : EXIT_FAILURE;
}
