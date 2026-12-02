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
	Board glue between NurMicroApi and the MCU.

	Implement the three hal_* functions in nur_port.c for your board (they are stubs there);
	nothing else in this template is board specific.
*/

#ifndef NUR_PORT_H
#define NUR_PORT_H

#include <stdint.h>
#include "NurMicroApi.h"

/* --- To implement for your board ---------------------------------------------------------- */

/* Send len bytes on the UART connected to the NUR module. Return the number of bytes sent
   (normally len), or -1 on error. Do not return until all len bytes have been sent or copied
   elsewhere: the API reuses the same buffer for the response right after this returns, so a
   DMA or interrupt-driven transfer must either complete first or work from its own copy. */
int hal_uart_write(const uint8_t *data, uint32_t len);

/* Copy up to maxLen already-received bytes into data. If none are available, wait up to
   timeoutMs for the first one. Return the byte count (0 on timeout), or -1 on error.
   Typically backed by a UART receive interrupt filling a ring buffer. */
int hal_uart_read(uint8_t *data, uint32_t maxLen, uint32_t timeoutMs);

/* Milliseconds since start-up (e.g. a SysTick counter). Wrap-around is fine. */
uint32_t hal_millis(void);

/* --- Provided by nur_port.c -------------------------------------------------------------- */

/* Set up the API handle: static RX/TX buffers and the transport functions. */
void nur_port_init(struct NUR_API_HANDLE *hApi);

#endif
