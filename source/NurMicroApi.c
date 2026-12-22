/*
Copyright (c) 2017 Nordic ID.

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"),
to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense,
and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
*/

#include "NurApiConfig.h"
#include "NurMicroApi.h"

#if !defined(HAVE_NUR_MEMCPY) || !defined(HAVE_NUR_MEMSET) || !defined(HAVE_NUR_STRNCPY)
#include <string.h>
#endif

#ifndef NULL
#define NULL ((void*)0)
#endif

#ifdef HAVE_NUR_STRNCPY
char *nurStrncpy(char *destination, const char *source, int num)
{
	int i;
	int sourceEnd = 0;
	for (i=0; i<num; i++)
	{
		if (sourceEnd == 0 && source[i] == '\0')
			sourceEnd = 1;

		if (sourceEnd)
			destination[i] = '\0';
		else
			destination[i] = source[i];
	}
	return destination;
}
#endif

#ifdef HAVE_NUR_MEMSET
void *nurMemset(void *destination, int val, int num)
{
	unsigned char *dstPtr = (unsigned char*)destination;
	while (num--)
	{
		*dstPtr++ = (unsigned char)val;
	}
	return destination;
}
#endif

#ifdef HAVE_NUR_MEMCPY
void *nurMemcpy(void *destination, const void *source, int num)
{
	unsigned char *srcPtr = (unsigned char*)source;
	unsigned char *dstPtr = (unsigned char*)destination;
	while (num--)
	{
		*dstPtr++ = *srcPtr++;
	}
	return destination;
}
#endif

static int TranslateTagError(uint8_t tagError)
{
	switch (tagError)
	{
		case 3: return NUR_ERROR_G2_TAG_MEM_OVERRUN;
		case 4: return NUR_ERROR_G2_TAG_MEM_LOCKED;
		case 0xB: return NUR_ERROR_G2_TAG_INSUF_POWER;
		case 0xF: return NUR_ERROR_G2_TAG_NON_SPECIFIC;
		default: break;
	}
	return NUR_ERROR_G2_TAG_RESP;
}

#ifdef HAVE_ERROR_MESSAGES
struct NUR_ERRORMSG
{
	int error;
	const char *msg;
};

static const struct NUR_ERRORMSG errors[] =
{
	{ NUR_SUCCESS, "Call succeeded" },
	{ NUR_NO_ERROR, "Call succeeded" },
	{ NUR_ERROR_INVALID_COMMAND, "Invalid command sent to module" },
	{ NUR_ERROR_INVALID_LENGTH, "Invalid packet length sent to module" },
	{ NUR_ERROR_PARAMETER_OUT_OF_RANGE, "Command parametr(s) out of range" },
	{ NUR_ERROR_RECEIVE_TIMEOUT, "Data receive timeout" },
	{ NUR_ERROR_INVALID_PARAMETER, "Invalid command parameter(s); Invalid function parameter(s)" },
	{ NUR_ERROR_PROGRAM_FAILED, "Programming failure" },
	{ NUR_ERROR_PARAMETER_MISMATCH, "Parameter mismatch" },
	{ NUR_ERROR_HW_MISMATCH, "HW mismatch" },
	{ NUR_ERROR_RESERVED1, "RESERVED1" },
	{ NUR_ERROR_PAGE_PROGRAM, "Page programming failure" },
	{ NUR_ERROR_CRC_CHECK, "Memory check failed" },
	{ NUR_ERROR_CRC_MISMATCH, "CRC mismatch in parameter" },
	{ NUR_ERROR_NOT_READY, "Device not ready or region that is being programmed is not unlocked" },
	{ NUR_ERROR_APP_NOT_PRESENT, "Module application not present" },
	{ NUR_ERROR_GENERAL, "Generic, non-interpreted / unexpected error" },
	{ NUR_ERROR_RESEND_PACKET, "Device wants to have last packet again due to the transfer failure" },
	{ NUR_ERROR_NO_TAG, "No tag(s) found" },
	{ NUR_ERROR_RESP_AIR, "Air error" },
	{ NUR_ERROR_G2_SELECT, "G2 select error" },
	{ NUR_ERROR_MISSING_SELDATA, "G2 select data missing" },
	{ NUR_ERROR_G2_ACCESS, "G2 access error" },
	{ NUR_ERROR_G2_READ, "G2 Read error, unspecified" },
	{ NUR_ERROR_G2_RD_PART, "G2 Partially successful read" },
	{ NUR_ERROR_G2_WRITE, "G2 Write error, unspecified" },
	{ NUR_ERROR_G2_WR_PART, "G2 Partially successful write" },
	{ NUR_ERROR_G2_TAG_RESP, "G2 Tag read responded w/ error" },
	{ NUR_ERROR_G2_SPECIAL, "Special error; Some additional debug data is returned with this error" },
	{ NUR_ERROR_READER_HW, "HW error" },
	{ NUR_ERROR_BAD_ANTENNA, "Antenna too bad or disconnected" },
	{ NUR_ERROR_LOW_VOLTAGE, "Reader low voltage" },
	{ NUR_ERROR_OVER_TEMP, "Reader temperature too high" },
	{ NUR_ERROR_INVALID_HANDLE, "Invalid handle passed to function" },
	{ NUR_ERROR_TRANSPORT, "Transport error" },
	{ NUR_ERROR_TR_NOT_CONNECTED, "Transport not connected" },
	{ NUR_ERROR_TR_TIMEOUT, "Transport timeout" },
	{ NUR_ERROR_BUFFER_TOO_SMALL, "Buffer too small" },
	{ NUR_ERROR_NOT_SUPPORTED, "Functionality not supported" },
	{ NUR_ERROR_NO_PAYLOAD, "Packet contains no payload" },
	{ NUR_ERROR_INVALID_PACKET, "Packet is invalid" },
	{ NUR_ERROR_PACKET_TOO_LONG, "Packet too long" },
	{ NUR_ERROR_PACKET_CS_ERROR, "Packet Checksum failure" },
	{ NUR_ERROR_NOT_WORD_BOUNDARY, "Data not in WORD boundary" },
	{ NUR_ERROR_FILE_NOT_FOUND, "File not found" },
	{ NUR_ERROR_FILE_INVALID, "File format is invalid" },
	{ NUR_ERROR_MCU_ARCH, "MCU architecture mismatch" },
	{ NUR_ERROR_G2_TAG_MEM_OVERRUN, "The specified memory location does not exists or the EPC length field is not supported by the tag" },
	{ NUR_ERROR_G2_TAG_MEM_LOCKED, "The specified memory location is locked and/or permalocked and is either not writeable or not readable" },
	{ NUR_ERROR_G2_TAG_INSUF_POWER, "The tag has insufficient power to perform the memory-write operation" },
	{ NUR_ERROR_G2_TAG_NON_SPECIFIC, "The tag does not support error-specific codes" },
	{ NUR_ERROR_TR_SUSPENDED, "Transport suspended error" },
	{ NUR_ERROR_SERVER, "TCP/IP Server error" },
};
static const int errorsSize = sizeof(errors) / sizeof(errors[0]);

const char * NURAPICONV NurApiGetErrorMessage(int error)
{
	int n;
	for (n=0; n<errorsSize; n++) {
		if (errors[n].error == error) {
			return errors[n].msg;
		}
	}
	return "Unknown Error";
}

#endif

// Initial value of the packet CRC; also needed with an application-provided NurCRC16().
#ifndef CRC16_START
#define CRC16_START				0xFFFF
#endif

#ifdef IMPLEMENT_CRC16

#ifdef HAVE_CRC16_LOOKUP

// CRC-16/CCITT, polynomial 0x1021
static const uint16_t crctable[256] =
{
	0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50a5, 0x60c6, 0x70e7,
	0x8108, 0x9129, 0xa14a, 0xb16b, 0xc18c, 0xd1ad, 0xe1ce, 0xf1ef,
	0x1231, 0x0210, 0x3273, 0x2252, 0x52b5, 0x4294, 0x72f7, 0x62d6,
	0x9339, 0x8318, 0xb37b, 0xa35a, 0xd3bd, 0xc39c, 0xf3ff, 0xe3de,
	0x2462, 0x3443, 0x0420, 0x1401, 0x64e6, 0x74c7, 0x44a4, 0x5485,
	0xa56a, 0xb54b, 0x8528, 0x9509, 0xe5ee, 0xf5cf, 0xc5ac, 0xd58d,
	0x3653, 0x2672, 0x1611, 0x0630, 0x76d7, 0x66f6, 0x5695, 0x46b4,
	0xb75b, 0xa77a, 0x9719, 0x8738, 0xf7df, 0xe7fe, 0xd79d, 0xc7bc,
	0x48c4, 0x58e5, 0x6886, 0x78a7, 0x0840, 0x1861, 0x2802, 0x3823,
	0xc9cc, 0xd9ed, 0xe98e, 0xf9af, 0x8948, 0x9969, 0xa90a, 0xb92b,
	0x5af5, 0x4ad4, 0x7ab7, 0x6a96, 0x1a71, 0x0a50, 0x3a33, 0x2a12,
	0xdbfd, 0xcbdc, 0xfbbf, 0xeb9e, 0x9b79, 0x8b58, 0xbb3b, 0xab1a,
	0x6ca6, 0x7c87, 0x4ce4, 0x5cc5, 0x2c22, 0x3c03, 0x0c60, 0x1c41,
	0xedae, 0xfd8f, 0xcdec, 0xddcd, 0xad2a, 0xbd0b, 0x8d68, 0x9d49,
	0x7e97, 0x6eb6, 0x5ed5, 0x4ef4, 0x3e13, 0x2e32, 0x1e51, 0x0e70,
	0xff9f, 0xefbe, 0xdfdd, 0xcffc, 0xbf1b, 0xaf3a, 0x9f59, 0x8f78,
	0x9188, 0x81a9, 0xb1ca, 0xa1eb, 0xd10c, 0xc12d, 0xf14e, 0xe16f,
	0x1080, 0x00a1, 0x30c2, 0x20e3, 0x5004, 0x4025, 0x7046, 0x6067,
	0x83b9, 0x9398, 0xa3fb, 0xb3da, 0xc33d, 0xd31c, 0xe37f, 0xf35e,
	0x02b1, 0x1290, 0x22f3, 0x32d2, 0x4235, 0x5214, 0x6277, 0x7256,
	0xb5ea, 0xa5cb, 0x95a8, 0x8589, 0xf56e, 0xe54f, 0xd52c, 0xc50d,
	0x34e2, 0x24c3, 0x14a0, 0x0481, 0x7466, 0x6447, 0x5424, 0x4405,
	0xa7db, 0xb7fa, 0x8799, 0x97b8, 0xe75f, 0xf77e, 0xc71d, 0xd73c,
	0x26d3, 0x36f2, 0x0691, 0x16b0, 0x6657, 0x7676, 0x4615, 0x5634,
	0xd94c, 0xc96d, 0xf90e, 0xe92f, 0x99c8, 0x89e9, 0xb98a, 0xa9ab,
	0x5844, 0x4865, 0x7806, 0x6827, 0x18c0, 0x08e1, 0x3882, 0x28a3,
	0xcb7d, 0xdb5c, 0xeb3f, 0xfb1e, 0x8bf9, 0x9bd8, 0xabbb, 0xbb9a,
	0x4a75, 0x5a54, 0x6a37, 0x7a16, 0x0af1, 0x1ad0, 0x2ab3, 0x3a92,
	0xfd2e, 0xed0f, 0xdd6c, 0xcd4d, 0xbdaa, 0xad8b, 0x9de8, 0x8dc9,
	0x7c26, 0x6c07, 0x5c64, 0x4c45, 0x3ca2, 0x2c83, 0x1ce0, 0x0cc1,
	0xef1f, 0xff3e, 0xcf5d, 0xdf7c, 0xaf9b, 0xbfba, 0x8fd9, 0x9ff8,
	0x6e17, 0x7e36, 0x4e55, 0x5e74, 0x2e93, 0x3eb2, 0x0ed1, 0x1ef0,
};

static uint16_t NurCRC16(uint16_t crc, uint8_t *buf, uint32_t len)
{
	while (len--) {
		crc = (crc << 8) ^ crctable[(crc >> 8) ^ *buf++];
	}
	return crc;
}

#else

#define MSG_CCITT_CRC_POLY		0x1021

// Inlining the update call.
#define INLINE_CRC16_UPDATE

