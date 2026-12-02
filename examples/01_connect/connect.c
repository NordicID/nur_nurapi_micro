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
 * 01_connect - Connect to a reader and identify it
 *
 * Shows:   Setting up the API handle and transport, checking the link with a ping, and reading
 *          the firmware versions, reader information and device capabilities.
 * API:     NurApiPing, NurApiGetVersions, NurApiGetReaderInfo, NurApiGetDeviceCaps
 * Memory:  Every response is decoded into the RX buffer and exposed through hApi->resp,
 *          a union of all response types. It is only valid until the next API call, so copy
 *          out anything you need to keep.
 * Usage:   example_connect --port COM7
 */

#include <stdio.h>
#include <stdlib.h>
#include "sample_common.h"

static const char *usage = "--port <port>\n\n"
	"Connects to the reader and prints its versions, information and capabilities.";

static void print_versions(struct NUR_API_HANDLE *hApi)
{
	struct NUR_CMD_VERSION_RESP *v;

	if (nur_print_error("NurApiGetVersions", NurApiGetVersions(hApi)) != NUR_SUCCESS)
		return;

	/* "primary" is the firmware that is running now ('A' = application, 'B' = bootloader);
	   "secondary" is the other one stored in the module. */
	v = &hApi->resp->versions;
	printf("Mode:                 '%c'\n", v->mode);
	printf("Running firmware:     %u.%u-%c\n", v->vMajor, v->vMinor, v->vBuild);
	printf("Other firmware:       %u.%u-%c\n", v->otherMajor, v->otherMinor, v->otherBuild);
}

static void print_reader_info(struct NUR_API_HANDLE *hApi)
{
	struct NUR_CMD_READERINFO_RESP *ri;

	if (nur_print_error("NurApiGetReaderInfo", NurApiGetReaderInfo(hApi)) != NUR_SUCCESS)
		return;

	/* Strings in responses are length-prefixed, not NUL-terminated. */
	ri = &hApi->resp->readerinfo;
	printf("Name:                 %.*s\n", ri->nameLen, ri->name);
	printf("Serial:               %.*s\n", ri->serialLen, ri->serial);
	printf("FCC ID:               %.*s\n", ri->fccIdLen, ri->fccId);
	printf("HW version:           %.*s\n", ri->hwVersionLen, ri->hwVersion);
	printf("Antennas:             %u\n", ri->numAntennas);
	printf("Regions:              %u\n", ri->numRegions);
	printf("GPIOs:                %u\n", ri->numGpio);
}

static void print_device_caps(struct NUR_API_HANDLE *hApi)
{
	struct NUR_CMD_DEVCAPS_RESP *dc;
	int32_t minTxdBm;

	if (nur_print_error("NurApiGetDeviceCaps", NurApiGetDeviceCaps(hApi)) != NUR_SUCCESS)
		return;

	/* TX power is set as an attenuation level: 0 = maximum power, each step lowers it by
	   txAttnStep dBm. Use these values to convert levels to dBm (see 08_module_setup). */
	dc = &hApi->resp->devcaps;
	minTxdBm = dc->txSteps ? dc->maxTxdBm - (int32_t)(dc->txSteps - 1) * dc->txAttnStep : dc->maxTxdBm;
	printf("TX power:             %ld..%ld dBm (max %u mW), %u levels of %ld dB\n",
	       (long)minTxdBm, (long)dc->maxTxdBm, dc->maxTxmW, dc->txSteps, (long)dc->txAttnStep);
	printf("Tag buffer:           %u x 96-bit EPC\n", dc->szTagBuffer);
	printf("Max antennas:         %u\n", dc->curCfgMaxAnt);
	printf("Feature flags:        0x%08lx 0x%08lx\n", (unsigned long)dc->flagSet1, (unsigned long)dc->flagSet2);
}

int main(int argc, char **argv)
{
	struct nur_sample_opts opts;
	struct NUR_API_HANDLE *hApi;

	if (!nur_sample_parse(argc, argv, usage, &opts))
		return EXIT_FAILURE;

	/* Opens the port, sets up the handle with static RX/TX buffers and pings the module.
	   See examples/common/sample_common.c for the details. */
	hApi = nur_sample_connect(&opts, 1);
	if (!hApi)
		return EXIT_FAILURE;

	printf("Connected to %s (NurMicroApi %s)\n\n", opts.port, NUR_MICRO_API_VERSION_STR);
	print_versions(hApi);
	print_reader_info(hApi);
	print_device_caps(hApi);

	nur_sample_disconnect(hApi);
	return EXIT_SUCCESS;
}
