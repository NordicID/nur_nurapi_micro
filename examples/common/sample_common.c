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

#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L /* nanosleep */
#endif

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif
#include "sample_common.h"
#include "transport.h"

/*
	The API works on caller-provided buffers; it never allocates. The TX buffer must hold the largest
	command sent and the RX buffer the largest response. NUR_MAX_SEND_SZ / NUR_MAX_RCV_SZ are the
	protocol maximums; an MCU can use smaller buffers if it never sends or receives that much
	(e.g. fetching tags one at a time instead of all at once).
*/
static uint8_t gRxBuffer[NUR_MAX_RCV_SZ];
static uint8_t gTxBuffer[NUR_MAX_SEND_SZ];
static struct NUR_API_HANDLE gApi;

static void print_usage(const char *prog, const char *usage)
{
	printf("Usage: %s %s\n\n", prog, usage);
	printf("Common options:\n"
	       "  --port <name>   Serial port: COM7 (Windows), /dev/ttyACM0 or /dev/ttyUSB0 (Linux).\n"
	       "                  Defaults to the NUR_PORT environment variable.\n"
	       "  --baud <rate>   Baud rate (default %d; ignored by USB-connected readers).\n"
	       "  --confirm       Allow operations that change tags or the module.\n"
	       "  --help          Show this help.\n",
	       NUR_SAMPLE_DEFAULT_BAUD);
}

/* An option given without a value is an error rather than silently ignored. */
static int missing_value(int argc, char **argv, const char *name)
{
	if (nur_arg_flag(argc, argv, name) && !nur_arg_value(argc, argv, name)) {
		fprintf(stderr, "Option %s needs a value\n", name);
		return 1;
	}
	return 0;
}

int nur_sample_parse(int argc, char **argv, const char *usage, struct nur_sample_opts *opts)
{
	unsigned long baud = NUR_SAMPLE_DEFAULT_BAUD;

	if (nur_arg_flag(argc, argv, "--help") || nur_arg_flag(argc, argv, "-h")) {
		print_usage(argv[0], usage);
		exit(EXIT_SUCCESS);
	}
	if (missing_value(argc, argv, "--port") || !nur_arg_uint(argc, argv, "--baud", 4000000UL, &baud))
		return 0;
	if (baud == 0) {
		fprintf(stderr, "Invalid --baud value 0\n");
		return 0;
	}

	opts->port = nur_arg_value(argc, argv, "--port");
	opts->baud = (uint32_t)baud;
	opts->confirm = nur_arg_flag(argc, argv, "--confirm");

	if (!opts->port)
		opts->port = getenv("NUR_PORT");
	if (!opts->port || !*opts->port) {
		fprintf(stderr, "No serial port given: use --port or set NUR_PORT.\n\n");
		print_usage(argv[0], usage);
		return 0;
	}
	return 1;
}

const char *nur_arg_value(int argc, char **argv, const char *name)
{
	int i;
	for (i = 1; i < argc - 1; i++) {
		if (strcmp(argv[i], name) == 0)
			return strncmp(argv[i + 1], "--", 2) == 0 ? NULL : argv[i + 1];
	}
	return NULL;
}

int nur_arg_flag(int argc, char **argv, const char *name)
{
	int i;
	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], name) == 0)
			return 1;
	}
	return 0;
}

int nur_arg_string(int argc, char **argv, const char *name, const char **value)
{
	if (missing_value(argc, argv, name))
		return 0;
	*value = nur_arg_value(argc, argv, name);
	return 1;
}

int nur_arg_uint(int argc, char **argv, const char *name, unsigned long max, unsigned long *value)
{
	const char *s = nur_arg_value(argc, argv, name);
	unsigned long v;
	char *end;

	if (missing_value(argc, argv, name))
		return 0;
	if (!s)
		return 1;
	errno = 0;
	v = strtoul(s, &end, 10);
	/* strtoul accepts "-1" (wrapping it) and saturates on overflow; reject both. */
	if (*s < '0' || *s > '9' || *end != '\0' || errno == ERANGE || v > max) {
		fprintf(stderr, "Invalid %s value '%s' (0-%lu)\n", name, s, max);
		return 0;
	}
	*value = v;
	return 1;
}