#ifdef INLINE_CRC16_UPDATE
static __inline uint16_t crc_16_update(uint16_t crc, uint8_t data)
#else
static uint16_t crc_16_update(uint16_t crc, uint8_t data)
#endif
{
	int i;

	crc = crc ^ ((uint16_t)data << 8);
	for (i=0; i<8; i++)
	{
		if (crc & 0x8000)
			crc = (crc << 1) ^ MSG_CCITT_CRC_POLY;
		else
			crc <<= 1;
	}

	return crc;
}

static uint16_t NurCRC16(uint16_t crc, uint8_t *buf, uint32_t len)
{
	uint16_t wCrc = crc;

	while (len--) {
		wCrc = crc_16_update(wCrc, *buf++);
	}

	return wCrc;
}

#endif	// CRC-16 lookup / not.

#endif	// CRC-16 included.

#define TxHeaderDataPtr		(hNurApi->TxBuffer)
#define TxHeaderPtr			((struct NUR_HEADER *)TxHeaderDataPtr)
#define TxPayloadCmdPtr		(TxHeaderDataPtr + (HDR_SIZE)) // + header
#define TxPayloadDataPtr	(TxHeaderDataPtr + (HDR_SIZE+1)) // + header + cmd

#define RxHeaderDataPtr		(hNurApi->RxBuffer)
#define RxHeaderPtr			((struct NUR_HEADER *)RxHeaderDataPtr)
#define RxPayloadCmdPtr		(RxHeaderDataPtr + (HDR_SIZE)) // + header
#define RxPayloadDataPtr	(RxHeaderDataPtr + (HDR_SIZE+1)) // + header + cmd
// Payload length excluding cmd, status and CRC. Use the clamped respLen set by
// NurApiHandlePacketData() instead of recomputing from payloadlen: a raw
// (payloadlen - 4) underflows to a huge value for short (payloadlen < 4) packets.
#define RxPayloadLen		(hNurApi->respLen)

#define STATE_IDLE 			1
#define STATE_HDR 			2
#define STATE_PAYLOAD 		3
#define STATE_PACKETREADY	4
#define STATE_RXBUFERROR	5 // rx buffer too small

static uint8_t packetHandlerState = STATE_IDLE;

int NurApiHandlePacketData(struct NUR_API_HANDLE *hNurApi, uint32_t *processPos, uint32_t *bytesToProcess)
{
	uint8_t *trBuf = hNurApi->TxBuffer;

	while ((*processPos) < (*bytesToProcess))
	{
		if (hNurApi->RxBufferUsed >= hNurApi->RxBufferLen)
		{
			// Buffer overflow, reset state
			packetHandlerState = STATE_IDLE;
			hNurApi->RxBufferUsed = 0;
			return STATE_RXBUFERROR;
		}
		hNurApi->RxBuffer[hNurApi->RxBufferUsed++] = trBuf[(*processPos)++];

		switch (packetHandlerState)
		{
		case STATE_IDLE:
			if (hNurApi->RxBuffer[0] == 0xA5)
			{
				// Got header marker
				packetHandlerState = STATE_HDR;
			}
			else
			{
				// Invalid header, pass data to IgnoredByteHandler and discard
			    if (hNurApi->IgnoredByteHandler) {
			        hNurApi->IgnoredByteHandler(hNurApi);
			    }
				hNurApi->RxBufferUsed = 0;
			}
			break;

		case STATE_HDR:
			// Wait for header completely received
			if (hNurApi->RxBufferUsed == HDR_SIZE)
			{
				// Calculate header checksum
				uint8_t headerChecksum = 0xFF;
				headerChecksum ^= (	hNurApi->RxBuffer[0] ^
									hNurApi->RxBuffer[1] ^
									hNurApi->RxBuffer[2] ^
									hNurApi->RxBuffer[3] ^
									hNurApi->RxBuffer[4]);

				// Validate checksum
				if (headerChecksum == RxHeaderPtr->checksum)
				{
					// A valid payload needs at least cmd + status + CRC16 (4 bytes).
					// A smaller payloadlen would underflow the length below and cause
					// an out-of-bounds read in NurCRC16 / BytesToWord.
					if (RxHeaderPtr->payloadlen < 4)
					{
						// Invalid payload length, return to idle..
						hNurApi->RxBufferUsed = 0;
						packetHandlerState = STATE_IDLE;
						break;
					}

					// Valid header received, go to payload state
					packetHandlerState = STATE_PAYLOAD;
				}
				else
				{
					// Invalid header checksum, return to idle..
					hNurApi->RxBufferUsed = 0;
					packetHandlerState = STATE_IDLE;
				}
			}
			break;

		case STATE_PAYLOAD:
			// Wait for packet completely received
			if (hNurApi->RxBufferUsed == (uint32_t)(RxHeaderPtr->payloadlen + HDR_SIZE))
			{
				uint16_t calcCRC = CRC16_START;
				uint16_t packetCRC = 0;
				uint8_t *payloadBuffer = RxPayloadCmdPtr;

				// Calculate payload CRC, last uint16_t contains CRC16 calculated by module
				calcCRC = NurCRC16(calcCRC, payloadBuffer, RxHeaderPtr->payloadlen - 2);

				// Validate CRC
				packetCRC = BytesToWord(&payloadBuffer[RxHeaderPtr->payloadlen-2]);
				if (packetCRC == calcCRC)
				{
					// Payload valid, we're ready
					packetHandlerState = STATE_PACKETREADY;

					// Store response info
					hNurApi->respLen = RxHeaderPtr->payloadlen-1-1-2; // - cmd - status - CRC
					hNurApi->resp = (struct NUR_CMD_RESP *)RxPayloadCmdPtr;
				}
				else
				{
					// Invalid payload CRC, return to idle..
					hNurApi->RxBufferUsed = 0;
					packetHandlerState = STATE_IDLE;
				}
			}
			break;

		case STATE_PACKETREADY:
			// Packet ready, buffer data
			break;
		}

		if (packetHandlerState == STATE_PACKETREADY)
			break;
	}

	if (packetHandlerState == STATE_PACKETREADY)
	{
		// Packet ready, return to idle
		hNurApi->RxBufferUsed = 0;
		packetHandlerState = STATE_IDLE;
		return STATE_PACKETREADY;
	}

	return packetHandlerState;
}

static uint8_t CalculateHeaderCheckSum(uint8_t *buf)
{
	int len = HDR_SIZE - 1;
	uint8_t checksum = CS_STARTBYTE;
	int i;
	for (i=0; i<len; i++) {
		checksum ^= buf[i];
	}
	return checksum;
}

int NURAPICONV NurApiSetupPacket(struct NUR_API_HANDLE *hNurApi, uint8_t cmd, uint16_t payloadLen, uint16_t flags, uint16_t *packetLen)
{
	uint16_t payloadCRC;
	uint16_t payloadLenWithoutCRC;

	// Setup packet header
	TxHeaderPtr->start = PACKET_START;
	TxHeaderPtr->flags = flags;
	TxHeaderPtr->payloadlen = payloadLen + 1 + 2; // + cmd + CRC

	if (TxHeaderPtr->payloadlen > NUR_MAX_SEND_SZ)
		return NUR_ERROR_PACKET_TOO_LONG;

	TxHeaderPtr->checksum = CalculateHeaderCheckSum(TxHeaderDataPtr);

	TxPayloadCmdPtr[0] = cmd;

	// Calculate CRC for whole payload, including CMD
	payloadLenWithoutCRC = payloadLen + 1;
	payloadCRC = NurCRC16(CRC16_START, TxPayloadCmdPtr, payloadLenWithoutCRC);

	// Store CRC
	PacketWordPos(TxPayloadDataPtr, payloadCRC, payloadLenWithoutCRC-1);

	// Whole packet length, including header, cmd, payload and CRC
	*packetLen = (HDR_SIZE + TxHeaderPtr->payloadlen);

	return NUR_SUCCESS;
}

int NURAPICONV NurApiXchPacket(struct NUR_API_HANDLE *hNurApi, uint8_t cmd, uint16_t payloadLen, int timeout)
{
	int error;
    uint32_t processPos = 0;
    uint32_t bytesRead = 0;
	int packetState = STATE_IDLE;
	uint16_t packetLen;
	//uint8_t tmpRxBuf[32];

	if (cmd != 0)
	{
	    uint32_t bytesOutput = 0;
		error = NurApiSetupPacket(hNurApi, cmd, payloadLen, 0, &packetLen);
		if (error != NUR_SUCCESS)
			return error;

		// Write packet to module
		// TODO: Handle fragmented write
		error = hNurApi->TransportWriteDataFunction(hNurApi, hNurApi->TxBuffer, packetLen, &bytesOutput);
		if (error != NUR_SUCCESS)
			return error;
	}

WAITMORE:
    if (processPos == bytesRead) {
        packetHandlerState = STATE_IDLE;
        packetState = STATE_IDLE;
        hNurApi->RxBufferUsed = 0;
        processPos = bytesRead = 0;
    }

	// Wait and read response from module
	// NurApiHandlePacketData() function handles fragmented packet validation
	while (timeout-- > 0)
	{
		// Read data
	    if (processPos == bytesRead)
	    {
	        // Buffer completely consumed or empty, read more
			processPos = 0;
			error = hNurApi->TransportReadDataFunction(hNurApi, hNurApi->TxBuffer, hNurApi->TxBufferLen, &bytesRead);
            if (error != NUR_SUCCESS && error != NUR_ERROR_TR_TIMEOUT) {
                // Transport error
                return error;
            }
	    } else {
	        // Buffer has still some unprocessed data
	    }

		if (processPos < bytesRead)
		{
			// Handle incoming data.
			// NOTE: Data may come in pieces and received buffer may contain unsolicited messages
			packetState = NurApiHandlePacketData(hNurApi, &processPos, &bytesRead);
			if (packetState == STATE_RXBUFERROR) {
				return NUR_ERROR_BUFFER_TOO_SMALL;
			}
			if (packetState == STATE_PACKETREADY) {
				// We're done
				break;
			}
		}
	}

	if (packetState != STATE_PACKETREADY)
	{
		// Packet was not ready within timeout
		return NUR_ERROR_TR_TIMEOUT;
	}

	if (RxHeaderPtr->flags & PACKET_FLAG_ACK)
    {
	    // ACK requested by NUR
	    uint32_t bytesOutput = 0;
        uint8_t ackBuf[] = { 0xA5, 0x03, 0x00, 0x00, 0x00, 0x59, 0x02, 0xB2, 0xC1 };
        error = hNurApi->TransportWriteDataFunction(hNurApi, ackBuf, sizeof(ackBuf), &bytesOutput);
        if (error != NUR_SUCCESS)
            return error;
    }

	if (RxHeaderPtr->flags & PACKET_FLAG_UNSOL)
	{
	    // Unsolicited message received
		if (hNurApi->UnsolEventHandler)
		{
			hNurApi->UnsolEventHandler(hNurApi);
		}
	}

	if (cmd == 0)
	{
		// Waiting for unsolicited event's only, return now
		return 0;
	}

	// Make sure packet is meant for us
	if (hNurApi->resp->cmd != cmd)
	{
		if (!(RxHeaderPtr->flags & PACKET_FLAG_UNSOL) && hNurApi->UnexpectedCmdHandler) {
	        // Packet is not unsolicited message and response is not meant for this cmd.
			// Pass to unexpected packet handler
		    hNurApi->UnexpectedCmdHandler(hNurApi);
		}
		// Wait for more (or process remaining)
		goto WAITMORE;
	}

	// Succeeded!
	return hNurApi->resp->status;
}

int NURAPICONV NurApiPing(struct NUR_API_HANDLE *hNurApi)
{
	return NurApiXchPacket(hNurApi, NUR_CMD_PING, 0, DEF_TIMEOUT);
}

int NURAPICONV NurApiWaitEvent(struct NUR_API_HANDLE *hNurApi, int timeout)
{
	return NurApiXchPacket(hNurApi, 0, 0, timeout);
}

int NURAPICONV NurApiGetVersions(struct NUR_API_HANDLE *hApi)
{
	return NurApiXchPacket(hApi, NUR_CMD_VERSIONEX, 0, DEF_TIMEOUT);
}

