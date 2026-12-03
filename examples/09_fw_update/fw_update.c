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
 * 09_fw_update - Update the module's application firmware
 *
 * Shows:   The module runs either its application firmware (mode 'A', all RFID functions) or
 *          its bootloader (mode 'B', firmware programming). NurApiEnterBoot switches between
 *          the two by restarting the module. The application image is programmed page by page
 *          from the bootloader, then the module is switched back to the application.
 * API:     NurApiGetMode, NurApiEnterBoot, NurApiProgramApp, NurApiGetVersions
 * Notes:   - A USB-connected module re-enumerates when it restarts: the serial port disappears
 *            and comes back, so the sample closes it and reopens it (on a plain UART the port
 *            stays open; just wait for the restart).
 *          - If programming is interrupted, the module stays in the bootloader; run the sample
 *            again to finish. Use only firmware images made for your module.
 * Memory:  The whole image is loaded into RAM here. On an MCU you would feed it from flash or
 *          storage; NurApiProgramApp only needs a pointer to the image.
 * Usage:   example_fw_update --port COM7 --file app.bin --confirm
 *          example_fw_update --port COM7 --mode B      (switch mode only: A or B)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sample_common.h"
#include "transport.h"

static const char *usage = "--port <port> (--file <image> --confirm | --mode A|B)\n\n"
	"  --file <image>  Program the application firmware image (requires --confirm).\n"
	"  --mode A|B      Only switch to application (A) or bootloader (B) mode.";

/* After a restart, reopen the port until the module answers in the `target` mode. Waiting for
   the target (not just any answer) matters on a plain UART, where the module may still answer
   from the old firmware for a moment. Gives up after roughly 15 s.
   The port is closed whenever it is not being used: over USB the module re-enumerates, and on
   Linux a device that reappears while its old /dev/ttyACM* is still open gets a new name
   (ttyACM0 -> ttyACM1), so reopening the old name would never succeed. */
static int reconnect(struct NUR_API_HANDLE *hApi, const struct nur_sample_opts *opts, char target, char *mode)
{
	int budgetMs = 15000;

	nur_transport_close(hApi);
	while (budgetMs > 0) {
		nur_sleep_ms(500);
		budgetMs -= 500;
		if (nur_transport_open(hApi, opts->port, opts->baud) != NUR_SUCCESS)
			continue;
		/* NurApiGetMode waits up to its 3 s timeout when the module does not answer yet. */
		if (NurApiGetMode(hApi, mode) == NUR_SUCCESS) {
			if (*mode == target)
				return NUR_SUCCESS;
		} else {
			budgetMs -= 3000;
		}
		nur_transport_close(hApi);
	}
	return NUR_ERROR_TR_NOT_CONNECTED;
}

/* Switch to `target` mode ('A' or 'B') if the module is not already in it. */
static int switch_mode(struct NUR_API_HANDLE *hApi, const struct nur_sample_opts *opts, char target)
{
	char mode = '?';
	int rc = NurApiGetMode(hApi, &mode);

	if (rc != NUR_SUCCESS || mode == target)
		return rc;
	printf("Switching from mode '%c' to '%c'; waiting for the module to restart\n"
	       "(over USB the port disappears for a moment, so a few 'Opening' errors are expected)...\n",
	       mode, target);
	fflush(stdout);
	/* The module restarts right after answering; the restart itself is what changes the mode. */
	rc = NurApiEnterBoot(hApi);
	if (nur_print_error("NurApiEnterBoot", rc) != NUR_SUCCESS)
		return rc;
	rc = reconnect(hApi, opts, target, &mode);
	if (rc != NUR_SUCCESS)
		fprintf(stderr, "Module did not come back in mode '%c' (last seen '%c')\n", target, mode);
	return rc;
}

/* Called by NurApiProgramApp once with curPage -1, then with curPage = pages done before each
   page is written, and finally with curPage == totalPages (or with error set on failure). */
static int on_progress(struct NUR_API_HANDLE *hApi, struct NUR_PRGPROGRESS_DATA *prg)
{
	(void)hApi;
	if (prg->error != NUR_SUCCESS)
		printf("\nProgramming failed: %d\n", prg->error);
	else if (prg->curPage >= 0)
		printf("\rProgrammed %d / %d pages", prg->curPage, prg->totalPages);
	fflush(stdout);
	return 0; /* non-zero would abort programming */
}

static uint8_t *load_file(const char *path, uint32_t *len)
{
	FILE *fp = fopen(path, "rb");
	uint8_t *buf = NULL;
	long size;

	if (!fp) {
		perror(path);
		return NULL;
	}
	if (fseek(fp, 0, SEEK_END) == 0 && (size = ftell(fp)) > 0 && fseek(fp, 0, SEEK_SET) == 0) {
		buf = (uint8_t *)malloc((size_t)size);
		if (buf && fread(buf, 1, (size_t)size, fp) == (size_t)size) {
			*len = (uint32_t)size;
		} else {
			free(buf);
			buf = NULL;
		}
	}
	if (!buf)
		fprintf(stderr, "Reading %s failed\n", path);
	fclose(fp);
	return buf;
}

int main(int argc, char **argv)
{
	struct nur_sample_opts opts;
	struct NUR_API_HANDLE *hApi;
	const char *file, *mode;
	uint8_t *image = NULL;
	uint32_t imageLen = 0;
	int rc;

	if (!nur_sample_parse(argc, argv, usage, &opts) ||
	    !nur_arg_string(argc, argv, "--file", &file) || !nur_arg_string(argc, argv, "--mode", &mode))
		return EXIT_FAILURE;
	if ((file != NULL) == (mode != NULL) || (mode && strcmp(mode, "A") != 0 && strcmp(mode, "B") != 0)) {
		fprintf(stderr, "Give either --file <image> or --mode A|B (see --help)\n");
		return EXIT_FAILURE;
	}
	if (file && !opts.confirm) {
		fprintf(stderr, "Programming replaces the module firmware. Add --confirm to proceed.\n");
		return EXIT_FAILURE;
	}
	if (file && !(image = load_file(file, &imageLen)))
		return EXIT_FAILURE;

	hApi = nur_sample_connect(&opts, 0); /* the module may already be in the bootloader */
	if (!hApi) {
		free(image);
		return EXIT_FAILURE;
	}

	if (mode) {
		rc = switch_mode(hApi, &opts, mode[0]);
	} else {
		rc = switch_mode(hApi, &opts, 'B');
		if (rc == NUR_SUCCESS) {
			printf("Programming %lu bytes\n", (unsigned long)imageLen);
			rc = NurApiProgramApp(hApi, on_progress, image, imageLen);
			printf("\n");
			nur_print_error("NurApiProgramApp", rc);
		}
		if (rc == NUR_SUCCESS)
			rc = switch_mode(hApi, &opts, 'A');
	}

	if (rc == NUR_SUCCESS && NurApiGetVersions(hApi) == NUR_SUCCESS) {
		struct NUR_CMD_VERSION_RESP *v = &hApi->resp->versions;
		printf("Now in mode '%c', firmware %u.%u-%c\n", v->mode, v->vMajor, v->vMinor, v->vBuild);
	}

	free(image);
	nur_sample_disconnect(hApi);
	return rc == NUR_SUCCESS ? EXIT_SUCCESS : EXIT_FAILURE;
}
