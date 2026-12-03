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
	Serial transport for the host samples (transport_win32.c / transport_posix.c).

	NurMicroApi does not talk to hardware itself. The application provides two functions in
	struct NUR_API_HANDLE and the API calls them:

	  TransportWriteDataFunction  Write the whole buffer. Return NUR_SUCCESS and set *bytesWritten.
	  TransportReadDataFunction   Read whatever is available, up to bufferLen bytes.
	                              - Data available: return NUR_SUCCESS, *bytesRead = count.
	                              - Nothing arrives: wait about 1 ms, then return NUR_ERROR_TR_TIMEOUT
	                                with *bytesRead = 0.
	                              - Link lost: return NUR_ERROR_TR_NOT_CONNECTED.

	The API has no clock of its own: a "timeout" of N passed to it is N read calls. The ~1 ms wait
	on an empty read is what makes those timeouts approximately milliseconds, so keep it on any
	port (on an MCU, typically a UART receive with a 1 ms timeout).

	Always set *bytesRead (0 on timeout): the API reuses its previous value otherwise.

	These implementations keep their state in hApi->UserData.
*/

#ifndef NUR_TRANSPORT_H
#define NUR_TRANSPORT_H

#include <stdint.h>
#include "NurMicroApi.h"

/* Open a serial port and install the read/write functions into hApi.
   port: "COM7" (Windows) or "/dev/ttyUSB0" / "/dev/ttyACM0" (Linux).
   baud: ignored by USB (CDC) connected readers; must match the module's setting on a real UART.
   Returns NUR_SUCCESS or a NUR_ERROR_* code; prints the operating system's reason on failure. */
int nur_transport_open(struct NUR_API_HANDLE *hApi, const char *port, uint32_t baud);

/* Close the port opened with nur_transport_open. Safe to call when not open. */
void nur_transport_close(struct NUR_API_HANDLE *hApi);

#endif