int nur_arg_bank(int argc, char **argv, const char *name, int *bank)
{
	static const char *names[] = { "passwd", "epc", "tid", "user" }; /* index = NUR_BANK_* */
	const char *s = nur_arg_value(argc, argv, name);
	int i;

	if (missing_value(argc, argv, name))
		return 0;
	if (!s)
		return 1;
	for (i = 0; i < 4; i++) {
		if (strcmp(s, names[i]) == 0) {
			*bank = i;
			return 1;
		}
	}
	fprintf(stderr, "Invalid %s value '%s' (passwd, epc, tid or user)\n", name, s);
	return 0;
}

int nur_arg_hex(int argc, char **argv, const char *name, uint8_t *out, size_t cap)
{
	const char *s = nur_arg_value(argc, argv, name);
	int len;

	if (missing_value(argc, argv, name))
		return -1;
	if (!s)
		return 0;
	len = nur_hex_to_bin(s, out, cap);
	if (len <= 0) {
		fprintf(stderr, "Invalid %s value '%s' (hex, 1-%lu bytes)\n", name, s, (unsigned long)cap);
		return -1;
	}
	return len;
}

int nur_arg_epc(int argc, char **argv, uint8_t epc[NUR_MAX_EPC_LENGTH])
{
	int len = nur_arg_hex(argc, argv, "--epc", epc, NUR_MAX_EPC_LENGTH);
	if (len == 0)
		fprintf(stderr, "--epc is required: tag operations must target one known tag\n");
	return len > 0 ? len : -1;
}

