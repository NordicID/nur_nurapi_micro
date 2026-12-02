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
 * 08_module_setup - Read and change the module setup; tune the antenna
 *
 * Shows:   The module setup holds the radio and inventory settings (TX power, antennas, link
 *          frequency, Q/session/rounds, auto-tune...). NurApiGetModuleSetup/SetModuleSetup take
 *          a flags bitmask (NUR_SETUP_*) that selects which fields are transferred, so a change
 *          touches only the fields you name. Changes last until the module powers off; call
 *          NurApiStoreCurrentSetup to make them permanent (this sample never does).
 * API:     NurApiGetModuleSetup, NurApiSetModuleSetup, NurApiGetDeviceCaps, NurApiTuneAntenna
 * Memory:  NUR_CMD_LOADSETUP_PARAMS is ~100 bytes, but only the fields named in flags go over
 *          the wire, so asking for just what you need keeps commands and responses short.
 * Usage:   example_module_setup --port COM7                              (show setup)
 *          example_module_setup --port COM7 --tx-level 5 --antenna-mask 1 --autotune on
 *          example_module_setup tune --port COM7 --antenna 1 [--save --confirm]
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sample_common.h"

static const char *usage = "[tune] --port <port> [options]\n\n"
	"Without options, prints the current setup. Changes are not stored permanently.\n"
	"  --tx-level <n>       TX power level: 0 = maximum, each step lowers it (see the dBm list).\n"
	"  --antenna-mask <hex> Enabled antennas, bit 0 = antenna 1 (e.g. 3 = antennas 1 and 2).\n"
	"  --autotune on|off    Re-tune the antenna automatically when reflected power gets worse\n"
	"                       than --threshold <dBm> (default -10).\n"
	"  tune --antenna <n>   Tune antenna <n> (1 = first) now; takes up to 25 s.\n"
	"       --save          Store the tuning result in the module permanently (needs --confirm).";

static void print_setup(struct NUR_API_HANDLE *hApi)
{
	struct NUR_CMD_LOADSETUP_PARAMS *s;
	int32_t maxTxdBm = 0, txAttnStep = 0;
	int haveCaps = NurApiGetDeviceCaps(hApi) == NUR_SUCCESS;

	if (haveCaps) {
		maxTxdBm = hApi->resp->devcaps.maxTxdBm;
		txAttnStep = hApi->resp->devcaps.txAttnStep;
	}
	if (nur_print_error("NurApiGetModuleSetup", NurApiGetModuleSetup(hApi,
	        NUR_SETUP_TXLEVEL | NUR_SETUP_LINKFREQ | NUR_SETUP_RXDEC | NUR_SETUP_REGION |
	        NUR_SETUP_INVQ | NUR_SETUP_INVSESSION | NUR_SETUP_INVROUNDS |
	        NUR_SETUP_ANTMASKEX | NUR_SETUP_AUTOTUNE)) != NUR_SUCCESS)
		return;

	s = &hApi->resp->loadsetup;
	if (haveCaps)
		printf("TX level:        %u (%ld dBm)\n", s->txLevel, (long)(maxTxdBm - (int32_t)s->txLevel * txAttnStep));
	else
		printf("TX level:        %u\n", s->txLevel);
	printf("Link frequency:  %lu Hz\n", (unsigned long)s->linkFreq);
	printf("RX decoding:     %s\n", s->rxDecoding == 0 ? "FM0" : s->rxDecoding == 1 ? "Miller-2" :
	                                s->rxDecoding == 2 ? "Miller-4" : "Miller-8");
	printf("Region ID:       %u\n", s->regionId);
	printf("Inventory:       Q %u (0 = automatic), session %u, rounds %u (0 = automatic)\n",
	       s->inventoryQ, s->inventorySession, s->inventoryRounds);
	printf("Antenna mask:    0x%08lx\n", (unsigned long)s->antennaMaskEx);
	printf("AutoTune:        %s, threshold %d dBm\n",
	       (s->autotune.mode & AUTOTUNE_MODE_ENABLE) ? "on" : "off", s->autotune.threshold_dBm);
}

