/*
	Copyright (c) 2017-2026 Nordic ID.

	Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"),
	to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense,
	and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

	The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
	WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
*/

/*
	Win32 serial transport. See transport.h for the contract with NurMicroApi.
*/

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "transport.h"

#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

struct win32_transport {
	HANDLE port;
	HANDLE timer;	/* 1 ms wait between empty reads; NULL -> Sleep(1) */
};

static HANDLE port_of(struct NUR_API_HANDLE *hApi)
{
	struct win32_transport *t = (struct win32_transport *)hApi->UserData;
	return t ? t->port : INVALID_HANDLE_VALUE;
}

static int is_disconnect_error(DWORD err)
{
	/* What ReadFile/WriteFile report when a USB serial device is unplugged. */
	return err == ERROR_ACCESS_DENIED || err == ERROR_INVALID_HANDLE ||
	       err == ERROR_FILE_NOT_FOUND || err == ERROR_DEVICE_NOT_CONNECTED ||
	       err == ERROR_BAD_COMMAND || err == ERROR_GEN_FAILURE;
}

static void print_last_error(const char *what, const char *port)
{
	char msg[256] = "";
	DWORD err = GetLastError();
	FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, err, 0,
	               msg, sizeof(msg), NULL);
	msg[strcspn(msg, "\r\n")] = '\0';
	fprintf(stderr, "%s %s failed: %s (Windows error %lu)\n", what, port, msg, (unsigned long)err);
}

/* Wait 1 ms. Serial read timeouts and Sleep() follow the default ~10-15 ms Windows timer tick,
   which would make every API timeout ~10x too long; a high-resolution waitable timer does not.
   Measured with a USB-connected reader: ~1.5 ms per empty read (API timeouts ~1.5x nominal). */
static void wait_1ms(struct win32_transport *t)
{
	LARGE_INTEGER due;
	due.QuadPart = -10000; /* relative, in 100 ns units */
	if (t->timer && SetWaitableTimer(t->timer, &due, 0, NULL, NULL, FALSE))
		WaitForSingleObject(t->timer, INFINITE);
	else
		Sleep(1);
}

static int win32_read(struct NUR_API_HANDLE *hApi, uint8_t *buffer, uint32_t bufferLen, uint32_t *bytesRead)
{
	struct win32_transport *t = (struct win32_transport *)hApi->UserData;
	DWORD got = 0;

	*bytesRead = 0;
	if (!t || t->port == INVALID_HANDLE_VALUE)
		return NUR_ERROR_TR_NOT_CONNECTED;

	/* Reads return immediately (see SetCommTimeouts below). If nothing was buffered, wait 1 ms
	   and report a timeout; data arriving meanwhile is picked up by the API's next call. */
	if (!ReadFile(t->port, buffer, bufferLen, &got, NULL))
		return is_disconnect_error(GetLastError()) ? NUR_ERROR_TR_NOT_CONNECTED : NUR_ERROR_TRANSPORT;
	if (got == 0) {
		wait_1ms(t);
		return NUR_ERROR_TR_TIMEOUT;
	}

	*bytesRead = got;
	return NUR_SUCCESS;
}

static int win32_write(struct NUR_API_HANDLE *hApi, uint8_t *buffer, uint32_t bufferLen, uint32_t *bytesWritten)
{
	HANDLE port = port_of(hApi);
	uint32_t total = 0;

	*bytesWritten = 0;
	if (port == INVALID_HANDLE_VALUE)
		return NUR_ERROR_TR_NOT_CONNECTED;

	while (total < bufferLen) {
		DWORD written = 0;
		if (!WriteFile(port, buffer + total, bufferLen - total, &written, NULL)) {
			DWORD err = GetLastError();
			/* ERROR_SEM_TIMEOUT: the device stopped accepting data (e.g. a hung module). */
			if (err == ERROR_SEM_TIMEOUT)
				return NUR_ERROR_TR_TIMEOUT;
			return is_disconnect_error(err) ? NUR_ERROR_TR_NOT_CONNECTED : NUR_ERROR_TRANSPORT;
		}
		if (written == 0)
			return NUR_ERROR_TR_TIMEOUT;
		total += written;
	}

	*bytesWritten = total;
	return NUR_SUCCESS;
}