int NURAPICONV NurApiDiagGetConfig(struct NUR_API_HANDLE *hNurApi, uint32_t *flags, uint32_t *interval)
{
	int error;
	struct NUR_CMD_DIAG_CFG_PARAMS *pResp;
	uint16_t payloadLen = 0;
	uint8_t *payloadBuffer = TxPayloadDataPtr;

	PacketByte(payloadBuffer, NUR_CMD_DIAG_CFG, &payloadLen);

	error = NurApiXchPacket(hNurApi, NUR_CMD_DIAG, payloadLen, DEF_TIMEOUT);

	if (error == NUR_SUCCESS) {
		uint32_t len = hNurApi->respLen;
		if (len >= sizeof(struct NUR_CMD_DIAG_CFG_PARAMS)) {
			pResp = (struct NUR_CMD_DIAG_CFG_PARAMS *)hNurApi->resp->rawdata;
			if (flags) {
				*flags = pResp->flags;
			}
			if (interval) {
				*interval = pResp->interval;
			}
		}
		else {
			error = NUR_ERROR_INVALID_LENGTH;
		}
	}

	return error;
}

int NURAPICONV NurApiDiagSetConfig(struct NUR_API_HANDLE *hNurApi, uint32_t flags, uint32_t interval)
{
	int error;
	uint16_t payloadLen = 0;
	uint8_t *payloadBuffer = TxPayloadDataPtr;

	PacketByte(payloadBuffer, NUR_CMD_DIAG_CFG, &payloadLen);
	PacketDword(payloadBuffer, GET_DWORD(flags), &payloadLen);
	PacketDword(payloadBuffer, GET_DWORD(interval), &payloadLen);

	error = NurApiXchPacket(hNurApi, NUR_CMD_DIAG, payloadLen, DEF_TIMEOUT);
	return error;
}

int NURAPICONV NurApiDiagGetReport(struct NUR_API_HANDLE *hNurApi, uint32_t flags, struct NUR_CMD_DIAG_REPORT_RESP *report, uint32_t reportSize)
{
	int error;
	uint8_t *payloadBuffer = TxPayloadDataPtr;
	struct NUR_CMD_DIAG_REPORT_RESP *pResp;
	uint16_t payloadLen = 0;

	PacketByte(payloadBuffer, NUR_CMD_DIAG_GETREPORT, &payloadLen);
	PacketDword(payloadBuffer, GET_DWORD(flags), &payloadLen);

	error = NurApiXchPacket(hNurApi, NUR_CMD_DIAG, payloadLen, DEF_TIMEOUT);

	if (error == NUR_SUCCESS) {
		uint32_t len = hNurApi->respLen;
		pResp = &hNurApi->resp->diagreport;
		if (len > reportSize) {
			//printf("NurApiDiagGetReport() WARN reportSize smaller than response %d < %d\n", reportSize, len);
			len = reportSize;
		}
		nurMemcpy(report, pResp, len);
	}

	return error;
}
/* Offset just past each struct NUR_HID_CONFIG member, in the order of the NUR_HID_FIELD_* bits */
static const uint8_t hidFieldEnd[] = { 1, 2, 3, 4, 5, 6, 7, 9, 11, 13 };

static int HidGetConfigResponse(struct NUR_API_HANDLE *hNurApi, struct NUR_HID_CONFIG *config, uint32_t *fieldMask, uint8_t *state)
{
	struct NUR_CMD_HIDCONFIG_CFG_RESP *pResp = &hNurApi->resp->hidconfig;

	if (hNurApi->respLen < sizeof(struct NUR_CMD_HIDCONFIG_CFG_RESP)) {
		return NUR_ERROR_INVALID_LENGTH;
	}
	if (config) {
		nurMemcpy(config, &pResp->cfg, sizeof(struct NUR_HID_CONFIG));
	}
	if (fieldMask) {
		*fieldMask = pResp->fieldMask;
	}
	if (state) {
		*state = pResp->state;
	}
	return NUR_SUCCESS;
}

int NURAPICONV NurApiHidGetConfig(struct NUR_API_HANDLE *hNurApi, struct NUR_HID_CONFIG *config, uint32_t *fieldMask, uint8_t *state)
{
	int error;
	uint16_t payloadLen = 0;
	uint8_t *payloadBuffer = TxPayloadDataPtr;

	PacketByte(payloadBuffer, NUR_CMD_HIDCONFIG_CFG, &payloadLen);

	error = NurApiXchPacket(hNurApi, NUR_CMD_HIDCONFIG, payloadLen, DEF_TIMEOUT);
	if (error == NUR_SUCCESS) {
		error = HidGetConfigResponse(hNurApi, config, fieldMask, state);
	}
	return error;
}

int NURAPICONV NurApiHidSetConfig(struct NUR_API_HANDLE *hNurApi, uint32_t fieldMask, const struct NUR_HID_CONFIG *config)
{
	int error;
	uint16_t payloadLen = 0;
	uint8_t *payloadBuffer = TxPayloadDataPtr;
	uint8_t fieldBytes = 0;
	unsigned int n;

	if (config == NULL || fieldMask == 0 || (fieldMask & ~(uint32_t)NUR_HID_FIELD_ALL) != 0) {
		return NUR_ERROR_INVALID_PARAMETER;
	}

	/* The members are sent from the first one up to the last one named in the mask */
	for (n = 0; n < sizeof(hidFieldEnd); n++) {
		if (fieldMask & (1UL << n)) {
			fieldBytes = hidFieldEnd[n];
		}
	}

	PacketByte(payloadBuffer, NUR_CMD_HIDCONFIG_CFG, &payloadLen);
	PacketDword(payloadBuffer, GET_DWORD(fieldMask), &payloadLen);
	nurMemcpy(&payloadBuffer[payloadLen], config, fieldBytes);
	payloadLen += fieldBytes;

	error = NurApiXchPacket(hNurApi, NUR_CMD_HIDCONFIG, payloadLen, DEF_TIMEOUT);
	if (error == NUR_SUCCESS) {
		error = HidGetConfigResponse(hNurApi, NULL, NULL, NULL);
	}
	return error;
}

int NURAPICONV NurApiHidGetFormat(struct NUR_API_HANDLE *hNurApi, char *format, uint32_t formatSize)
{
	int error;
	uint16_t payloadLen = 0;
	uint8_t *payloadBuffer = TxPayloadDataPtr;

	PacketByte(payloadBuffer, NUR_CMD_HIDCONFIG_GETFORMAT, &payloadLen);

	error = NurApiXchPacket(hNurApi, NUR_CMD_HIDCONFIG, payloadLen, DEF_TIMEOUT);
	if (error == NUR_SUCCESS) {
		if (format == NULL || formatSize <= RxPayloadLen) {
			return NUR_ERROR_BUFFER_TOO_SMALL;
		}
		nurMemcpy(format, hNurApi->resp->rawdata, (int)RxPayloadLen);
		format[RxPayloadLen] = '\0';
	}
	return error;
}

/* Send a sub command followed by a text of at most maxLen characters; NULL is an empty text */
static int HidSendText(struct NUR_API_HANDLE *hNurApi, uint8_t subCmd, const char *text, uint32_t maxLen)
{
	uint16_t payloadLen = 0;
	uint8_t *payloadBuffer = TxPayloadDataPtr;
	uint32_t len = 0;

	while (text != NULL && text[len] != '\0') {
		if (++len > maxLen) {
			return NUR_ERROR_INVALID_PARAMETER;
		}
	}

	PacketByte(payloadBuffer, subCmd, &payloadLen);
	if (len > 0) {
		nurMemcpy(&payloadBuffer[payloadLen], text, (int)len);
		payloadLen += (uint16_t)len;
	}

	return NurApiXchPacket(hNurApi, NUR_CMD_HIDCONFIG, payloadLen, DEF_TIMEOUT);
}

int NURAPICONV NurApiHidSetFormat(struct NUR_API_HANDLE *hNurApi, const char *format)
{
	return HidSendText(hNurApi, NUR_CMD_HIDCONFIG_SETFORMAT, format, NUR_HID_FORMAT_MAX_LEN);
}

int NURAPICONV NurApiHidTest(struct NUR_API_HANDLE *hNurApi, const char *text)
{
	return HidSendText(hNurApi, NUR_CMD_HIDCONFIG_TEST, text, NUR_HID_TEST_MAX_LEN);
}

int NURAPICONV NurApiGetGen2XConfig(struct NUR_API_HANDLE *hNurApi, struct NUR_GEN2X_CONFIG* cfg)
{
  int error;

	error = NurApiXchPacket(hNurApi, NUR_CMD_GEN2X_CFG, 0, DEF_TIMEOUT);

	if (error == NUR_SUCCESS) {
		// Longer is fine: newer firmware may add fields to the end
		if (hNurApi->respLen < sizeof(struct NUR_GEN2X_CONFIG)) {
			RETLOGERROR(NUR_ERROR_INVALID_PACKET);
		}
		nurMemcpy(cfg, &hNurApi->resp->gen2x, sizeof(struct NUR_GEN2X_CONFIG));
	}

	return error;
}

int NURAPICONV NurApiSetGen2XConfig(struct NUR_API_HANDLE *hNurApi, struct NUR_GEN2X_CONFIG* cfg)
{
	uint16_t payloadSize = cfg ? sizeof(struct NUR_GEN2X_CONFIG) : 0;
	if (payloadSize > 0) {
		nurMemcpy(TxPayloadDataPtr, cfg, payloadSize);
	} else {
		return NUR_ERROR_INVALID_PARAMETER;
	}
	return NurApiXchPacket(hNurApi, NUR_CMD_GEN2X_CFG, payloadSize, DEF_TIMEOUT);
}

int NURAPICONV NurApiGetReaderInfo(struct NUR_API_HANDLE *hNurApi)
{
	struct NUR_CMD_READERINFO_RESP ri;
	int error;
	uint16_t pos;
	uint8_t *ptr;
	uint32_t maxLen;

	// Reset response
	nurMemset(&ri, 0, sizeof(ri));

	// Exchange data with module
	error = NurApiXchPacket(hNurApi, NUR_CMD_GETREADERINFO, 0, DEF_TIMEOUT);
	LOGIFERROR(error);

	if (error != NUR_SUCCESS)
	{
		return error;
	}

	// Setup read pointers
	pos = 0;
	ptr = hNurApi->resp->rawdata;
	maxLen = hNurApi->respLen;

	// Read reader info version
	if ( pos + sizeof(ri.version) + sizeof(ri.serialLen) > maxLen )
		return NUR_ERROR_INVALID_PACKET;
	ri.version = BytesToDword(&ptr[pos]);
	if (ri.version == NUR_READERINFO_VERSION1)
	{
		pos += sizeof(uint32_t);
	}
	else
	{
		// Really old modules sends reader info without version..
		ri.version = 1;
	}

	// Read serial number len. Received strings are compacted (not padded)
	ri.serialLen = ptr[pos++];
	if ( ri.serialLen > RINFO_SERIAL_LEN || pos + ri.serialLen + sizeof(ri.altSerialLen) > maxLen )
		return NUR_ERROR_INVALID_PACKET;
	// Read serial number string
	nurMemcpy(ri.serial, &ptr[pos], ri.serialLen);
	pos += ri.serialLen;

	if (ri.version == NUR_READERINFO_VERSION1)
	{
		// Version 1 and up ontains ALT serial also
		ri.altSerialLen = ptr[pos++];
		if ( ri.altSerialLen > RINFO_ALTSERIAL_LEN || pos + ri.altSerialLen + sizeof(ri.nameLen) > maxLen )
			return NUR_ERROR_INVALID_PACKET;
		nurMemcpy(ri.altSerial, &ptr[pos], ri.altSerialLen);
		pos += ri.altSerialLen;
	}

	// Read module name len
	ri.nameLen = ptr[pos++];
	if ( ri.nameLen > RINFO_NAME_LENGTH || pos + ri.nameLen + sizeof(ri.fccIdLen) > maxLen )
		return NUR_ERROR_INVALID_PACKET;
	// Read module name string
	nurMemcpy(ri.name, &ptr[pos], ri.nameLen);
	pos += ri.nameLen;

	// Read FCCID len
	ri.fccIdLen = ptr[pos++];
	if ( ri.fccIdLen > RINFO_FCCID_LEN || pos + ri.fccIdLen + sizeof(ri.hwVersionLen) > maxLen )
		return NUR_ERROR_INVALID_PACKET;
	// Read FCCID string
	nurMemcpy(ri.fccId, &ptr[pos], ri.fccIdLen);
	pos += ri.fccIdLen;

	// Read HW version len
	ri.hwVersionLen = ptr[pos++];
	if ( ri.hwVersionLen > RINFO_HWVERSION_LEN || pos + ri.hwVersionLen + 8u > maxLen )
		return NUR_ERROR_INVALID_PACKET;
	// Read HW version string
	nurMemcpy(ri.hwVersion, &ptr[pos], ri.hwVersionLen);
	pos += ri.hwVersionLen;

	// Read SW version
	nurMemcpy(&ri.swVersion, &ptr[pos], 3);
	pos += 3;

	// Read rest of the info
	ri.numGpio = ptr[pos++];
	ri.numSensors = ptr[pos++];
	ri.numRegions = ptr[pos++];
	ri.numAntennas = ptr[pos++];
	ri.maxAntennas = ptr[pos++];

	// Copy back to response struct
	nurMemcpy(&hNurApi->resp->readerinfo, &ri, sizeof(ri));

	return error;
}

