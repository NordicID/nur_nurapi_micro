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
 * 06_lock_kill - Lock memory, read/set block permalock, kill a tag
 *
 * Shows:   The Gen2 access-control commands. All of them can make changes that CANNOT be undone
 *          (permalock, kill), so the sample refuses to change anything without --confirm.
 * API:     NurApiSetLockRaw, NurApiPermalock, NurApiKillTag
 * Notes:   - Lock: each memory area (kill password, access password, EPC, TID, USER) has a state:
 *              open        writable without password (passwords: readable without password)
 *              secured     writable/readable only after the access password
 *              permawrite  open forever (can never be locked)
 *              permalock   never writable again (passwords: never readable)
 *            A tag with access password 0 is always "secured", so locking only protects anything
 *            after a non-zero access password has been written (05_tag_memory, bank passwd word 2).
 *          - Kill silences the tag permanently. It requires a non-zero kill password
 *            (bank passwd words 0-1).
 *          - Block permalock permanently locks individual 16-word blocks of USER memory; only some
 *            chips support it.
 * Usage:   example_lock_kill lock          --port COM7 --epc <hex> --target epc --state secured
 *                                          --password <access pwd> --confirm
 *          example_lock_kill permalock-get --port COM7 --epc <hex> [--block-addr 0] [--range 1]
 *          example_lock_kill permalock-set --port COM7 --epc <hex> --mask 8000 --confirm
 *          example_lock_kill kill          --port COM7 --epc <hex> --password <kill pwd> --confirm
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sample_common.h"

static const char *usage = "<lock|permalock-get|permalock-set|kill> --port <port> --epc <hex> [options]\n\n"
	"  lock           Set --target (killpwd, accesspwd, epc, tid, user) to --state\n"
	"                 (open, secured, permawrite, permalock).\n"
	"  permalock-get  Read the block permalock bits of USER memory.\n"
	"  permalock-set  PERMANENTLY lock the USER blocks whose bits are set in --mask.\n"
	"  kill           PERMANENTLY disable the tag; --password is the kill password.\n\n"
	"Options:\n"
	"  --password <hex>    Access password (lock, permalock) or kill password (kill), 8 hex digits.\n"
	"  --block-addr <n>    First mask word, in units of 16 blocks (default 0).\n"
	"  --range <n>         Number of mask words to read (default 1).\n"
	"  --mask <hex>        Mask words for permalock-set; MSB of the first word = first block.\n"
	"  --confirm           Required for every command that changes the tag.";

/* Gen2 lock payload: a 10-bit mask (which fields to change) and a 10-bit action (new values),
   two bits per area, from the most significant: kill pwd, access pwd, EPC, TID, USER.
   Per area the first bit is "password needed" and the second "permanent". */
static int lock_bits(const char *target, const char *state, uint16_t *mask, uint16_t *action)
{
	static const char *targets[] = { "user", "tid", "epc", "accesspwd", "killpwd" };
	static const char *states[] = { "open", "permawrite", "secured", "permalock" }; /* = 2-bit value */
	int t, s;

	for (t = 0; t < 5 && (!target || strcmp(target, targets[t]) != 0); t++) {}
	for (s = 0; s < 4 && (!state || strcmp(state, states[s]) != 0); s++) {}
	if (t == 5 || s == 4)
		return 0;
	*mask = (uint16_t)(3u << (2 * t));
	*action = (uint16_t)((unsigned)s << (2 * t));
	return 1;
}