int nur_transport_open(struct NUR_API_HANDLE *hApi, const char *port, uint32_t baud)
{
	char path[64];
	struct win32_transport *t;
	HANDLE h;
	DCB dcb;
	COMMTIMEOUTS to;

	nur_transport_close(hApi);

	/* "\\.\COMn" works for every port number; plain "COMn" only for COM1-COM9. */
	if (_strnicmp(port, "COM", 3) == 0)
		snprintf(path, sizeof(path), "\\\\.\\%s", port);
	else
		snprintf(path, sizeof(path), "%s", port);

	h = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
	if (h == INVALID_HANDLE_VALUE) {
		print_last_error("Opening", port);
		return NUR_ERROR_TR_NOT_CONNECTED;
	}

	ZeroMemory(&dcb, sizeof(dcb));
	dcb.DCBlength = sizeof(dcb);
	if (!GetCommState(h, &dcb)) {
		print_last_error("GetCommState on", port);
		CloseHandle(h);
		return NUR_ERROR_TRANSPORT;
	}
	/* 8N1, no flow control. */
	dcb.BaudRate = baud;
	dcb.fBinary = TRUE;
	dcb.fParity = FALSE;
	dcb.ByteSize = 8;
	dcb.Parity = NOPARITY;
	dcb.StopBits = ONESTOPBIT;
	dcb.fOutxCtsFlow = FALSE;
	dcb.fOutxDsrFlow = FALSE;
	dcb.fDtrControl = DTR_CONTROL_ENABLE;
	dcb.fRtsControl = RTS_CONTROL_ENABLE;
	dcb.fOutX = FALSE;
	dcb.fInX = FALSE;
	/* GetCommState returns what the previous user of the port left; reset the flags that would
	   silently drop input (DSR sensitivity, NUL stripping) or stall reads after a line error. */
	dcb.fDsrSensitivity = FALSE;
	dcb.fTXContinueOnXoff = TRUE;
	dcb.fErrorChar = FALSE;
	dcb.fNull = FALSE;
	dcb.fAbortOnError = FALSE;
	if (!SetCommState(h, &dcb)) {
		print_last_error("SetCommState on", port);
		CloseHandle(h);
		return NUR_ERROR_TRANSPORT;
	}

	/* ReadIntervalTimeout = MAXDWORD with zero totals: ReadFile returns at once with whatever is
	   buffered, possibly nothing. win32_read does the 1 ms wait itself. */
	ZeroMemory(&to, sizeof(to));
	to.ReadIntervalTimeout = MAXDWORD;
	to.WriteTotalTimeoutMultiplier = 1;
	to.WriteTotalTimeoutConstant = 100;
	if (!SetCommTimeouts(h, &to)) {
		print_last_error("SetCommTimeouts on", port);
		CloseHandle(h);
		return NUR_ERROR_TRANSPORT;
	}

	PurgeComm(h, PURGE_RXCLEAR | PURGE_TXCLEAR);

	t = (struct win32_transport *)malloc(sizeof(*t));
	if (!t) {
		CloseHandle(h);
		return NUR_ERROR_GENERAL;
	}
	t->port = h;
	/* High-resolution timers need Windows 10 1803+; older systems fall back to Sleep(1). */
	t->timer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
	hApi->UserData = t;
	hApi->TransportReadDataFunction = win32_read;
	hApi->TransportWriteDataFunction = win32_write;
	return NUR_SUCCESS;
}

void nur_transport_close(struct NUR_API_HANDLE *hApi)
{
	struct win32_transport *t = (struct win32_transport *)hApi->UserData;
	if (!t)
		return;
	if (t->port != INVALID_HANDLE_VALUE)
		CloseHandle(t->port);
	if (t->timer)
		CloseHandle(t->timer);
	free(t);
	hApi->UserData = NULL;
}