int NURAPICONV NurApiGetRegionInfo(struct NUR_API_HANDLE *hNurApi, uint8_t regionId)
{
	int error;
	uint16_t payloadLen = 0;

	// Without payload the module returns the current region
	if (regionId != NUR_REGIONID_CURRENT) {
		TxPayloadDataPtr[0] = regionId;
		payloadLen = 1;
	}

	error = NurApiXchPacket(hNurApi, NUR_CMD_GETREGIONINFO, payloadLen, DEF_TIMEOUT);
	LOGIFERROR(error);

	if (error == NUR_SUCCESS)
	{
		// NULL terminate string
		uint8_t nameLen = hNurApi->resp->regioninfo.nameLen;
		if (nameLen >= sizeof(hNurApi->resp->regioninfo.name)) {
			nameLen = sizeof(hNurApi->resp->regioninfo.name) - 1;
		}
		hNurApi->resp->regioninfo.name[nameLen] = '\0';
	}

	return error;
}

int NURAPICONV NurApiStoreCurrentSetup(struct NUR_API_HANDLE *hNurApi, uint8_t flags)
{
	TxPayloadDataPtr[0] = flags;
	return NurApiXchPacket(hNurApi, NUR_CMD_STORESETUP, 1, DEF_TIMEOUT);
}

int NURAPICONV NurApiSetBaudrate(struct NUR_API_HANDLE *hNurApi, uint8_t setting)
{
	TxPayloadDataPtr[0] = setting;
	return NurApiXchPacket(hNurApi, NUR_CMD_SETBDR, 1, DEF_TIMEOUT);
}

int NURAPICONV NurApiGetBaudrate(struct NUR_API_HANDLE *hNurApi)
{
	return NurApiXchPacket(hNurApi, NUR_CMD_SETBDR, 0, DEF_TIMEOUT);
}

int NURAPICONV NurApiGetFWINFO(struct NUR_API_HANDLE *hNurApi, char *buf, uint16_t buflen)
{
	int error = NurApiXchPacket(hNurApi, NUR_CMD_GETFWINFO, 0, DEF_TIMEOUT);

	if (error != NUR_NO_ERROR)
		return error;

	if (buflen < RxPayloadLen) {
		return NUR_ERROR_BUFFER_TOO_SMALL;
	}

	nurStrncpy(buf, (const char*)hNurApi->resp->rawdata, RxPayloadLen);
	return error;
}

static int SetupGetMember(uint32_t memberFlag, void *memberPtr, int sizeofMember, uint32_t respFlags, uint8_t *dataPtr, uint16_t *dataPos, uint32_t dataLen)
{
	if ((respFlags & memberFlag) != 0)
	{
		if ((uint32_t)(*dataPos) + (uint32_t)sizeofMember > dataLen) {
			return NUR_ERROR_INVALID_PACKET;
		}
		nurMemcpy(memberPtr, &dataPtr[*dataPos], sizeofMember);
		*dataPos += sizeofMember;
	}

	return NUR_SUCCESS;
}

#ifdef _MSC_VER
#define GETMEMBER(fl, name) { int r=SetupGetMember(fl, &resp.##name, sizeof(resp.##name), flags, ptr, &pos, hNurApi->respLen); if (r != NUR_SUCCESS) RETLOGERROR(r); }
#else
#define GETMEMBER(fl, name) { int r=SetupGetMember(fl, &resp.name, sizeof(resp.name), flags, ptr, &pos, hNurApi->respLen); if (r != NUR_SUCCESS) RETLOGERROR(r); }
#endif

static int ParseModuleSetupResponse(struct NUR_API_HANDLE *hNurApi, uint32_t flags)
{
	struct NUR_CMD_LOADSETUP_PARAMS resp;
	uint8_t *ptr = hNurApi->resp->rawdata;
	uint16_t pos = 0;

	nurMemset(&resp, 0, sizeof(resp));

	// Returned flags
	resp.flags = flags;
	pos += sizeof(uint32_t);

	// Get all setup members in correct order
	GETMEMBER(NUR_SETUP_LINKFREQ, linkFreq);
	GETMEMBER(NUR_SETUP_RXDEC, rxDecoding);
	GETMEMBER(NUR_SETUP_TXLEVEL, txLevel);
	GETMEMBER(NUR_SETUP_TXMOD, txModulation);
	GETMEMBER(NUR_SETUP_REGION, regionId);
	GETMEMBER(NUR_SETUP_INVQ, inventoryQ);
	GETMEMBER(NUR_SETUP_INVSESSION, inventorySession);
	GETMEMBER(NUR_SETUP_INVROUNDS, inventoryRounds);
	GETMEMBER(NUR_SETUP_ANTMASK, antennaMask);
	GETMEMBER(NUR_SETUP_SCANSINGLETO, scanSingleTriggerTimeout);
	GETMEMBER(NUR_SETUP_INVENTORYTO, inventoryTriggerTimeout);
	GETMEMBER(NUR_SETUP_SELECTEDANT, selectedAntenna);
	GETMEMBER(NUR_SETUP_OPFLAGS, opFlags);
	GETMEMBER(NUR_SETUP_INVTARGET, inventoryTarget);
	GETMEMBER(NUR_SETUP_INVEPCLEN, inventoryEpcLength);
	GETMEMBER(NUR_SETUP_READRSSIFILTER, readRssiFilter);
	GETMEMBER(NUR_SETUP_WRITERSSIFILTER, writeRssiFilter);
	GETMEMBER(NUR_SETUP_INVRSSIFILTER, inventoryRssiFilter);
	GETMEMBER(NUR_SETUP_READTIMEOUT, readTO);
	GETMEMBER(NUR_SETUP_WRITETIMEOUT, writeTO);
	GETMEMBER(NUR_SETUP_LOCKTIMEOUT, lockTO);
	GETMEMBER(NUR_SETUP_KILLTIMEOUT, killTO);
	GETMEMBER(NUR_SETUP_AUTOPERIOD, periodSetup);
	GETMEMBER(NUR_SETUP_PERANTPOWER, antPower);
	GETMEMBER(NUR_SETUP_PERANTOFFSET, powerOffset);
	GETMEMBER(NUR_SETUP_ANTMASKEX, antennaMaskEx);
	GETMEMBER(NUR_SETUP_AUTOTUNE, autotune);
	GETMEMBER(NUR_SETUP_PERANTPOWER_EX, antPowerEx);
	GETMEMBER(NUR_SETUP_RXSENS, rxSensitivity);
	GETMEMBER(NUR_SETUP_RFPROFILE, rfProfile);
	GETMEMBER(NUR_SETUP_TO_SLEEP_TIME, toSleepTime);


	// Copy response back to main response struct
	nurMemcpy(&hNurApi->resp->loadsetup, &resp, sizeof(resp));

	return NUR_SUCCESS;
}

static void SetupAddMember(uint32_t memberFlag, void *memberPtr, int sizeofMember, uint32_t paramsFlags, uint8_t *dataPtr, uint16_t *dataPos)
{
	if ((paramsFlags & memberFlag) != 0) {
		PacketBytes(dataPtr, (uint8_t*)memberPtr, sizeofMember, dataPos);
	}
}

#ifdef _MSC_VER
#define ADDMEMBER(fl, name) SetupAddMember(fl, &params->##name, sizeof(params->##name), params->flags, TxPayloadDataPtr, &payloadSize)
#else
#define ADDMEMBER(fl, name) SetupAddMember(fl, &params->name, sizeof(params->name), params->flags, TxPayloadDataPtr, &payloadSize)
#endif

int NURAPICONV NurApiSetModuleSetup(struct NUR_API_HANDLE *hNurApi, struct NUR_CMD_LOADSETUP_PARAMS *params)
{
	int error;
	uint16_t payloadSize = 0;

	if ((params->flags & NUR_SETUP_ALL) == 0) {
		return NUR_ERROR_INVALID_PARAMETER;
	}

	PacketDword(TxPayloadDataPtr, GET_DWORD(params->flags), &payloadSize);

	// Add all setup members in correct order
	ADDMEMBER(NUR_SETUP_LINKFREQ, linkFreq);
	ADDMEMBER(NUR_SETUP_RXDEC, rxDecoding);
	ADDMEMBER(NUR_SETUP_TXLEVEL, txLevel);
	ADDMEMBER(NUR_SETUP_TXMOD, txModulation);
	ADDMEMBER(NUR_SETUP_REGION, regionId);
	ADDMEMBER(NUR_SETUP_INVQ, inventoryQ);
	ADDMEMBER(NUR_SETUP_INVSESSION, inventorySession);
	ADDMEMBER(NUR_SETUP_INVROUNDS, inventoryRounds);
	ADDMEMBER(NUR_SETUP_ANTMASK, antennaMask);
	ADDMEMBER(NUR_SETUP_SCANSINGLETO, scanSingleTriggerTimeout);
	ADDMEMBER(NUR_SETUP_INVENTORYTO, inventoryTriggerTimeout);
	ADDMEMBER(NUR_SETUP_SELECTEDANT, selectedAntenna);
	ADDMEMBER(NUR_SETUP_OPFLAGS, opFlags);
	ADDMEMBER(NUR_SETUP_INVTARGET, inventoryTarget);
	ADDMEMBER(NUR_SETUP_INVEPCLEN, inventoryEpcLength);
	ADDMEMBER(NUR_SETUP_READRSSIFILTER, readRssiFilter);
	ADDMEMBER(NUR_SETUP_WRITERSSIFILTER, writeRssiFilter);
	ADDMEMBER(NUR_SETUP_INVRSSIFILTER, inventoryRssiFilter);
	ADDMEMBER(NUR_SETUP_READTIMEOUT, readTO);
	ADDMEMBER(NUR_SETUP_WRITETIMEOUT, writeTO);
	ADDMEMBER(NUR_SETUP_LOCKTIMEOUT, lockTO);
	ADDMEMBER(NUR_SETUP_KILLTIMEOUT, killTO);
	ADDMEMBER(NUR_SETUP_AUTOPERIOD, periodSetup);
	ADDMEMBER(NUR_SETUP_PERANTPOWER, antPower);
	ADDMEMBER(NUR_SETUP_PERANTOFFSET, powerOffset);
	ADDMEMBER(NUR_SETUP_ANTMASKEX, antennaMaskEx);
	ADDMEMBER(NUR_SETUP_AUTOTUNE, autotune);
	ADDMEMBER(NUR_SETUP_PERANTPOWER_EX, antPowerEx);
	ADDMEMBER(NUR_SETUP_RXSENS, rxSensitivity);
	ADDMEMBER(NUR_SETUP_RFPROFILE, rfProfile);
	ADDMEMBER(NUR_SETUP_TO_SLEEP_TIME, toSleepTime);

	error = NurApiXchPacket(hNurApi, NUR_CMD_LOADSETUP2, payloadSize, DEF_TIMEOUT);
	if (error == NUR_SUCCESS || error == NUR_ERROR_INVALID_PARAMETER)
	{
		int r = ParseModuleSetupResponse(hNurApi, params->flags);
		if ( r != NUR_SUCCESS )
			return r;
	}

	return error;
}

int NURAPICONV NurApiGetModuleSetup(struct NUR_API_HANDLE *hNurApi, uint32_t setupFlags)
{
	int error;

	if ((setupFlags & NUR_SETUP_ALL) == 0) {
		return NUR_ERROR_INVALID_PARAMETER;
	}

	PacketDwordPos(TxPayloadDataPtr, setupFlags, 0);

	error = NurApiXchPacket(hNurApi, NUR_CMD_LOADSETUP2, 4, DEF_TIMEOUT);
	if (error == NUR_NO_ERROR)
	{
		error = ParseModuleSetupResponse(hNurApi, setupFlags);
	}

	return error;
}

int NURAPICONV NurApiGetDeviceCaps(struct NUR_API_HANDLE *hNurApi)
{
	return NurApiXchPacket(hNurApi, NUR_CMD_DEVCAPS, 0, DEF_TIMEOUT);
}

