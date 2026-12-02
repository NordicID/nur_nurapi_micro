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

#include <string.h> /* only needed if HAVE_NUR_MEMSET is undefined (nurMemset -> memset) */
#include "nur_port.h"

/*
	Buffers. The API never allocates memory; it works in these two buffers.

	RX buffer: holds one complete, decoded response (hApi->resp points into it). It must fit the
	largest response the application receives. The protocol maximum is NUR_MAX_RCV_SZ (8 KB),
	but fetching tags one at a time (NurApiFetchTagAt) needs only room for one tag: header,
	metadata and up to 62 EPC bytes. 512 bytes leaves room for reader info and similar replies.

	TX buffer: holds one outgoing command, and the API also uses it as a staging area for raw
	received bytes (read in chunks of up to TxBufferLen). Ping, clear, inventory and fetch need
	under 16 bytes. WARNING: the API does not check TxBufferLen when building a command, so a
	command larger than this buffer (tag writes, select filters with long masks) overruns it.
	Size it for the largest command the application sends.
*/
static uint8_t gRxBuffer[512];
static uint8_t gTxBuffer[128];

/* --- Board stubs: replace with your UART and timer driver -------------------------------- */

int hal_uart_write(const uint8_t *data, uint32_t len)
{
	(void)data;
	/* e.g. for (i = 0; i < len; i++) { while (!(USART1->ISR & USART_ISR_TXE)); USART1->TDR = data[i]; } */
	return (int)len;
}

int hal_uart_read(uint8_t *data, uint32_t maxLen, uint32_t timeoutMs)
{
	(void)data;
	(void)maxLen;
	(void)timeoutMs;
	/* e.g. wait until the RX ring buffer is non-empty or timeoutMs has passed, then copy out. */
	return 0;
}

uint32_t hal_millis(void)
{
	/* e.g. return gSysTickMs; (while this stub returns 0, main.c never runs an inventory) */
	return 0;
}

/* --- Transport functions called by the API ------------------------------------------------ */

static int port_write(struct NUR_API_HANDLE *hApi, uint8_t *buffer, uint32_t bufferLen, uint32_t *bytesWritten)
{
	int n;

	(void)hApi;
	*bytesWritten = 0;
	n = hal_uart_write(buffer, bufferLen);
	if (n < 0)
		return NUR_ERROR_TRANSPORT;
	*bytesWritten = (uint32_t)n;
	return (uint32_t)n == bufferLen ? NUR_SUCCESS : NUR_ERROR_TR_TIMEOUT;
}

/*
	The API has no clock: its timeouts count calls to this function. Waiting up to 1 ms for data
	makes those counts roughly milliseconds (e.g. DEF_TIMEOUT 3000 = ~3 s). Always set *bytesRead,
	also to 0 on timeout, because the API reuses the value.
*/
static int port_read(struct NUR_API_HANDLE *hApi, uint8_t *buffer, uint32_t bufferLen, uint32_t *bytesRead)
{
	int n;

	(void)hApi;
	*bytesRead = 0;
	n = hal_uart_read(buffer, bufferLen, 1);
	if (n < 0)
		return NUR_ERROR_TRANSPORT;
	if (n == 0)
		return NUR_ERROR_TR_TIMEOUT;
	*bytesRead = (uint32_t)n;
	return NUR_SUCCESS;
}

void nur_port_init(struct NUR_API_HANDLE *hApi)
{
	nurMemset(hApi, 0, sizeof(*hApi)); /* the library's memset (see nur_mcu_config.h) */
	hApi->TransportReadDataFunction = port_read;
	hApi->TransportWriteDataFunction = port_write;
	hApi->RxBuffer = gRxBuffer;
	hApi->RxBufferLen = sizeof(gRxBuffer);
	hApi->TxBuffer = gTxBuffer;
	hApi->TxBufferLen = sizeof(gTxBuffer);
}
