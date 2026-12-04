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
 * mcu_template - Minimal bare-metal use of NurMicroApi
 *
 * A board-independent starting point for a microcontroller: no OS, no heap, no printf.
 * It waits for the module to answer, then once a second runs an inventory and fetches the tags
 * one at a time, and in between handles unsolicited notifications.
 *
 * To port: implement the hal_* functions in nur_port.c, compile source/NurMicroApi.c,
 * nur_port.c and main.c with -DNUR_INCLUDE_CONFIG=nur_mcu_config.h and include paths for
 * source/ and this directory, and replace on_tag() with what your application does.
 *
 * The NUR module's UART default is 115200 8N1 (the baud rate can be changed in the module).
 *
 * Documentation: https://nordicid.github.io/nur_nurapi_micro/ (chapters Porting, and Memory and Buffers)
 */

#include "nur_port.h"

#define INVENTORY_INTERVAL_MS 1000u

static struct NUR_API_HANDLE gApi;

/* Last tag seen; an example of keeping what you need, since hApi->resp is reused by every call. */
static uint8_t gLastEpc[NUR_MAX_EPC_LENGTH];
static uint8_t gLastEpcLen;
static uint32_t gTagsSeen;

/* Called once per fetched tag. Return non-zero to stop fetching. */
static int on_tag(struct NUR_API_HANDLE *hApi, struct NUR_IDBUFFER_ENTRY *tag)
{
	uint8_t i;

	(void)hApi;
	/* Application logic goes here: e.g. compare the EPC against a list, drive a GPIO, queue it. */
	gLastEpcLen = tag->epcLen <= sizeof(gLastEpc) ? tag->epcLen : (uint8_t)sizeof(gLastEpc);
	for (i = 0; i < gLastEpcLen; i++)
		gLastEpc[i] = tag->epcData[i];
	gTagsSeen++;
	return NUR_SUCCESS;
}

/* Set by on_event when the module restarted; the main loop then redoes the runtime setup. */
static uint8_t gModuleRebooted;

/* Called for notifications the module sends on its own (boot, frequency hop, ...).
   It runs inside the API call that received the notification, which may still be in progress,
   so do not call any NurApi function here (it would overwrite the TX buffer and hApi->resp of
   that call): record what happened and act on it from the main loop. */
static void on_event(struct NUR_API_HANDLE *hApi)
{
	if (hApi->resp->cmd == NUR_NOTIFY_BOOT)
		gModuleRebooted = 1; /* e.g. after a brown-out: any runtime setup is gone */
}

/* Runtime setup that does not survive a module restart (e.g. settings changed with
   NurApiSetModuleSetup without storing them). Called at start-up and after NUR_NOTIFY_BOOT. */
static void configure_module(struct NUR_API_HANDLE *hApi)
{
	(void)hApi;
}

static void run_inventory(struct NUR_API_HANDLE *hApi)
{
	int rc, n, tagCount;

	if (NurApiClearTags(hApi) != NUR_SUCCESS)
		return;
	rc = NurApiInventory(hApi, 0); /* 0 = module setup's Q/session/rounds */
	/* NUR_ERROR_NO_TAG: nothing in the field, or only the last of several antennas saw nothing. */
	if (rc != NUR_SUCCESS && rc != NUR_ERROR_NO_TAG)
		return;
	if (hApi->respLen < sizeof(hApi->resp->inventory))
		return;

	/* Fetching one tag at a time keeps the RX buffer small; see nur_port.c. */
	tagCount = hApi->resp->inventory.numTagsMem;
	for (n = 0; n < tagCount; n++) {
		if (NurApiFetchTagAt(hApi, 1, n, on_tag) != NUR_SUCCESS)
			break;
	}
}

int main(void)
{
	struct NUR_API_HANDLE *hApi = &gApi;
	uint32_t lastInventory;

	/* Board init (clocks, UART, SysTick) goes here. */
	nur_port_init(hApi);
	hApi->UnsolEventHandler = on_event;

	/* The module needs a moment after power-up; ping until it answers. */
	while (NurApiPing(hApi) != NUR_SUCCESS) {
	}
	configure_module(hApi);

	lastInventory = hal_millis();
	for (;;) {
		if (gModuleRebooted) {
			gModuleRebooted = 0;
			configure_module(hApi);
		}
		/* Unsigned subtraction handles hal_millis() wrap-around. */
		if ((uint32_t)(hal_millis() - lastInventory) >= INVENTORY_INTERVAL_MS) {
			lastInventory = hal_millis();
			run_inventory(hApi);
		}
		/* Wait up to ~10 ms for a notification (on_event is called if one completes); this also
		   paces the loop. Best effort: a notification still arriving when the wait ends is
		   dropped, so do not rely on seeing every one. */
		NurApiWaitEvent(hApi, 10);
		/* Other application work here. */
	}
}