int NURAPICONV NurApiGetReflectedPowerEx(struct NUR_API_HANDLE *hNurApi, uint32_t freq)
{
	uint16_t payloadLen = 0;
	if (freq > 0)
	{
		PacketDwordPos(TxPayloadDataPtr, freq, 0);
		payloadLen = sizeof(freq);
	}
	return NurApiXchPacket(hNurApi, NUR_CMD_GETREFPOWEREX, payloadLen, DEF_TIMEOUT);
}

int NURAPICONV NurApiInventory(struct NUR_API_HANDLE *hNurApi,
							   struct NUR_CMD_INVENTORY_PARAMS *params)
{
	uint16_t payloadSize = params ? sizeof(struct NUR_CMD_INVENTORY_PARAMS) : 0;
	if (payloadSize > 0) {
		nurMemcpy(TxPayloadDataPtr, params, payloadSize);
	}
	return NurApiXchPacket(hNurApi, NUR_CMD_INVENTORY, payloadSize, DEF_LONG_TIMEOUT);
}

int NURAPICONV NurApiInventoryEx(struct NUR_API_HANDLE *hNurApi,
								 struct NUR_CMD_INVENTORYEX_PARAMS *params)
{
	uint16_t payloadSize = params ? sizeof(struct NUR_CMD_INVENTORYEX_PARAMS) : 0;
	if (payloadSize > 0) {
		int n;
		uint16_t copySize = payloadSize - sizeof(params->filters);
		nurMemcpy(TxPayloadDataPtr, params, copySize);
		payloadSize = copySize;

		if (params->filterCount > NUR_MAX_FILTERS) {
			RETLOGERROR(NUR_ERROR_INVALID_PARAMETER);
		}
		for (n=0; n<params->filterCount; n++)
		{
			copySize = 9; // "Header" size.
			// Calculate filter bytes from bit length
			copySize += ((params->filters[n].maskbitlen / 8) + ((params->filters[n].maskbitlen % 8) != 0));
			nurMemcpy(TxPayloadDataPtr + payloadSize, &params->filters[n], copySize);
			payloadSize += copySize;
		}
	}
	return NurApiXchPacket(hNurApi, NUR_CMD_INVENTORYEX, payloadSize, DEF_LONG_TIMEOUT);
}

NUR_API int NURAPICONV NurApiGetInventoryReadConfig(struct NUR_API_HANDLE *hNurApi)
{
	return NurApiXchPacket(hNurApi, NUR_CMD_INVENTORYREAD, 0, DEF_TIMEOUT);
}

int NURAPICONV NurApiSetInventoryReadConfig(struct NUR_API_HANDLE *hNurApi,
											struct NUR_CMD_IRCONFIG_PARAMS *params)
{
	uint16_t payloadSize;
	if (params->active) {
		payloadSize = sizeof(struct NUR_CMD_IRCONFIG_PARAMS);
		nurMemcpy(TxPayloadDataPtr, params, payloadSize);
	} else {
		payloadSize = 1;
		TxPayloadDataPtr[0] = params->active;
	}
	return NurApiXchPacket(hNurApi, NUR_CMD_INVENTORYREAD, payloadSize, DEF_TIMEOUT);
}

int NURAPICONV NurApiClearTags(struct NUR_API_HANDLE *hNurApi)
{
	return NurApiXchPacket(hNurApi, NUR_CMD_CLEARIDBUF, 0, DEF_TIMEOUT);
}

int NURAPICONV NurApiStopContinuous(struct NUR_API_HANDLE *hNurApi)
{
	return NurApiXchPacket(hNurApi, NUR_CMD_STOPALLCONT, 0, DEF_TIMEOUT);
}

int NURAPICONV NurApiSetCustomHoptableEx(struct NUR_API_HANDLE *hNurApi,
										struct NUR_CUSTOMHOP_PARAMS_EX *params)
{
	uint16_t payloadSize;

	if	(params->count == 0 ||
		params->count > NUR_MAX_CUSTOM_FREQS ||
		params->silentTime > 1000 ||
		(params->maxBLF != 160000 && params->maxBLF != 256000 && params->maxBLF != 320000) ||
		(params->Tari !=1 && params->Tari !=2) ||
		params->maxTxLevel > 19 ||
		params->lbtThresh < -90)
		return NUR_ERROR_INVALID_PARAMETER;

	payloadSize = sizeof(struct NUR_CUSTOMHOP_PARAMS_EX);
	payloadSize -= (NUR_MAX_CUSTOM_FREQS*sizeof(uint32_t) - params->count*sizeof(uint32_t));
	if (payloadSize > 0) {
		nurMemcpy(TxPayloadDataPtr, params, payloadSize);
	}
	return NurApiXchPacket(hNurApi, NUR_CMD_CUSTOMHOP_EX, payloadSize, DEF_TIMEOUT);
}

int NURAPICONV NurApiGetCustomHoptableEx(struct NUR_API_HANDLE *hNurApi)
{
	return NurApiXchPacket(hNurApi, NUR_CMD_CUSTOMHOP_EX, 0, DEF_TIMEOUT);
}

int NURAPICONV NurApiSetExtCarrier(struct NUR_API_HANDLE *hNurApi, int32_t on)
{
	int error;
	PacketDwordPos(TxPayloadDataPtr, on, 0);

	error = NurApiXchPacket(hNurApi, NUR_CMD_CARRIER, 4, DEF_TIMEOUT);
	return error;
}

int NURAPICONV NurApiContCarrier(struct NUR_API_HANDLE *hNurApi, int channel)
{
	TxPayloadDataPtr[0] = 0x22;
	TxPayloadDataPtr[1] = ((uint8_t)channel & 0xFF);

	return  NurApiXchPacket(hNurApi, NUR_CMD_CONTCARR, 2, DEF_TIMEOUT);
}

int NURAPICONV NurApiStopContCarrier(struct NUR_API_HANDLE *hNurApi)
{
	TxPayloadDataPtr[0] = 0x88;
	return  NurApiXchPacket(hNurApi, NUR_CMD_CONTCARR, 1, DEF_TIMEOUT);
}

int NURAPICONV NurApiSetConstantChannelIndex(struct NUR_API_HANDLE *hNurApi, uint8_t channelIdx)
{
	TxPayloadDataPtr[0] = (channelIdx & 0xFF);
	return NurApiXchPacket(hNurApi, NUR_CMD_SETCHANNEL, 1, DEF_TIMEOUT);
}

int NURAPICONV NurApiParseTagXPC(struct NUR_IDBUFFER_ENTRY *entry, uint16_t* xpc_w1, uint16_t* xpc_w2)
{
	int xpc_count = 0;

	// check the presence of the XPC_W1
	if ((entry->pc & XPC_W1_MASK) != 0 && entry->epcLen >= 2)
	{
		// OK, there is an XPC, inspect it.
		*xpc_w1 = entry->epcData[0];
		*xpc_w1 <<= 8;
		*xpc_w1 |= entry->epcData[1];

		xpc_count++;
		entry->epcData += 2;
		entry->epcLen -= 2;

		// check the presence of the XPC_W2 i.e. XEB != 0.
		if ((*xpc_w1 & XPC_EXT_MASK) != 0 && entry->epcLen >= 2) {
			*xpc_w2 = entry->epcData[0];
			*xpc_w2 <<= 8;
			*xpc_w2 |= entry->epcData[1];

			xpc_count++;
			entry->epcData += 2;
			entry->epcLen -= 2;
		}
	}

	return xpc_count;
}

#define SZ_META_PREPEND_IR    12

int NURAPICONV ParseIdBuffer(struct NUR_API_HANDLE *hNurApi, pFetchTagsFunction tagFunc, uint8_t *buffer, uint32_t bufferLen, int32_t includeMeta, int32_t includeIrData)
{
	uint32_t pos = 0;
	struct NUR_IDBUFFER_ENTRY entry;
	int received = 0;

	if (includeIrData)
		includeMeta = TRUE;

	nurMemset(&entry, 0, sizeof(entry));

	while (pos < bufferLen)
	{
		// Get tag block length
		uint8_t blockLen = buffer[pos++];

		// Done?
		if (blockLen == 0)
			break;

		// Make sure the whole tag block is within the buffer (malformed/truncated data)
		if (pos + blockLen > bufferLen) {
			LOGIFERROR(NUR_ERROR_INVALID_LENGTH);
			break;
		}

		if (includeMeta)
		{
			if (includeIrData)
			{
				// Need at least the metadata block + antenna id
				if (blockLen < SZ_META_PREPEND_IR + 1) {
					LOGIFERROR(NUR_ERROR_INVALID_LENGTH);
					break;
				}

				// Copy all members at once
				nurMemcpy(&entry, &buffer[pos], SZ_META_PREPEND_IR);
				blockLen -= SZ_META_PREPEND_IR;
				pos += SZ_META_PREPEND_IR;
			}
			else
			{
				// Need at least rssi/scaledRssi/timestamp/freq (8) + pc/channel (3) + antenna id (1)
				if (blockLen < 8 + 3 + 1) {
					LOGIFERROR(NUR_ERROR_INVALID_LENGTH);
					break;
				}

				// Copy: rssi, scaledRssi, timestamp, freq
				entry.dataLen = 0;
				nurMemcpy(&entry, &buffer[pos], 8);
				blockLen -= 8;
				pos += 8;

				// Skip dataLen member

				// Copy: pc, channel
				nurMemcpy(&entry.pc, &buffer[pos], 3);
				blockLen -= 3;
				pos += 3;
			}
		}

		// Copy antenna id
		entry.antennaId = buffer[pos];
		pos++;
		blockLen--;

		if (includeMeta && includeIrData)
		{
			// EPC + data; guard against dataLen exceeding remaining block
			if (blockLen < entry.dataLen) {
				LOGIFERROR(NUR_ERROR_INVALID_LENGTH);
				break;
			}
			entry.epcLen = (blockLen - entry.dataLen);
		}
		else
		{
			// EPC only
			entry.epcLen = blockLen;
		}

		// Set data pointer
		entry.epcData = &buffer[pos];

		// Call tag callback
		if (tagFunc)
		{
			if (tagFunc(hNurApi, &entry) != NUR_SUCCESS) {
				break;
			}
		}

		// Advance to next tag in buffer
		pos += blockLen;
		received++;
	}

	return received;
}

int NURAPICONV NurApiFetchTags(struct NUR_API_HANDLE *hNurApi, int32_t includeMeta, int32_t clearModuleTags, int *tagsReceived, pFetchTagsFunction tagFunc)
{
	int error;
	int parseRet = 0;
	uint16_t payloadSize = 0;

	if (clearModuleTags) {
		TxPayloadDataPtr[0] = 0x1; // Clear id buffer
		payloadSize = 1;
	}

	error = NurApiXchPacket(hNurApi, includeMeta ? NUR_CMD_GETMETABUF : NUR_CMD_GETIDBUF, payloadSize, DEF_TIMEOUT);
	if (error == NUR_SUCCESS)
	{
		parseRet = ParseIdBuffer(hNurApi, tagFunc, hNurApi->resp->rawdata, RxPayloadLen, includeMeta, (RxHeaderPtr->flags & PACKET_FLAG_IRDATA) != 0);
	}

	if (tagsReceived)
		*tagsReceived = parseRet;

	return error;
}

int NURAPICONV NurApiFetchTagAt(struct NUR_API_HANDLE *hNurApi, int32_t includeMeta, int tagNum, pFetchTagsFunction tagFunc)
{
	int error;
	uint16_t payloadSize = 0;

	PacketDword(TxPayloadDataPtr, tagNum, &payloadSize);

	error = NurApiXchPacket(hNurApi, includeMeta ? NUR_CMD_GETMETABUF : NUR_CMD_GETIDBUF, payloadSize, DEF_TIMEOUT);
	if (error == NUR_SUCCESS)
	{
		ParseIdBuffer(hNurApi, tagFunc, hNurApi->resp->rawdata, RxPayloadLen, includeMeta, (RxHeaderPtr->flags & PACKET_FLAG_IRDATA) != 0);
	}

	return error;
}

