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
 * 05_tag_memory - Read and write tag memory
 *
 * Shows:   Reading words from any memory bank, writing a new EPC and writing raw words, each
 *          singulated by the tag's current EPC and optionally using the access password.
 * API:     NurApiReadTag, NurApiWriteEPCByEPC, NurApiWriteTagByEPC
 * Memory:  Gen2 tag memory is addressed in 16-bit words, and writes must be whole words.
 *          Banks: 0 passwd (kill + access password), 1 epc (CRC, PC, EPC), 2 tid (chip ID),
 *          3 user (optional, size depends on the chip).
 * Usage:   example_tag_memory read      --port COM7 --epc <hex> --bank tid --address 0 --words 6
 *          example_tag_memory write-epc --port COM7 --epc <hex> --data <new epc hex>
 *          example_tag_memory write     --port COM7 --epc <hex> --bank user --address 0 --data <hex>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sample_common.h"

static const char *usage = "<read|write-epc|write> --port <port> --epc <hex> [options]\n\n"
	"  read       Read --words <n> (default 2) words from --bank at word --address.\n"
	"  write-epc  Replace the tag's EPC with --data (also updates the EPC length in the PC word).\n"
	"  write      Write --data (whole words) to --bank at word --address.\n\n"
	"Options:\n"
	"  --epc <hex>         Current EPC of the target tag (singulation).\n"
	"  --bank <bank>       passwd, epc, tid or user (default user).\n"
	"  --address <word>    Word address in the bank (default 0).\n"
	"  --password <hex>    Access password (8 hex digits) if the bank is locked.";

static int do_read(struct NUR_API_HANDLE *hApi, const uint8_t *epc, int epcLen, uint32_t password,
                   int bank, uint32_t address, unsigned wordCount)
{
	struct NUR_CMD_READ_PARAMS params;
	uint8_t data[2 * 255];
	uint16_t words = 0;
	int rc;

	memset(&params, 0, sizeof(params));
	nur_singulate_by_epc(&params.flags, &params.sb, epc, epcLen);
	if (password) {
		params.flags |= RW_SEC; /* use the access password */
		params.passwd = password;
	}
	params.rb.bank = (uint8_t)bank;
	params.rb.address32 = address;
	params.rb.wordcount = (uint8_t)wordCount;

	rc = NurApiReadTag(hApi, &params, data, sizeof(data), &words);
	if (nur_print_error("NurApiReadTag", rc) == NUR_SUCCESS) {
		printf("Read %u words: ", words);
		nur_print_hex(data, (size_t)words * 2);
		printf("\n");
	}
	return rc;
}

int main(int argc, char **argv)
{
	struct nur_sample_opts opts;
	struct NUR_API_HANDLE *hApi;
	const char *cmd = argc > 1 ? argv[1] : "";
	uint8_t epc[NUR_MAX_EPC_LENGTH], data[244];
	unsigned long address = 0, words = 2;
	uint32_t password = 0;
	int bank = NUR_BANK_USER, epcLen, dataLen, rc;
	int isRead = strcmp(cmd, "read") == 0, isWriteEpc = strcmp(cmd, "write-epc") == 0;

	if (!nur_sample_parse(argc, argv, usage, &opts))
		return EXIT_FAILURE;
	if (!isRead && !isWriteEpc && strcmp(cmd, "write") != 0) {
		fprintf(stderr, "First argument must be read, write-epc or write (see --help)\n");
		return EXIT_FAILURE;
	}
	epcLen = nur_arg_hex(argc, argv, "--epc", epc, sizeof(epc));
	dataLen = nur_arg_hex(argc, argv, "--data", data, sizeof(data));
	if (epcLen <= 0 || dataLen < 0 ||
	    !nur_arg_bank(argc, argv, "--bank", &bank) ||
	    !nur_arg_uint(argc, argv, "--address", 0xFFFFFFFFUL, &address) ||
	    !nur_arg_uint(argc, argv, "--words", 255, &words) ||
	    !nur_arg_password(argc, argv, &password)) {
		if (epcLen == 0)
			fprintf(stderr, "--epc is required: the tag operation must target one known tag\n");
		return EXIT_FAILURE;
	}
	if (!isRead && (dataLen == 0 || dataLen % 2 != 0)) {
		/* The API also checks this (NUR_ERROR_NOT_WORD_BOUNDARY), but fail before touching the tag. */
		fprintf(stderr, "--data must be whole 16-bit words (a multiple of 4 hex digits)\n");
		return EXIT_FAILURE;
	}

	hApi = nur_sample_connect(&opts, 1);
	if (!hApi)
		return EXIT_FAILURE;

	if (isRead) {
		rc = do_read(hApi, epc, epcLen, password, bank, (uint32_t)address, (unsigned)words);
	} else if (isWriteEpc) {
		/* Writes the new EPC from word 2 of the EPC bank and updates the length bits of the PC
		   word (word 1), so the EPC may change length. Afterwards the tag answers with the new EPC. */
		rc = NurApiWriteEPCByEPC(hApi, password, password != 0, epc, (uint32_t)epcLen, data, (uint32_t)dataLen);
		if (nur_print_error("NurApiWriteEPCByEPC", rc) == NUR_SUCCESS) {
			printf("EPC written: ");
			nur_print_hex(data, (size_t)dataLen);
			printf("\n");
		}
	} else {
		/* Write raw words. NUR_ERROR_G2_TAG_MEM_OVERRUN means the bank is smaller than
		   address + length (or does not exist, e.g. no USER memory on this chip). */
		rc = NurApiWriteTagByEPC(hApi, password, password != 0, epc, (uint32_t)epcLen,
		                         (uint8_t)bank, (uint32_t)address, dataLen, data);
		if (nur_print_error("NurApiWriteTagByEPC", rc) == NUR_SUCCESS)
			printf("Wrote %d words to bank %d at word %lu\n", dataLen / 2, bank, address);
	}

	nur_sample_disconnect(hApi);
	return rc == NUR_SUCCESS ? EXIT_SUCCESS : EXIT_FAILURE;
}