int nur_arg_password(int argc, char **argv, uint32_t *password)
{
	uint8_t b[4];
	int len = nur_arg_hex(argc, argv, "--password", b, sizeof(b));

	if (len < 0)
		return 0;
	if (len != 0 && len != 4) {
		fprintf(stderr, "--password must be 8 hex digits, e.g. 12345678\n");
		return 0;
	}
	/* Passwords are written most significant byte first, like they are stored in the tag. */
	*password = len ? ((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) | ((uint32_t)b[2] << 8) | b[3] : 0;
	return 1;
}

void nur_singulate_by_epc(uint8_t *flags, struct NUR_SINGULATIONBLOCK *sb, const uint8_t *epc, int epcLen)
{
	*flags |= RW_SBP;
	sb->bank = NUR_BANK_EPC;
	sb->address32 = 32;
	sb->maskbitlen = (uint16_t)(epcLen * 8);
	memcpy(sb->maskdata, epc, (size_t)epcLen);
}

struct NUR_API_HANDLE *nur_sample_connect(const struct nur_sample_opts *opts, int requireAppMode)
{
	struct NUR_API_HANDLE *hApi = &gApi;
	char mode = '?';
	int rc, attempt;

	/* One connection at a time: close any previous one before resetting the handle. */
	nur_transport_close(hApi);
	memset(hApi, 0, sizeof(*hApi));
	hApi->RxBuffer = gRxBuffer;
	hApi->RxBufferLen = sizeof(gRxBuffer);
	hApi->TxBuffer = gTxBuffer;
	hApi->TxBufferLen = sizeof(gTxBuffer);

	rc = nur_transport_open(hApi, opts->port, opts->baud);
	if (rc != NUR_SUCCESS)
		return NULL;

	/* The first exchange can fail if the module was still sending something (e.g. unsolicited
	   events) when the port was opened; the API resynchronises on the next packet. */
	for (attempt = 0; attempt < 3; attempt++) {
		rc = NurApiPing(hApi);
		if (rc == NUR_SUCCESS)
			break;
	}
	if (rc != NUR_SUCCESS) {
		nur_print_error("Ping", rc);
		fprintf(stderr, "Is %s a NUR reader, and is the baud rate right?\n", opts->port);
		nur_sample_disconnect(hApi);
		return NULL;
	}

	/* 'A' = application firmware, 'B' = bootloader. */
	rc = NurApiGetMode(hApi, &mode);
	if (rc != NUR_SUCCESS) {
		nur_print_error("NurApiGetMode", rc);
		nur_sample_disconnect(hApi);
		return NULL;
	}
	if (requireAppMode && mode != 'A') {
		fprintf(stderr, "Module is in mode '%c', not application mode 'A'.\n"
		                "Power-cycle it or use example_fw_update to restore the application firmware.\n", mode);
		nur_sample_disconnect(hApi);
		return NULL;
	}
	return hApi;
}

void nur_sample_disconnect(struct NUR_API_HANDLE *hApi)
{
	if (hApi)
		nur_transport_close(hApi);
}

void nur_sleep_ms(unsigned ms)
{
#ifdef _WIN32
	Sleep(ms);
#else
	struct timespec ts;
	ts.tv_sec = ms / 1000;
	ts.tv_nsec = (long)(ms % 1000) * 1000000L;
	while (nanosleep(&ts, &ts) != 0 && errno == EINTR) {}
#endif
}

int nur_print_error(const char *what, int rc)
{
	if (rc != NUR_SUCCESS)
		fprintf(stderr, "%s failed: %s (%d)\n", what, NurApiGetErrorMessage(rc), rc);
	return rc;
}

static int hex_value(char c)
{
	if (c >= '0' && c <= '9') return c - '0';
	if (c >= 'a' && c <= 'f') return c - 'a' + 10;
	if (c >= 'A' && c <= 'F') return c - 'A' + 10;
	return -1;
}

int nur_hex_to_bin(const char *hex, uint8_t *out, size_t cap)
{
	size_t len = strlen(hex), i;

	if (len % 2 != 0 || len / 2 > cap)
		return -1;
	for (i = 0; i < len / 2; i++) {
		int hi = hex_value(hex[2 * i]);
		int lo = hex_value(hex[2 * i + 1]);
		if (hi < 0 || lo < 0)
			return -1;
		out[i] = (uint8_t)((hi << 4) | lo);
	}
	return (int)(len / 2);
}

void nur_print_hex(const uint8_t *data, size_t len)
{
	size_t i;
	for (i = 0; i < len; i++)
		printf("%02X", data[i]);
}

void nur_print_tag(const struct NUR_IDBUFFER_ENTRY *tag)
{
	/* epcData holds the EPC followed by dataLen bytes of data read during inventory (if any). */
	printf("ant %u  rssi %4d dBm (%3u%%)  EPC ", tag->antennaId + 1u, tag->rssi, tag->scaledRssi);
	nur_print_hex(tag->epcData, tag->epcLen);
	if (tag->dataLen > 0) {
		printf("  data ");
		nur_print_hex(tag->epcData + tag->epcLen, tag->dataLen);
	}
	printf("\n");
}

static int print_tag_cb(struct NUR_API_HANDLE *hApi, struct NUR_IDBUFFER_ENTRY *tag)
{
	(void)hApi;
	nur_print_tag(tag);
	return NUR_SUCCESS;
}

void nur_print_inventory_summary(const struct NUR_CMD_INVENTORY_RESP *inv)
{
	printf("Inventory: %u tags found, %u in module memory, %u rounds, Q %u\n",
	       inv->numTagsFound, inv->numTagsMem, inv->roundsDone, inv->Q);
}

int nur_print_inventory(struct NUR_API_HANDLE *hApi, int inventoryRc)
{
	int tagCount = 0, n, rc = NUR_SUCCESS;

	/* With several antennas, NUR_ERROR_NO_TAG can mean that only the last one saw nothing. */
	if (inventoryRc != NUR_ERROR_NO_TAG && nur_print_error("Inventory", inventoryRc) != NUR_SUCCESS)
		return inventoryRc;

	/* hApi->resp is overwritten by the fetches, so take the count out first. */
	if (hApi->respLen >= sizeof(hApi->resp->inventory))
		tagCount = hApi->resp->inventory.numTagsMem;
	if (tagCount == 0) {
		printf("No tags found\n");
		return NUR_SUCCESS;
	}
	nur_print_inventory_summary(&hApi->resp->inventory);
	for (n = 0; n < tagCount && rc == NUR_SUCCESS; n++)
		rc = nur_print_error("NurApiFetchTagAt", NurApiFetchTagAt(hApi, 1, n, print_tag_cb));
	return rc;
}