int NURAPICONV NurApiTraceTag(struct NUR_API_HANDLE *hNurApi, struct NUR_CMD_TRACETAG_PARAMS *params)
{
	int error;
	uint8_t *payloadBuffer = TxPayloadDataPtr;
	uint16_t payloadSize = 0;
	uint8_t maskdataLen;

	// BitLengthToByteLength
	maskdataLen = ((params->maskbitlen / 8) + ((params->maskbitlen % 8) != 0));

	PacketByte(payloadBuffer, params->flags, &payloadSize);
	PacketByte(payloadBuffer, params->bank, &payloadSize);
	if (params->flags & RW_EA1) {
		PacketQword(payloadBuffer, GET_QWORD(params->address64), &payloadSize);
	} else {
		PacketDword(payloadBuffer, GET_DWORD(params->address32), &payloadSize);
	}
	PacketByte(payloadBuffer, params->maskbitlen, &payloadSize);
	PacketBytes(payloadBuffer, params->maskdata, maskdataLen, &payloadSize);

	error = NurApiXchPacket(hNurApi, NUR_CMD_TRACETAG, payloadSize, DEF_TIMEOUT);
	if (error == NUR_ERROR_G2_TAG_RESP)
	{
		error = TranslateTagError(hNurApi->resp->rawdata[0]);
	}

	LOGIFERROR(error);

	if (error == NUR_SUCCESS)
	{
		// Calculate epc data length (guard against short/malformed response)
		hNurApi->resp->tracetag.epcLen = (RxPayloadLen >= 3) ? (uint8_t)(RxPayloadLen - 3) : 0; // - rssi, scaledRssi, antennaID
	}

	return error;
}

#if defined(CONFIG_GENERIC_READ) || defined(CONFIG_GENERIC_WRITE)
static int WriteCommonSingulationBlock(struct NUR_SINGULATED_CMD_PARAMS *params, uint8_t *payloadBuffer, uint16_t *payloadSize)
{
	int hdrSize;

	if (!(params->flags & RW_SEC))
		params->passwd = 0;

	// Common RW
	PacketByte(payloadBuffer, params->flags, payloadSize);
	//PacketDword(payloadBuffer, params->passwd, payloadSize);
	PacketDword(payloadBuffer, GET_DWORD(params->passwd), payloadSize);

	if (params->flags & RW_SBP)
	{
		// Singulation block present
		// Calculate bytes to follow from bit length
		uint16_t maskBytes = (uint16_t)((params->sb.maskbitlen / 8) + ((params->sb.maskbitlen % 8) != 0));

		// Clamp to the mask buffer size: maskbitlen is a uint16_t but maskdata is
		// only NUR_MAX_SELMASK bytes. Without this, a large maskbitlen would read
		// past maskdata and leak adjacent memory into the transmitted packet.
		if (maskBytes > NUR_MAX_SELMASK) {
			RETLOGERROR(NUR_ERROR_INVALID_PARAMETER);
		}

		hdrSize = (params->flags & RW_EA1) ? 11 : 7;
		params->sb.bytestofollow = (uint8_t)(maskBytes + hdrSize);

		PacketByte(payloadBuffer, params->sb.bytestofollow, payloadSize);
		PacketByte(payloadBuffer, params->sb.bank, payloadSize);
		if (params->flags & RW_EA1) {
			PacketQword(payloadBuffer, GET_QWORD(params->sb.address64), payloadSize);
		} else {
			PacketDword(payloadBuffer, GET_DWORD(params->sb.address32), payloadSize);
		}
		PacketWord(payloadBuffer, GET_WORD(params->sb.maskbitlen), payloadSize);
		PacketBytes(payloadBuffer, params->sb.maskdata, maskBytes, payloadSize);
	}

	return NUR_SUCCESS;
}
#endif

#ifdef CONFIG_GENERIC_READ
int NURAPICONV NurApiReadTag(struct NUR_API_HANDLE *hNurApi, struct NUR_CMD_READ_PARAMS *params,
                             uint8_t *rdBuffer, uint16_t rdBufferLen, uint16_t *rdWords)
{
	int error;
	uint8_t *payloadBuffer = TxPayloadDataPtr;
	uint16_t payloadSize = 0;
	uint32_t rdByteCount = params->rb.wordcount * 2;
	struct NUR_READBLOCK *rb = &params->rb;

	if (rdByteCount > 510 || ((rdByteCount & 1) != 0)) {
		RETLOGERROR(NUR_ERROR_INVALID_PARAMETER);
	}
	if (rdBuffer != NULL && rdBufferLen < rdByteCount) {
		RETLOGERROR(NUR_ERROR_INVALID_PARAMETER);
	}

	// Write "Common RW" block and "Singulation" block to payload buffer
	error = WriteCommonSingulationBlock((struct NUR_SINGULATED_CMD_PARAMS*)params, payloadBuffer, &payloadSize);
	if (error != NUR_SUCCESS) {
		RETLOGERROR(error);
	}

	// Read block
	rb->bytestofollow = (params->flags & RW_EA2) ? 10 : 6;

	PacketByte(payloadBuffer, rb->bytestofollow, &payloadSize);
	PacketByte(payloadBuffer, rb->bank, &payloadSize);
	if (params->flags & RW_EA2) {
		PacketQword(payloadBuffer, GET_QWORD(rb->address64), &payloadSize);
	} else {
		PacketDword(payloadBuffer, GET_DWORD(rb->address32), &payloadSize);
	}
	PacketByte(payloadBuffer, rb->wordcount, &payloadSize);

	error = NurApiXchPacket(hNurApi, NUR_CMD_READ, payloadSize, DEF_LONG_TIMEOUT);
	if (error == NUR_ERROR_G2_TAG_RESP)
	{
		error = TranslateTagError(hNurApi->resp->rawdata[0]);
	}

	LOGIFERROR(error);

	if (error == NUR_SUCCESS) {
		uint16_t copyLen = RxPayloadLen;
		if (copyLen > rdBufferLen) {
			copyLen = rdBufferLen;
		}
		if (rdBuffer != NULL) {
			nurMemcpy(rdBuffer, hNurApi->resp->rawdata, copyLen);
		}
		if (rdWords != NULL) {
			*rdWords = copyLen / 2;
		}
	}

	return error;
}
#endif

#ifdef CONFIG_GENERIC_WRITE

int NurApiWriteEPC(struct NUR_API_HANDLE *hNurApi, uint32_t passwd, int32_t secured,
				   uint8_t sBank, uint32_t sAddress, int sMaskBitLength, uint8_t *sMask,
				   uint8_t *newEpcBuffer, uint32_t newEpcBufferLen)
{
	uint8_t wrBuffer[NUR_MAX_EPC_LENGTH + 2];
	uint32_t paddedEpcBufferLen = 0;
	uint16_t pc = 0;

	if (newEpcBufferLen < 2 || newEpcBufferLen > NUR_MAX_EPC_LENGTH || sMaskBitLength > NUR_MAX_SELMASKBITS) {
		RETLOGERROR(NUR_ERROR_INVALID_PARAMETER);
	}

	//Length padding EPC codes to next 16 bit word boundary
	paddedEpcBufferLen = ((newEpcBufferLen * 8) + 15)/16*2;
	nurMemset(wrBuffer, 0, paddedEpcBufferLen);

	// Set EPC length in words
	pc = (uint16_t)((paddedEpcBufferLen/2) << 11);

	// Add PC (big endian)
	PacketWordPos(wrBuffer, NUR_HTONS(pc), 0);

	// Add EPC
	nurMemcpy(&wrBuffer[2], newEpcBuffer, newEpcBufferLen);

	if ((newEpcBufferLen % 2) != 0) {
		return NUR_ERROR_NOT_WORD_BOUNDARY;
	}

	return NurApiWriteSingulatedTag32(hNurApi,passwd, secured, sBank, sAddress, sMaskBitLength, sMask, NUR_BANK_EPC, 1, paddedEpcBufferLen + 2, wrBuffer);
}

int NURAPICONV NurApiWriteEPCByEPC(struct NUR_API_HANDLE *hNurApi, uint32_t passwd, int32_t secured, uint8_t *epcBuffer, uint32_t epcBufferLen, uint8_t *newEpcBuffer, uint32_t newEpcBufferLen)
{
	return NurApiWriteEPC(hNurApi,passwd, secured, NUR_BANK_EPC, 32, epcBufferLen*8, epcBuffer,newEpcBuffer, newEpcBufferLen);
}

int NURAPICONV NurApiWriteTagByEPC(struct NUR_API_HANDLE *hNurApi, uint32_t passwd, int32_t secured,
							  uint8_t *epcBuffer, uint32_t epcBufferLen,
							  uint8_t wrBank, uint32_t wrAddress, int wrByteCount, uint8_t *wrBuffer)
{
	return NurApiWriteSingulatedTag32(hNurApi, passwd, secured, NUR_BANK_EPC, 32, epcBufferLen*8, epcBuffer, wrBank, wrAddress, wrByteCount, wrBuffer);
}

int NURAPICONV NurApiWriteSingulatedTag32(struct NUR_API_HANDLE *hNurApi, uint32_t passwd, int32_t secured,
							  uint8_t sBank, uint32_t sAddress, int sMaskBitLength, uint8_t *sMask,
							  uint8_t wrBank, uint32_t wrAddress, int wrByteCount, uint8_t *wrBuffer)
{
	int error;
	int wrWordCount = 0;
	struct NUR_CMD_WRITE_PARAMS wrParams;

	//printf("NurApiWriteSingulatedTag32 Bank=%x sAddress=%x maskBitLen=%d wrBank=%x wrAddr=%x wrByteCnt=%d\n",sBank,sAddress,sMaskBitLength,wrBank,wrAddress,wrByteCount);

	nurMemset(&wrParams, 0, sizeof(wrParams));

	if (wrByteCount > 244 || sMaskBitLength > NUR_MAX_SELMASKBITS) {
		return NUR_ERROR_INVALID_PARAMETER;
	}

	if ((wrByteCount % 2) != 0) {
		return NUR_ERROR_NOT_WORD_BOUNDARY;
	}

	if (sMaskBitLength > 0 && sMaskBitLength <= NUR_MAX_SELMASKBITS && sMask != NULL)
	{
		uint32_t byteLen = (sMaskBitLength / 8) + ((sMaskBitLength % 8) != 0);

		wrParams.flags |= RW_SBP;
		wrParams.sb.address32 = sAddress;
		wrParams.sb.bank = sBank;
		wrParams.sb.maskbitlen = (uint16_t)sMaskBitLength;
		nurMemcpy(wrParams.sb.maskdata, sMask, byteLen);
	}


	wrWordCount = wrByteCount / 2;

	wrParams.wb.address32 = wrAddress;
	wrParams.wb.bank = wrBank;
	wrParams.wb.wordcount = (uint8_t)wrWordCount;
	nurMemcpy(wrParams.wb.data, wrBuffer, wrWordCount*2);

	if (secured)
	{
		wrParams.flags |= RW_SEC;
		wrParams.passwd = passwd;
	}

	error=NurApiWriteTag(hNurApi,&wrParams);
	return error;
}


int NURAPICONV NurApiWriteTag(struct NUR_API_HANDLE *hNurApi, struct NUR_CMD_WRITE_PARAMS *params)
{
	int error;
	uint8_t *payloadBuffer = TxPayloadDataPtr;
	uint16_t payloadSize = 0;
	int hdrSize = (params->flags & RW_EA2) ? 10 : 6;
	struct NUR_WRITEBLOCK *wb = &params->wb;

	// bytestofollow (header + data) is one byte
	if (wb->wordcount < 1 || wb->wordcount > (255 - hdrSize) / 2) {
		return NUR_ERROR_INVALID_PARAMETER;
	}

	// Write "Common RW" block and "Singulation" block to payload buffer
	error = WriteCommonSingulationBlock((struct NUR_SINGULATED_CMD_PARAMS*)params, payloadBuffer, &payloadSize);
	if (error != NUR_SUCCESS) {
		RETLOGERROR(error);
	}

	// Write block
	// Calculate bytes to follow from word count
	wb->bytestofollow = (uint8_t)(wb->wordcount * 2 + hdrSize);

	PacketByte(payloadBuffer, wb->bytestofollow, &payloadSize);
	PacketByte(payloadBuffer, wb->bank, &payloadSize);
	if (params->flags & RW_EA2) {
		PacketQword(payloadBuffer, GET_QWORD(wb->address64), &payloadSize);
	} else {
		PacketDword(payloadBuffer, GET_DWORD(wb->address32), &payloadSize);
	}
	PacketByte(payloadBuffer, wb->wordcount, &payloadSize);
	PacketBytes(payloadBuffer, wb->data, wb->bytestofollow - hdrSize, &payloadSize);

	error = NurApiXchPacket(hNurApi, NUR_CMD_WRITE, payloadSize, DEF_LONG_TIMEOUT);
	if (error == NUR_ERROR_G2_TAG_RESP)
	{
		error = TranslateTagError(hNurApi->resp->rawdata[0]);
	}
	LOGIFERROR(error);
	return error;
}