static int do_tune(struct NUR_API_HANDLE *hApi, unsigned long antenna, int save)
{
	int dBm[NR_TUNEBANDS], i, rc;

	/* wideTune searches the whole tuning range (slower, better result). The result is applied
	   at once; with save it is also written to the module's flash. */
	printf("Tuning antenna %lu (may take up to 25 s)...\n", antenna);
	rc = NurApiTuneAntenna(hApi, (int)antenna - 1, 1, save, dBm);
	if (nur_print_error("NurApiTuneAntenna", rc) == NUR_SUCCESS) {
		/* Reflected power per frequency band in dBm * 1000: lower is better. */
		for (i = 0; i < NR_TUNEBANDS; i++)
			printf("  band %d: %.2f dBm\n", i, dBm[i] / 1000.0);
	}
	return rc;
}

int main(int argc, char **argv)
{
	struct nur_sample_opts opts;
	struct NUR_API_HANDLE *hApi;
	struct NUR_CMD_LOADSETUP_PARAMS setup;
	const char *maskArg, *autotune, *threshold;
	unsigned long txLevel = 0, antenna = 1, antennaMask = 0;
	long thresholdDbm = -10;
	int isTune = argc > 1 && strcmp(argv[1], "tune") == 0;
	int rc = NUR_SUCCESS;
	char *end = NULL;

	if (!nur_sample_parse(argc, argv, usage, &opts) ||
	    !nur_arg_uint(argc, argv, "--tx-level", 255, &txLevel) ||
	    !nur_arg_uint(argc, argv, "--antenna", 32, &antenna) ||
	    !nur_arg_string(argc, argv, "--antenna-mask", &maskArg) ||
	    !nur_arg_string(argc, argv, "--autotune", &autotune) ||
	    !nur_arg_string(argc, argv, "--threshold", &threshold))
		return EXIT_FAILURE;
	if (maskArg) {
		antennaMask = strtoul(maskArg, &end, 16);
		if (!isxdigit((unsigned char)*maskArg) || *end != '\0' || antennaMask == 0 || antennaMask > 0xFFFFFFFFUL) {
			fprintf(stderr, "--antenna-mask must be a non-zero hex bitmask, e.g. 1\n");
			return EXIT_FAILURE;
		}
	}
	if (threshold) {
		thresholdDbm = strtol(threshold, &end, 10);
		if (*threshold == '\0' || *end != '\0' || thresholdDbm < -127 || thresholdDbm > 0) {
			fprintf(stderr, "--threshold must be -127..0 dBm\n");
			return EXIT_FAILURE;
		}
	}
	if ((autotune && strcmp(autotune, "on") != 0 && strcmp(autotune, "off") != 0) || (isTune && antenna == 0)) {
		fprintf(stderr, "Invalid --autotune (on|off) or --antenna (1-32)\n");
		return EXIT_FAILURE;
	}
	if (isTune && nur_arg_flag(argc, argv, "--save") && !opts.confirm) {
		fprintf(stderr, "--save stores the tuning result in the module PERMANENTLY. Add --confirm to proceed.\n");
		return EXIT_FAILURE;
	}

	hApi = nur_sample_connect(&opts, 1);
	if (!hApi)
		return EXIT_FAILURE;

	if (isTune) {
		rc = do_tune(hApi, antenna, nur_arg_flag(argc, argv, "--save"));
		goto done;
	}

	/* Collect the requested changes; setup.flags names the fields to write. */
	memset(&setup, 0, sizeof(setup));
	if (nur_arg_value(argc, argv, "--tx-level")) {
		setup.flags |= NUR_SETUP_TXLEVEL;
		setup.txLevel = (uint8_t)txLevel;
	}
	if (maskArg) {
		setup.flags |= NUR_SETUP_ANTMASKEX;
		setup.antennaMaskEx = (uint32_t)antennaMask;
	}
	if (autotune) {
		setup.flags |= NUR_SETUP_AUTOTUNE;
		setup.autotune.mode = strcmp(autotune, "on") == 0 ? AUTOTUNE_MODE_ENABLE | AUTOTUNE_MODE_THRESHOLD_ENABLE : 0;
		setup.autotune.threshold_dBm = (int8_t)thresholdDbm;
	}
	if (setup.flags) {
		/* Out-of-range values (e.g. a TX level the module does not have) are rejected with
		   NUR_ERROR_INVALID_PARAMETER; AutoTune needs firmware support. */
		rc = NurApiSetModuleSetup(hApi, &setup);
		if (nur_print_error("NurApiSetModuleSetup", rc) != NUR_SUCCESS)
			goto done;
		printf("Setup changed (until power-off).\n\n");
	}
	print_setup(hApi);

done:
	nur_sample_disconnect(hApi);
	return rc == NUR_SUCCESS ? EXIT_SUCCESS : EXIT_FAILURE;
}
