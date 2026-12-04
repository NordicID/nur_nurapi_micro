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
 * API:     NurApiReadTag, NurApiWriteTag, NurApiWriteEPCByEPC
 * Memory:  Gen2 tag memory is addressed in 16-bit words, and writes must be whole words.
 *          Banks: 0 passwd (kill + access password), 1 epc (CRC, PC, EPC), 2 tid (chip ID),
 *          3 user (optional, size depends on the chip).
 *          Read data is used straight from the RX buffer (hApi->resp->rawdata) and write data
 *          is parsed straight into the parameter struct, so neither is copied. The *ByEPC write
 *          helpers are convenient but build another ~350-byte parameter struct on the stack.
 * Usage:   example_tag_memory read      --port COM7 --epc <hex> --bank tid --address 0 --words 6
 *          example_tag_memory write-epc --port COM7 --epc <hex> --data <new epc hex> --confirm
 *          example_tag_memory write     --port COM7 --epc <hex> --bank user --address 0 --data <hex> --confirm
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sample_common.h"

static const char *usage = "<read|write-epc|write> --port <port> --epc <hex> [options]\n\n"
	"  read       Read --words <n> (1-255, default 2) words from --bank at word --address.\n"
	"  write-epc  Replace the tag's EPC with --data and rewrite the PC word (requires --confirm).\n"
	"  write      Write --data (whole words) to --bank at word --address (requires --confirm).\n\n"
	"Options:\n"
	"  --epc <hex>         Current EPC of the target tag (singulation).\n"
	"  --bank <bank>       passwd, epc, tid or user (default user).\n"
	"  --address <word>    Word address in the bank (default 0).\n"
	"  --password <hex>    Access password (8 hex digits) if the bank is locked.";

/* Parameter structs are static: the write block alone holds up to 255 data bytes. */
static struct NUR_CMD_READ_PARAMS gRead;
static struct NUR_CMD_WRITE_PARAMS gWrite;

int main(int argc, char **argv)
{
	struct nur_sample_opts opts;
	struct NUR_API_HANDLE *hApi;
	const char *cmd = argc > 1 ? argv[1] : "";
	uint8_t epc[NUR_MAX_EPC_LENGTH], newEpc[NUR_MAX_EPC_LENGTH];
	unsigned long address = 0, words = 2;
	uint32_t password = 0;
	uint16_t wordsRead = 0;
	int bank = NUR_BANK_USER, epcLen, dataLen = 0, rc;
	int isRead = strcmp(cmd, "read") == 0, isWriteEpc = strcmp(cmd, "write-epc") == 0;

	if (!nur_sample_parse(argc, argv, usage, &opts))
		return EXIT_FAILURE;
	if (!isRead && !isWriteEpc && strcmp(cmd, "write") != 0) {
		fprintf(stderr, "First argument must be read, write-epc or write (see --help)\n");
		return EXIT_FAILURE;
	}
	epcLen = nur_arg_epc(argc, argv, epc);
	if (epcLen < 0 || !nur_arg_bank(argc, argv, "--bank", &bank) ||
	    !nur_arg_uint(argc, argv, "--address", 0xFFFFFFFFUL, &address) ||
	    !nur_arg_uint(argc, argv, "--words", 255, &words) ||
	    !nur_arg_password(argc, argv, &password))
		return EXIT_FAILURE;
	if (isWriteEpc)
		dataLen = nur_arg_hex(argc, argv, "--data", newEpc, sizeof(newEpc));
	else if (!isRead)
		dataLen = nur_arg_hex(argc, argv, "--data", gWrite.wb.data, 244); /* the *ByEPC helpers' limit, used here too; NurApiWriteTag takes up to 248 */
	if (dataLen < 0)
		return EXIT_FAILURE; /* nur_arg_hex already explained why */
	if (isRead && words == 0) {
		fprintf(stderr, "--words must be 1-255\n");
		return EXIT_FAILURE;
	}
	if (!isRead && (dataLen <= 0 || dataLen % 2 != 0)) {
		/* The API also checks this (NUR_ERROR_NOT_WORD_BOUNDARY), but fail before touching the tag. */
		fprintf(stderr, "--data must be whole 16-bit words (a multiple of 4 hex digits)\n");
		return EXIT_FAILURE;
	}
	if (!isRead && !opts.confirm) {
		fprintf(stderr, "'%s' changes the tag%s. Add --confirm to proceed.\n", cmd,
		        !isWriteEpc && bank == NUR_BANK_PASSWD ? " (its kill/access password)" : "");
		return EXIT_FAILURE;
	}

	hApi = nur_sample_connect(&opts, 1);
	if (!hApi)
		return EXIT_FAILURE;

	if (isRead) {
		nur_singulate_by_epc(&gRead.flags, &gRead.sb, epc, epcLen);
		if (password) {
			gRead.flags |= RW_SEC; /* access the tag with the access password */
			gRead.passwd = password;
		}
		gRead.rb.bank = (uint8_t)bank;
		gRead.rb.address32 = (uint32_t)address;
		gRead.rb.wordcount = (uint8_t)words;
		/* rdBuffer NULL: the data stays in hApi->resp->rawdata; rdBufferLen still caps the count. */
		rc = NurApiReadTag(hApi, &gRead, NULL, (uint16_t)(words * 2), &wordsRead);
		if (nur_print_error("NurApiReadTag", rc) == NUR_SUCCESS) {
			printf("Read %u words: ", wordsRead);
			nur_print_hex(hApi->resp->rawdata, (size_t)wordsRead * 2);
			printf("\n");
		}
	} else if (isWriteEpc) {
		/* Writes the new EPC from word 2 of the EPC bank and rewrites the whole PC word (word 1)
		   as just the new EPC length, so the EPC may change length but the other PC bits (UMI,
		   XI, NSI/AFI) are cleared. Afterwards the tag answers with the new EPC. */
		rc = NurApiWriteEPCByEPC(hApi, password, password != 0, epc, (uint32_t)epcLen, newEpc, (uint32_t)dataLen);
		if (nur_print_error("NurApiWriteEPCByEPC", rc) == NUR_SUCCESS) {
			printf("EPC written: ");
			nur_print_hex(newEpc, (size_t)dataLen);
			printf("\n");
		}
	} else {
		nur_singulate_by_epc(&gWrite.flags, &gWrite.sb, epc, epcLen);
		if (password) {
			gWrite.flags |= RW_SEC;
			gWrite.passwd = password;
		}
		gWrite.wb.bank = (uint8_t)bank;
		gWrite.wb.address32 = (uint32_t)address;
		gWrite.wb.wordcount = (uint8_t)(dataLen / 2);
		/* NUR_ERROR_G2_TAG_MEM_OVERRUN means the bank is smaller than address + length
		   (or does not exist, e.g. no USER memory on this chip). */
		rc = NurApiWriteTag(hApi, &gWrite);
		if (nur_print_error("NurApiWriteTag", rc) == NUR_SUCCESS)
			printf("Wrote %d words to bank %d at word %lu\n", dataLen / 2, bank, address);
	}

	nur_sample_disconnect(hApi);
	return rc == NUR_SUCCESS ? EXIT_SUCCESS : EXIT_FAILURE;
}
