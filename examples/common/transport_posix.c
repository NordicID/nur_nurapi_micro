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
	POSIX (Linux) serial transport. See transport.h for the contract with NurMicroApi.

	The user needs access to the device node; on most distributions that means membership
	of the "dialout" (or "uucp") group.
*/

/* termios speed constants above 38400 and TIOCEXCL are outside strict POSIX. */
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include "transport.h"

struct posix_transport {
	int fd;
};

static int fd_of(struct NUR_API_HANDLE *hApi)
{
	struct posix_transport *t = (struct posix_transport *)hApi->UserData;
	return t ? t->fd : -1;
}

static int is_disconnect_errno(int err)
{
	/* What read/write report when a USB serial device is unplugged. */
	return err == EIO || err == ENXIO || err == ENODEV || err == EBADF;
}

static speed_t baud_to_speed(uint32_t baud)
{
	switch (baud) {
	case 9600:    return B9600;
	case 19200:   return B19200;
	case 38400:   return B38400;
	case 57600:   return B57600;
	case 115200:  return B115200;
	case 230400:  return B230400;
#ifdef B460800
	case 460800:  return B460800;
#endif
#ifdef B500000
	case 500000:  return B500000;
#endif
#ifdef B921600
	case 921600:  return B921600;
#endif
#ifdef B1000000
	case 1000000: return B1000000;
#endif
#ifdef B1500000
	case 1500000: return B1500000;
#endif
	default:      return 0;
	}
}

static int posix_read(struct NUR_API_HANDLE *hApi, uint8_t *buffer, uint32_t bufferLen, uint32_t *bytesRead)
{
	struct pollfd pfd;
	ssize_t got;
	int rc;

	*bytesRead = 0;
	pfd.fd = fd_of(hApi);
	pfd.events = POLLIN;
	pfd.revents = 0;
	if (pfd.fd < 0)
		return NUR_ERROR_TR_NOT_CONNECTED;

	/* Wait at most 1 ms for data: see transport.h for why. */
	rc = poll(&pfd, 1, 1);
	if (rc == 0 || (rc < 0 && errno == EINTR))
		return NUR_ERROR_TR_TIMEOUT;
	if (rc < 0)
		return NUR_ERROR_TRANSPORT;
	if (pfd.revents & (POLLHUP | POLLERR | POLLNVAL))
		return NUR_ERROR_TR_NOT_CONNECTED;

	got = read(pfd.fd, buffer, bufferLen);
	if (got < 0) {
		if (errno == EAGAIN || errno == EINTR)
			return NUR_ERROR_TR_TIMEOUT;
		return is_disconnect_errno(errno) ? NUR_ERROR_TR_NOT_CONNECTED : NUR_ERROR_TRANSPORT;
	}
	if (got == 0)
		return NUR_ERROR_TR_NOT_CONNECTED; /* readable but no data: the device went away */

	*bytesRead = (uint32_t)got;
	return NUR_SUCCESS;
}

static int posix_write(struct NUR_API_HANDLE *hApi, uint8_t *buffer, uint32_t bufferLen, uint32_t *bytesWritten)
{
	int fd = fd_of(hApi);
	uint32_t total = 0;

	*bytesWritten = 0;
	if (fd < 0)
		return NUR_ERROR_TR_NOT_CONNECTED;

	while (total < bufferLen) {
		ssize_t n = write(fd, buffer + total, bufferLen - total);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return is_disconnect_errno(errno) ? NUR_ERROR_TR_NOT_CONNECTED : NUR_ERROR_TRANSPORT;
		}
		if (n == 0)
			return NUR_ERROR_TR_TIMEOUT;
		total += (uint32_t)n;
	}

	*bytesWritten = total;
	return NUR_SUCCESS;
}

int nur_transport_open(struct NUR_API_HANDLE *hApi, const char *port, uint32_t baud)
{
	struct posix_transport *t;
	struct termios tio;
	speed_t speed = baud_to_speed(baud);
	int fd;

	nur_transport_close(hApi);

	if (speed == 0) {
		fprintf(stderr, "Unsupported baud rate %lu\n", (unsigned long)baud);
		return NUR_ERROR_INVALID_PARAMETER;
	}

	/* O_NONBLOCK so open() does not wait for carrier detect; cleared again below. */
	fd = open(port, O_RDWR | O_NOCTTY | O_NONBLOCK);
	if (fd < 0) {
		fprintf(stderr, "Opening %s failed: %s\n", port, strerror(errno));
		return NUR_ERROR_TR_NOT_CONNECTED;
	}

#ifdef TIOCEXCL
	/* Fail other opens of the same port while we use it, like Windows does. */
	ioctl(fd, TIOCEXCL);
#endif

	if (tcgetattr(fd, &tio) != 0) {
		fprintf(stderr, "tcgetattr on %s failed: %s\n", port, strerror(errno));
		close(fd);
		return NUR_ERROR_TRANSPORT;
	}

	/* Raw 8N1, no flow control, no echo or line processing. */
	tio.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL | IXON | IXOFF | IXANY);
	tio.c_oflag &= ~OPOST;
	tio.c_lflag &= ~(ECHO | ECHONL | ICANON | ISIG | IEXTEN);
	tio.c_cflag &= ~(CSIZE | PARENB | CSTOPB);
#ifdef CRTSCTS
	tio.c_cflag &= ~CRTSCTS;
#endif
	tio.c_cflag |= CS8 | CREAD | CLOCAL;
	/* read() returns immediately with whatever is buffered; posix_read waits with poll(). */
	tio.c_cc[VMIN] = 0;
	tio.c_cc[VTIME] = 0;
	cfsetispeed(&tio, speed);
	cfsetospeed(&tio, speed);

	if (tcsetattr(fd, TCSANOW, &tio) != 0) {
		fprintf(stderr, "tcsetattr on %s failed: %s\n", port, strerror(errno));
		close(fd);
		return NUR_ERROR_TRANSPORT;
	}

	{
		int flags = fcntl(fd, F_GETFL);
		if (flags < 0 || fcntl(fd, F_SETFL, flags & ~O_NONBLOCK) < 0) {
			fprintf(stderr, "fcntl on %s failed: %s\n", port, strerror(errno));
			close(fd);
			return NUR_ERROR_TRANSPORT;
		}
	}
	tcflush(fd, TCIOFLUSH);

	t = (struct posix_transport *)malloc(sizeof(*t));
	if (!t) {
		close(fd);
		return NUR_ERROR_GENERAL;
	}
	t->fd = fd;
	hApi->UserData = t;
	hApi->TransportReadDataFunction = posix_read;
	hApi->TransportWriteDataFunction = posix_write;
	return NUR_SUCCESS;
}

void nur_transport_close(struct NUR_API_HANDLE *hApi)
{
	struct posix_transport *t = (struct posix_transport *)hApi->UserData;
	if (!t)
		return;
	if (t->fd >= 0)
		close(t->fd);
	free(t);
	hApi->UserData = NULL;
}