int main(int argc, char **argv)
{
	struct nur_sample_opts opts;
	struct NUR_API_HANDLE *hApi;
	const char *cmd = argc > 1 ? argv[1] : "";
	uint8_t epc[NUR_MAX_EPC_LENGTH], maskBytes[2 * 16];
	unsigned long blockAddr = 0, range = 1;
	uint32_t password = 0;
	int epcLen, maskLen, n, rc;
	int isLock = strcmp(cmd, "lock") == 0, isKill = strcmp(cmd, "kill") == 0;
	int isPlGet = strcmp(cmd, "permalock-get") == 0, isPlSet = strcmp(cmd, "permalock-set") == 0;

	if (!nur_sample_parse(argc, argv, usage, &opts))
		return EXIT_FAILURE;
	if (!isLock && !isKill && !isPlGet && !isPlSet) {
		fprintf(stderr, "First argument must be lock, permalock-get, permalock-set or kill (see --help)\n");
		return EXIT_FAILURE;
	}
	epcLen = nur_arg_hex(argc, argv, "--epc", epc, sizeof(epc));
	maskLen = nur_arg_hex(argc, argv, "--mask", maskBytes, sizeof(maskBytes));
	if (epcLen <= 0 || maskLen < 0 || !nur_arg_password(argc, argv, &password) ||
	    !nur_arg_uint(argc, argv, "--block-addr", 0xFFFFFFFFUL, &blockAddr) ||
	    !nur_arg_uint(argc, argv, "--range", 255, &range)) {
		if (epcLen == 0)
			fprintf(stderr, "--epc is required: the tag operation must target one known tag\n");
		return EXIT_FAILURE;
	}
	if (!isPlGet && !opts.confirm) {
		fprintf(stderr, "'%s' changes the tag%s. Add --confirm to proceed.\n", cmd,
		        isLock ? "" : " PERMANENTLY");
		return EXIT_FAILURE;
	}

	if (isLock) {
		struct NUR_CMD_LOCK_PARAMS params;
		uint16_t mask, action;

		memset(&params, 0, sizeof(params));
		if (!lock_bits(nur_arg_value(argc, argv, "--target"), nur_arg_value(argc, argv, "--state"), &mask, &action)) {
			fprintf(stderr, "lock needs --target killpwd|accesspwd|epc|tid|user and --state open|secured|permawrite|permalock\n");
			return EXIT_FAILURE;
		}
		hApi = nur_sample_connect(&opts, 1);
		if (!hApi)
			return EXIT_FAILURE;
		nur_singulate_by_epc(&params.flags, &params.sb, epc, epcLen);
		params.flags |= RW_SEC; /* lock always runs in the secured state */
		params.passwd = password;
		params.lb.mask = mask;
		params.lb.action = action;
		rc = NurApiSetLockRaw(hApi, &params);
		if (nur_print_error("NurApiSetLockRaw", rc) == NUR_SUCCESS)
			printf("Locked: mask 0x%03X action 0x%03X\n", mask, action);
	} else if (isKill) {
		struct NUR_CMD_KILL_PARAMS params;

		if (password == 0) {
			fprintf(stderr, "kill needs the tag's non-zero kill password (--password)\n");
			return EXIT_FAILURE;
		}
		hApi = nur_sample_connect(&opts, 1);
		if (!hApi)
			return EXIT_FAILURE;
		memset(&params, 0, sizeof(params));
		nur_singulate_by_epc(&params.flags, &params.sb, epc, epcLen);
		params.flags |= RW_SEC;
		params.passwd = password;
		rc = NurApiKillTag(hApi, &params);
		if (nur_print_error("NurApiKillTag", rc) == NUR_SUCCESS)
			printf("Tag killed\n");
	} else {
		/* BlockPermalock: plb.addr counts mask words (16 blocks each), plb.range the number of
		   mask words. In a mask word the most significant bit is the first block. */
		static struct NUR_CMD_PERMALOCK_PARAM params; /* ~0.6 KB: up to 255 mask words */

		if (isPlSet && (maskLen == 0 || maskLen % 2 != 0)) {
			fprintf(stderr, "permalock-set needs --mask with whole 16-bit words\n");
			return EXIT_FAILURE;
		}
		hApi = nur_sample_connect(&opts, 1);
		if (!hApi)
			return EXIT_FAILURE;
		memset(&params, 0, sizeof(params));
		nur_singulate_by_epc(&params.flags, &params.sb, epc, epcLen);
		if (password) {
			params.flags |= RW_SEC;
			params.passwd = password;
		}
		params.plb.lock = (uint8_t)isPlSet;
		params.plb.bank = NUR_BANK_USER;
		params.plb.addr = (uint32_t)blockAddr;
		params.plb.range = (uint8_t)(isPlSet ? maskLen / 2 : (int)range);
		for (n = 0; isPlSet && n < maskLen / 2; n++)
			params.plb.wMask[n] = (uint16_t)((maskBytes[2 * n] << 8) | maskBytes[2 * n + 1]);

		rc = NurApiPermalock(hApi, &params);
		if (nur_print_error("NurApiPermalock", rc) == NUR_SUCCESS && isPlGet) {
			struct NUR_CMD_PERMALOCK_RD_RESP *r = &hApi->resp->permalock;
			printf("Permalock bits from mask word %lu:", (unsigned long)r->addr);
			for (n = 0; n < r->nMask; n++)
				printf(" %04X", r->wResp[n]);
			printf("\n");
		} else if (rc == NUR_SUCCESS) {
			printf("Blocks permalocked\n");
		}
	}

	nur_sample_disconnect(hApi);
	return rc == NUR_SUCCESS ? EXIT_SUCCESS : EXIT_FAILURE;
}