int NURAPICONV NurApiSetLockRaw(struct NUR_API_HANDLE *hNurApi, struct NUR_CMD_LOCK_PARAMS *params)
{
	int error;
	uint8_t* payloadBuffer = TxPayloadDataPtr;
	uint16_t payloadSize = 0;
	struct NUR_LOCKBLOCK *lb = &params->lb;

	// Write "Common RW" block and "Singulation" block to payload buffer
	error = WriteCommonSingulationBlock((struct NUR_SINGULATED_CMD_PARAMS*)params, payloadBuffer, &payloadSize);
	if (error != NUR_SUCCESS) {
		RETLOGERROR(error);
	}

	// Lock block
	lb->bytestofollow = 4;

	PacketByte(payloadBuffer, lb->bytestofollow, &payloadSize);
	PacketWord(payloadBuffer, lb->mask, &payloadSize);
	PacketWord(payloadBuffer, lb->action, &payloadSize);

	error = NurApiXchPacket(hNurApi, NUR_CMD_LOCK, payloadSize, DEF_LONG_TIMEOUT);
	if (error == NUR_ERROR_G2_TAG_RESP)
	{
		error = TranslateTagError(hNurApi->resp->rawdata[0]);
	}
	LOGIFERROR(error);
	return error;
}

int NURAPICONV NurApiKillTag(struct NUR_API_HANDLE *hNurApi, struct NUR_CMD_KILL_PARAMS *params)
{
	int error;
	uint8_t* payloadBuffer = TxPayloadDataPtr;
	uint16_t payloadSize = 0;

	// Write "Common RW" block and "Singulation" block to payload buffer
	error = WriteCommonSingulationBlock((struct NUR_SINGULATED_CMD_PARAMS*)params, payloadBuffer, &payloadSize);
	if (error != NUR_SUCCESS) {
		RETLOGERROR(error);
	}

	error = NurApiXchPacket(hNurApi, NUR_CMD_KILL, payloadSize, DEF_LONG_TIMEOUT);
	if (error == NUR_ERROR_G2_TAG_RESP)
	{
		error = TranslateTagError(hNurApi->resp->rawdata[0]);
	}
	LOGIFERROR(error);
	return error;
}

int NURAPICONV NurApiPermalock(struct NUR_API_HANDLE *hNurApi, struct NUR_CMD_PERMALOCK_PARAM *params)
{
	int error;
	uint8_t *payloadBuffer = TxPayloadDataPtr;
	uint16_t payloadSize = 0;

	int btf = 0;

	struct NUR_PERMALOCKBLOCK* plb = &params->plb;

	/* R/L, bank, addr (4), range */
	btf = 1 + 1 + 4 + 1;
	if (plb->lock)
		btf += plb->range * sizeof(uint16_t);	/* Add for write (set lock). */

	// Sent as one byte
	if (btf > 255) {
		RETLOGERROR(NUR_ERROR_INVALID_PARAMETER);
	}

	// Write "Common RW" block and "Singulation" block to payload buffer
	error = WriteCommonSingulationBlock((struct NUR_SINGULATED_CMD_PARAMS*)params, payloadBuffer, &payloadSize);
	if (error != NUR_SUCCESS) {
		RETLOGERROR(error);
	}

	PacketByte(payloadBuffer, btf, &payloadSize);
	PacketByte(payloadBuffer, plb->lock ? 1 : 0, &payloadSize);
	PacketByte(payloadBuffer, plb->bank, &payloadSize);
	PacketDword(payloadBuffer, plb->addr, &payloadSize);
	PacketByte(payloadBuffer, plb->range, &payloadSize);

	if (plb->lock && plb->range > 0)
		PacketBytes(payloadBuffer, plb->wMask, plb->range * sizeof(uint16_t), &payloadSize);

	error = NurApiXchPacket(hNurApi, NUR_CMD_PERMALOCK, payloadSize, DEF_LONG_TIMEOUT);
	if (error == NUR_ERROR_G2_TAG_RESP)
	{
		error = TranslateTagError(hNurApi->resp->rawdata[0]);
	}
	LOGIFERROR(error);
	return error;
}
#endif

int NURAPICONV NurApiScanSingle(struct NUR_API_HANDLE *hNurApi, uint16_t timeout)
{
	int error;

	PacketWordPos(TxPayloadDataPtr, timeout, 0);
	error = NurApiXchPacket(hNurApi, NUR_CMD_SCANSINGLE, 2, timeout + 1000);
	if (error == NUR_ERROR_G2_TAG_RESP)
	{
		// Tag error
		error = TranslateTagError(hNurApi->resp->rawdata[0]);
	}
	LOGIFERROR(error);

	if (error == NUR_SUCCESS)
	{
		// Calculate epc data length, guarding against short/malformed response
		hNurApi->resp->scansingle.epcLen = (RxPayloadLen >= 3) ? (uint8_t)(RxPayloadLen - 3) : 0;
	}
	return error;
}

int NURAPICONV NurApiTuneAntenna(struct NUR_API_HANDLE *hNurApi, int antenna, int32_t wideTune, int32_t bSaveResults, int *dBmResults)
{
	int error, i;
	struct NUR_CMD_TUNECOMMANDPARAM *cmd = (struct NUR_CMD_TUNECOMMANDPARAM *)TxPayloadDataPtr;
	struct NUR_CMD_TUNEANTENNA_RESP *resp;

	cmd->type = wideTune ? 2 : 0;
	cmd->antenna = antenna;
	cmd->band = (uint32_t)-1;	/* All */
	cmd->userSave = bSaveResults ? 1 : 0;
	cmd->goodEnough = -100;
	nurMemset((void *)cmd->code, 0, PRODUCTION_TUNE_MAGICLEN);

	error = NurApiXchPacket(hNurApi, NUR_CMD_TUNEANTENNA, sizeof(*cmd), 25000);
	LOGIFERROR(error);

	if (error == NUR_SUCCESS)
	{
		if (dBmResults!=NULL)
		{
			if (hNurApi->respLen < sizeof(struct NUR_CMD_TUNEANTENNA_RESP))
				RETLOGERROR(NUR_ERROR_INVALID_LENGTH);

			resp = (struct NUR_CMD_TUNEANTENNA_RESP *)hNurApi->resp->rawdata;
			for (i=0; i<NR_TUNEBANDS; i++)
				*dBmResults++ = resp->bands[i].dBm;
		}
	}
	return error;
}

int NURAPICONV NurApiSetGPIOConfig(struct NUR_API_HANDLE *hNurApi, struct NUR_CMD_CONFIGGPIO_PARAMS *gpioParams)
{
	uint32_t dwSize = 1; // flags
	int i, gpioFlag = 1;

	for (i=0; i<NUR_MAX_GPIO; i++)
	{
		if (gpioFlag & gpioParams->flags) {
			dwSize += sizeof(struct NUR_GPIO_SETUP);
		}
		gpioFlag <<= 1;
	}

	nurMemcpy(TxPayloadDataPtr, gpioParams, dwSize);
	return NurApiXchPacket(hNurApi, NUR_CMD_CONFIGGPIO, (uint16_t)dwSize, DEF_TIMEOUT);
}

int NURAPICONV NurApiGetGPIOConfig(struct NUR_API_HANDLE *hNurApi)
{
	return NurApiXchPacket(hNurApi, NUR_CMD_CONFIGGPIO, 0, DEF_TIMEOUT);
}

int NURAPICONV NurApiSetGPIOStatus(struct NUR_API_HANDLE *hNurApi, int gpio, int32_t state)
{
	int error;
	uint32_t dwSize;
	struct NUR_CMD_SETGPIO_PARAMS *setState = (struct NUR_CMD_SETGPIO_PARAMS *)TxPayloadDataPtr;

	setState->flags = (1<<gpio);
	setState->state.state = (uint8_t)state;

	dwSize = sizeof(setState->flags) + sizeof(setState->state);

	error = NurApiXchPacket(hNurApi, NUR_CMD_SETGPIO, (uint16_t)dwSize, DEF_TIMEOUT);
	if (error==NUR_NO_ERROR)
	{
		if (state != hNurApi->resp->gpioset.state.state) {
			error = NUR_ERROR_INVALID_PARAMETER;
		}
	}

	return error;
}

int NURAPICONV NurApiGetGPIOStatus(struct NUR_API_HANDLE *hNurApi, int gpio)
{
	struct NUR_CMD_GETGPIO_PARAMS *getState = (struct NUR_CMD_GETGPIO_PARAMS *)TxPayloadDataPtr;
	getState->flags = (1<<gpio);
	return NurApiXchPacket(hNurApi, NUR_CMD_GETGPIO, sizeof(*getState), DEF_TIMEOUT);
}

int NURAPICONV NurApiEnterBoot(struct NUR_API_HANDLE *hNurApi)
{
	return NurApiXchPacket(hNurApi, NUR_CMD_ENTERBOOT, 0, DEF_TIMEOUT);
}

int NURAPICONV NurApiModuleRestart(struct NUR_API_HANDLE *hNurApi)
{
	return NurApiXchPacket(hNurApi, NUR_CMD_RESTART, 0, DEF_TIMEOUT);
}

int NURAPICONV NurApiGetAntennaMap(struct NUR_API_HANDLE *hNurApi, struct NUR_ANTENNA_MAPPING *antennaMap, uint8_t *nrMappings, uint8_t maxnMappings)
{
	int error;
	uint8_t *ptData, *ptDataEnd, antCount;
	struct NUR_ANTMAP_RESP *pMapResp;

	error = NurApiXchPacket(hNurApi, NUR_CMD_ANTENNAMAP, 0, DEF_TIMEOUT);
	if (error == NUR_NO_ERROR) {
		ptData = hNurApi->resp->rawdata;
		ptDataEnd = hNurApi->resp->rawdata + hNurApi->respLen;
		antCount = *(ptData++);

		if (hNurApi->respLen < 6 || antCount < 1 || antCount > NUR_MAX_ANTENNAS_EX) {
			return NUR_ERROR_INVALID_PACKET;
		}
		if (maxnMappings < antCount) {
			antCount = maxnMappings;
		}

		pMapResp = (struct NUR_ANTMAP_RESP *)(ptData);
		for (uint8_t ant_i = 0; ant_i < antCount; ++ant_i) {
			// Make sure the entry header (antennaId + nameLen) is within the response
			if ((uint8_t *)pMapResp + 2 > ptDataEnd) {
				return NUR_ERROR_INVALID_PACKET;
			}
			if ( pMapResp->nameLen > NUR_MAX_MAPPINGLEN ) {
				return NUR_ERROR_INVALID_PACKET;
			}
			// Make sure the name bytes are within the response
			if ((uint8_t *)pMapResp + 2 + pMapResp->nameLen > ptDataEnd) {
				return NUR_ERROR_INVALID_PACKET;
			}

			antennaMap[ant_i].antennaId = pMapResp->antennaId;
			nurMemset( antennaMap[ant_i].name, 0, NUR_MAX_MAPPINGLEN + 1 );
			nurMemcpy( antennaMap[ant_i].name, pMapResp->name, pMapResp->nameLen );

			ptData += 2 + pMapResp->nameLen;
			pMapResp = (struct NUR_ANTMAP_RESP *)ptData;
		}

		*nrMappings = antCount;
	}

	LOGIFERROR(error);
	return error;
}

int NURAPICONV NurApiGetMode(struct NUR_API_HANDLE *hNurApi, char *mode)
{
	int error = NurApiXchPacket(hNurApi, NUR_CMD_GETMODE, 0, DEF_TIMEOUT);
	if (error == NUR_SUCCESS) {
		*mode = hNurApi->resp->mode.type;
	}
	return error;
}

static const uint32_t crc32Table[256] = {
	0x00000000, 0x77073096, 0xee0e612c, 0x990951ba,
	0x076dc419, 0x706af48f, 0xe963a535, 0x9e6495a3,
	0x0edb8832, 0x79dcb8a4, 0xe0d5e91e, 0x97d2d988,
	0x09b64c2b, 0x7eb17cbd, 0xe7b82d07, 0x90bf1d91,
	0x1db71064, 0x6ab020f2, 0xf3b97148, 0x84be41de,
	0x1adad47d, 0x6ddde4eb, 0xf4d4b551, 0x83d385c7,
	0x136c9856, 0x646ba8c0, 0xfd62f97a, 0x8a65c9ec,
	0x14015c4f, 0x63066cd9, 0xfa0f3d63, 0x8d080df5,
	0x3b6e20c8, 0x4c69105e, 0xd56041e4, 0xa2677172,
	0x3c03e4d1, 0x4b04d447, 0xd20d85fd, 0xa50ab56b,
	0x35b5a8fa, 0x42b2986c, 0xdbbbc9d6, 0xacbcf940,
	0x32d86ce3, 0x45df5c75, 0xdcd60dcf, 0xabd13d59,
	0x26d930ac, 0x51de003a, 0xc8d75180, 0xbfd06116,
	0x21b4f4b5, 0x56b3c423, 0xcfba9599, 0xb8bda50f,
	0x2802b89e, 0x5f058808, 0xc60cd9b2, 0xb10be924,
	0x2f6f7c87, 0x58684c11, 0xc1611dab, 0xb6662d3d,
	0x76dc4190, 0x01db7106, 0x98d220bc, 0xefd5102a,
	0x71b18589, 0x06b6b51f, 0x9fbfe4a5, 0xe8b8d433,
	0x7807c9a2, 0x0f00f934, 0x9609a88e, 0xe10e9818,
	0x7f6a0dbb, 0x086d3d2d, 0x91646c97, 0xe6635c01,
	0x6b6b51f4, 0x1c6c6162, 0x856530d8, 0xf262004e,
	0x6c0695ed, 0x1b01a57b, 0x8208f4c1, 0xf50fc457,
	0x65b0d9c6, 0x12b7e950, 0x8bbeb8ea, 0xfcb9887c,
	0x62dd1ddf, 0x15da2d49, 0x8cd37cf3, 0xfbd44c65,
	0x4db26158, 0x3ab551ce, 0xa3bc0074, 0xd4bb30e2,
	0x4adfa541, 0x3dd895d7, 0xa4d1c46d, 0xd3d6f4fb,
	0x4369e96a, 0x346ed9fc, 0xad678846, 0xda60b8d0,
	0x44042d73, 0x33031de5, 0xaa0a4c5f, 0xdd0d7cc9,
	0x5005713c, 0x270241aa, 0xbe0b1010, 0xc90c2086,
	0x5768b525, 0x206f85b3, 0xb966d409, 0xce61e49f,
	0x5edef90e, 0x29d9c998, 0xb0d09822, 0xc7d7a8b4,
	0x59b33d17, 0x2eb40d81, 0xb7bd5c3b, 0xc0ba6cad,
	0xedb88320, 0x9abfb3b6, 0x03b6e20c, 0x74b1d29a,
	0xead54739, 0x9dd277af, 0x04db2615, 0x73dc1683,
	0xe3630b12, 0x94643b84, 0x0d6d6a3e, 0x7a6a5aa8,
	0xe40ecf0b, 0x9309ff9d, 0x0a00ae27, 0x7d079eb1,
	0xf00f9344, 0x8708a3d2, 0x1e01f268, 0x6906c2fe,
	0xf762575d, 0x806567cb, 0x196c3671, 0x6e6b06e7,
	0xfed41b76, 0x89d32be0, 0x10da7a5a, 0x67dd4acc,
	0xf9b9df6f, 0x8ebeeff9, 0x17b7be43, 0x60b08ed5,
	0xd6d6a3e8, 0xa1d1937e, 0x38d8c2c4, 0x4fdff252,
	0xd1bb67f1, 0xa6bc5767, 0x3fb506dd, 0x48b2364b,
	0xd80d2bda, 0xaf0a1b4c, 0x36034af6, 0x41047a60,
	0xdf60efc3, 0xa867df55, 0x316e8eef, 0x4669be79,
	0xcb61b38c, 0xbc66831a, 0x256fd2a0, 0x5268e236,
	0xcc0c7795, 0xbb0b4703, 0x220216b9, 0x5505262f,
	0xc5ba3bbe, 0xb2bd0b28, 0x2bb45a92, 0x5cb36a04,
	0xc2d7ffa7, 0xb5d0cf31, 0x2cd99e8b, 0x5bdeae1d,
	0x9b64c2b0, 0xec63f226, 0x756aa39c, 0x026d930a,
	0x9c0906a9, 0xeb0e363f, 0x72076785, 0x05005713,
	0x95bf4a82, 0xe2b87a14, 0x7bb12bae, 0x0cb61b38,
	0x92d28e9b, 0xe5d5be0d, 0x7cdcefb7, 0x0bdbdf21,
	0x86d3d2d4, 0xf1d4e242, 0x68ddb3f8, 0x1fda836e,
	0x81be16cd, 0xf6b9265b, 0x6fb077e1, 0x18b74777,
	0x88085ae6, 0xff0f6a70, 0x66063bca, 0x11010b5c,
	0x8f659eff, 0xf862ae69, 0x616bffd3, 0x166ccf45,
	0xa00ae278, 0xd70dd2ee, 0x4e048354, 0x3903b3c2,
	0xa7672661, 0xd06016f7, 0x4969474d, 0x3e6e77db,
	0xaed16a4a, 0xd9d65adc, 0x40df0b66, 0x37d83bf0,
	0xa9bcae53, 0xdebb9ec5, 0x47b2cf7f, 0x30b5ffe9,
	0xbdbdf21c, 0xcabac28a, 0x53b39330, 0x24b4a3a6,
	0xbad03605, 0xcdd70693, 0x54de5729, 0x23d967bf,
	0xb3667a2e, 0xc4614ab8, 0x5d681b02, 0x2a6f2b94,
	0xb40bbe37, 0xc30c8ea1, 0x5a05df1b, 0x2d02ef8d,
};

uint32_t NURAPICONV NurCRC32(uint32_t crc, const uint8_t *buf, uint32_t len)
{
	crc ^= 0xFFFFFFFF;
	while (len--) {
		crc = (crc >> 8) ^ crc32Table[(crc ^ *buf++) & 0xFF];
	}
	return crc ^ 0xFFFFFFFF;
}

#define NUR_PROGRAM_RETRIES 5

int NURAPICONV NurApiProgramBuffer(struct NUR_API_HANDLE *hNurApi, pProgramProgressFunction prgFn, uint16_t startPage, uint8_t validateCmd, uint8_t *buffer, uint32_t bufferLen)
{
	int error = NUR_SUCCESS;
	uint32_t numPages = 0;
	uint32_t numPagesReminder = 0;
	uint32_t writePos = 0;
	uint32_t pageSize;
	uint32_t i = 0;
	uint16_t currentPage = startPage;
	int writeRetries = NUR_PROGRAM_RETRIES;
	uint32_t appCRC = 0;

	struct NUR_PRGPROGRESS_DATA notificationData;
	struct NUR_CMD_PAGEWRITE_PARAMS *pagewriteParams = (struct NUR_CMD_PAGEWRITE_PARAMS *)TxPayloadDataPtr;
	struct NUR_CMD_APPVALIDATE_PARAMS *appValidateParams = (struct NUR_CMD_APPVALIDATE_PARAMS *)TxPayloadDataPtr;

	numPages = bufferLen / NUR_FLASH_PAGE_SIZE;
	numPagesReminder = bufferLen % NUR_FLASH_PAGE_SIZE;
	if (numPagesReminder > 0)
		numPages++;

	notificationData.error = 0;
	notificationData.totalPages = numPages;
	notificationData.curPage = -1;
	if (prgFn && (*prgFn)(hNurApi, &notificationData) != 0) {
		return NUR_ERROR_NOT_READY;
	}

	while (writePos < bufferLen)
	{
		notificationData.curPage = currentPage - startPage;
		if (prgFn && (*prgFn)(hNurApi, &notificationData) != 0) {
			return NUR_ERROR_NOT_READY;
		}

		pageSize = bufferLen - writePos;
		if (pageSize > NUR_FLASH_PAGE_SIZE)
			pageSize = NUR_FLASH_PAGE_SIZE;

		writeRetries = NUR_PROGRAM_RETRIES;
		while (writeRetries-- > 0) {
			// Build the payload for every attempt: NurApiXchPacket() overwrites the TX buffer with received data
			nurMemcpy(pagewriteParams->data, &buffer[writePos], pageSize);

			if (pageSize < NUR_FLASH_PAGE_SIZE) {
				// Pad with 0xFF
				for (i = pageSize; i < NUR_FLASH_PAGE_SIZE; i++) {
					pagewriteParams->data[i] = 0xFF;
				}
			}

			pagewriteParams->pagetowrite = currentPage;
			pagewriteParams->crc = NurCRC32(0, pagewriteParams->data, NUR_FLASH_PAGE_SIZE);

			// XOR w/ crc
			for (i=0; i<NUR_FLASH_PAGE_SIZE; i += 4) {
				uint32_t dwData = BytesToDword(&pagewriteParams->data[i]);
				dwData = (dwData ^ pagewriteParams->crc);
				PacketDwordPos(pagewriteParams->data, dwData, i);
			}

			error = NurApiXchPacket(hNurApi, NUR_CMD_PAGEWRITE, sizeof(*pagewriteParams), DEF_TIMEOUT);
			// TEST: Simulated write error @ page 100
			/*if (notificationData.curPage == 100 && writeRetries == NUR_PROGRAM_RETRIES)
			{
			error = NUR_ERROR_PAGE_PROGRAM;
			}*/
			if (error == NUR_SUCCESS) {
				break;
			}
		}

		if (error != NUR_SUCCESS) {
			break;
		}

		currentPage++;
		writePos += pageSize;
	}

	if (error == NUR_SUCCESS && validateCmd != 0)
	{
		appCRC = NurCRC32(0, buffer, bufferLen);

		writeRetries = NUR_PROGRAM_RETRIES;
		while (writeRetries-- > 0) {
			appValidateParams->appcrc = appCRC;
			appValidateParams->appsize = bufferLen;
			error = NurApiXchPacket(hNurApi, validateCmd, sizeof(*appValidateParams), DEF_TIMEOUT);
			if (error == NUR_SUCCESS) {
				break;
			}
		}
	}

	if (error != NUR_SUCCESS) {
		notificationData.error = error;
	} else {
		notificationData.curPage = notificationData.totalPages;
	}
	if (prgFn)
		(*prgFn)(hNurApi, &notificationData);

	return error;
}

int NURAPICONV NurApiProgramApp(struct NUR_API_HANDLE *hNurApi, pProgramProgressFunction prgFn, uint8_t *buffer, uint32_t bufferLen)
{
	return NurApiProgramBuffer(hNurApi, prgFn, NUR_APP_FIRST_PAGE, NUR_CMD_APPVALIDATE, buffer, bufferLen);
}

int NURAPICONV NurApiProgramBootloader(struct NUR_API_HANDLE *hNurApi, pProgramProgressFunction prgFn, uint8_t *buffer, uint32_t bufferLen)
{
	return NurApiProgramBuffer(hNurApi, prgFn, NUR_BL_FIRST_PAGE, NUR_CMD_BLVALIDATE, buffer, bufferLen);
}

/*
Unaligned member access.
*/

#if defined(CONFIG_MEMBER_ACCESS)

uint16_t GET_U16(void *wSrc)
{
	uint16_t w;
	uint8_t *b = (uint8_t *)wSrc;
	w = b[1];
	w <<= 8;
	w |= b[0];
	return w;
}

uint32_t GET_U32(void *dwSrc)
{
	uint32_t dw;
	uint8_t *b = (uint8_t *)dwSrc;
	dw = b[3];
	dw <<= 8;
	dw |= b[2];
	dw <<= 8;
	dw |= b[1];
	dw <<= 8;
	dw |= b[0];
	return dw;
}

uint64_t GET_U64(void *qwSrc)
{
	uint64_t qw;
	nurMemcpy(&qw, qwSrc, 8);
	return qw;
}

void SET_U16(void *wDst, void *wSrc)
{
	((uint8_t *)wDst)[0] = ((uint8_t *)wSrc)[0];
	((uint8_t *)wDst)[1] = ((uint8_t *)wSrc)[1];
}

void SET_U32(void *dwDst, void *dwSrc)
{
	((uint8_t *)dwDst)[0] = ((uint8_t *)dwSrc)[0];
	((uint8_t *)dwDst)[1] = ((uint8_t *)dwSrc)[1];
	((uint8_t *)dwDst)[2] = ((uint8_t *)dwSrc)[2];
	((uint8_t *)dwDst)[3] = ((uint8_t *)dwSrc)[3];
}

void SET_U64(void *qwDst, void *qwSrc)
{
	nurMemcpy(qwDst, qwSrc, 8);
}

#endif
