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

#include "NurMicroApi.h"

#ifndef _NURPROTOCOL_H_
#define _NURPROTOCOL_H_ 1

#if defined(__GNUC__) && !defined(NURMICROAPI_ALIGNED)
#define NUR_PACKED __attribute__((packed))
#else
#define NUR_PACKED
#endif

#ifdef __cplusplus
extern "C" {
#endif

/** @defgroup NURPROTO NUR Protocol
 *  Low level protocol functions
 *  @{
 */


/**
 * NUR module basic commands
 */
enum {
	NUR_BASIC_BASE = 1,
	NUR_CMD_PING = NUR_BASIC_BASE,
	NUR_CMD_VERSION,
	NUR_CMD_RESET,
	NUR_CMD_GETMODE,
	NUR_CMD_CLEARIDBUF, //5
	NUR_CMD_GETIDBUF,
	NUR_CMD_GETMETABUF,
	NUR_CMD_GETSYSTEM,
  	NUR_CMD_GETREADERINFO,
  	NUR_CMD_MCUARCH, //10
  	NUR_CMD_DEVCAPS,
  	NUR_CMD_VERSIONEX,
	NUR_CMD_BEEP,
	NUR_CMD_STOPALLCONT,
	NUR_CMD_CONFIGGPIO, //15
	NUR_CMD_GETGPIO,
	NUR_CMD_SETGPIO,
	NUR_CMD_SENSORS,
	NUR_CMD_FACTORYRESET,
	NUR_CMD_RESTART,
	NUR_CMD_GETETHCONFIG,
	NUR_CMD_SETETHCONFIG,
	NUR_CMD_TITLE_SET,
	NUR_CMD_TITLE_GET,
	NUR_CMD_GETFWINFO = 30,
	NUR_BASIC_LAST
};

/**
 * NUR module control commands
 */
enum {
	NUR_CTL_BASE = 0x20,
	NUR_CMD_SETBDR = NUR_CTL_BASE,
	NUR_CMD_ANTIDTRANSLATION,	// WAS CMD_RESERVED3, IN USE SINCE 4.9-L
	NUR_CMD_LOADSETUP2,
	NUR_CMD_INVREADCONFIG,
	NUR_CMD_GETREGIONINFO,
	NUR_CMD_ANTENNAMAP,		// WAS CMD_RESERVED5, IN USE SINCE 4.9-H
	NUR_CMD_RESERVED4,
	NUR_CMD_ANTENNA,		// Applies to USB table reader
	NUR_CMD_STORESETUP,
	NUR_CMD_CUSTOMHOP,
	NUR_CMD_CUSTOMHOP_EX,
	NUR_CMD_DIAG,
	NUR_CMD_HIDCONFIG,
	NUR_CTL_LAST
};

/* NUR_CMD_DIAG sub commands */
enum {
    NUR_CMD_DIAG_GETREPORT = 1,
    NUR_CMD_DIAG_CFG,
    NUR_CMD_DIAG_LAST
};

/* NUR_CMD_HIDCONFIG sub commands */
enum {
	NUR_CMD_HIDCONFIG_CFG = 1,
	NUR_CMD_HIDCONFIG_GETFORMAT,
	NUR_CMD_HIDCONFIG_SETFORMAT,
	NUR_CMD_HIDCONFIG_TEST,
	NUR_CMD_HIDCONFIG_LAST
};

/**
 * NUR module UHF G2 commands
 */
enum {
	NUR_G2_BASE = 0x30,
	NUR_CMD_SCANSINGLE = NUR_G2_BASE,
	NUR_CMD_INVENTORY,
	NUR_CMD_INVENTORYSEL,
	NUR_CMD_READ,
	NUR_CMD_WRITE,
	NUR_CMD_BLWRITE,
	NUR_CMD_LOCK,
	NUR_CMD_KILL,
	NUR_CMD_TRACETAG,
	NUR_CMD_INVENTORYSTREAM,
	NUR_CMD_RESETTARGET,
	NUR_CMD_INVENTORYEX,
	NUR_CMD_CUSTREAD,
	NUR_CMD_CUSTWRITE,
	NUR_CMD_CUSTBLWRITE,
	NUR_CMD_CUSTOMEXCHANGE,
	NUR_CMD_BLKERASE,
	NUR_CMD_INVENTORYREAD,
	NUR_CMD_BLWRITE_EX,
	NUR_CMD_EPCENUM,
	NUR_CMD_PERMALOCK,
	NUR_CMD_TAGTRACKING_STREAM, // Internal stream mode used by NURAPI TagTracking
	NUR_CMD_GEN2V2,		// Operates on sub-commands and their structures.
	NUR_CMD_GEN2X_CFG,
	NUR_G2_LAST
};

/**
 * NUR module proprietary extensions commands
 */
enum {
	NUR_PROPR_BASE = 0x50,
	NUR_NXPCMD_RDPROTECT = NUR_PROPR_BASE,
	NUR_NXPCMD_EAS,
	NUR_NXPCMD_EASALARM,
	NUR_MZ4CMD_QT,
	NUR_NXPCMD_EASALARMSTREAM,
	NUR_BLE_EXT, // NUR_CMD_ACC_EXT
	NUR_EXT,
	NUR_PROPR_LAST
};

/**
 * NUR module test commands
 */
enum {
	NUR_TEST_BASE = 0x60,
	NUR_CMD_GETREFPOWER = NUR_TEST_BASE,
	NUR_CMD_CONTCARR,
	NUR_CMD_CARRIER,
	NUR_CMD_SCANCHANNELS,
	NUR_CMD_RFSETTINGS,
	NUR_CMD_RFRESERVED1,
	NUR_CMD_TUNEANTENNA,
	NUR_CMD_GETREFPOWEREX,
	NUR_CMD_RESERVED2,
	NUR_CMD_RESERVED3,
	NUR_CMD_SETCHANNEL,
	NUR_TEST_LAST
};

/**
 * NUR module bootloader commands
 */
enum {
	NUR_BOOT_BASE = 0x70,
	NUR_CMD_UNLOCKALL = NUR_BOOT_BASE,
	NUR_CMD_PAGEWRITE,
	NUR_CMD_PAGEREAD,
	NUR_CMD_ENTERBOOT,
	NUR_CMD_APPVALIDATE,
	NUR_CMD_QUERYCRC,
	NUR_CMD_PRODUCTION_CFG,
	NUR_CMD_BLVALIDATE,
	NUR_CMD_CRYPTOBYPASS,
	NUR_CMD_SCRATCHDATA,
	NUR_BOOT_LAST
};

/**
 * NUR module notifications
 */
enum {
	NUR_NOTIFY_BOOT = 0x80,
	NUR_NOTIFY_IOCHANGE,
	NUR_NOTIFY_INVENTORY,
	NUR_NOTIFY_TT_INVENTORY,
	NUR_NOTIFY_TRACETAG,
	NUR_NOTIFY_TRIGGERREAD,
	NUR_NOTIFY_HOPEVENT,
	NUR_NOTIFY_DEBUGMSG,
	NUR_NOTIFY_INVENTORYEX,
	NUR_NOTIFY_NXPALARM,
	NUR_NOTIFY_EPCENUM,
	NUR_NOTIFY_EXTIN,
	NUR_NOTIFY_GENERAL,
	NUR_NOTIFY_AUTOTUNE,
	NUR_NOTIFY_WLAN_SEARCH,
	NUR_NOTIFY_DIAG,
	NUR_NOTIFY_BLE_READER,
	NUR_NOTIFY_LAST
};

/**
 * NUR module register commands
 */
enum {
	NUR_REG_BASE = 0x90,
	NUR_CMD_READREG = NUR_REG_BASE,
	NUR_CMD_WRITEREG,
	NUR_CMD_MAKEPERMANENT,
	NUR_CMD_WRITELONG,
	NUR_CMD_REGDUMP,
	NUR_CMD_GENSETUP,
	NUR_CMD_READCONT,
	NUR_CMD_READALL,
	NUR_CMD_NUR3_CAL,
	NUR_CMD_FR_EXT,
	NUR_REG_LAST
};

/*
  Standalone and commands for ethernet Sampo
*/
enum {
	NUR_ETH_BASE = 0xA0,
	NUR_CMD_STANDALONE_GET_1 = NUR_ETH_BASE,
	NUR_CMD_STANDALONE_SET_1,
	NUR_CMD_STANDALONE_GET_2,
	NUR_CMD_STANDALONE_SET_2,
	NUR_CMD_EXTIO,
	NUR_CMD_ETHCLOCK,
	NUR_CMD_ALLOW_NOTIFY,
	NUR_CMD_GET_HCR,
	CMD_GET_BUFFEREDDATA,
	CMD_ACK_BUFFEREDDATA,
	NUR_ETH_LAST
};

/*
  NASS Commands
*/
enum {
	NASS_BASE = 0xB0,
	NASS_DATA = NASS_BASE,
	NASS_LAST
};

// Internal FLASH Page Size: 256 bytes
#define NUR_FLASH_PAGE_SIZE		(256)
// Internal FLASH Page Size: 256/4 uint32_ts
#define NUR_FLASH_PAGE_SIZE_DW	(256/4)

#define ISEL_INVERT (1<<0)
#define ISEL_64ADDR (1<<1)

#define RW_SEC (1<<0)	/**< Tag access flag: use the access password (passwd). */
#define RW_SBP (1<<1)	/**< Tag access flag: select the tag with the singulation block (sb). */
#define RW_EA1 (1<<2)	/**< Tag access flag: 64-bit address in the singulation block. */
#define RW_EA2 (1<<3)	/**< Tag access flag: 64-bit address in the read or write block. */

#define PACKET_FLAG_UNSOL  (1<<0)
#define PACKET_FLAG_IRDATA (1<<1)
#define PACKET_FLAG_ACK    (1<<2)
#define PACKET_FLAG_ECHO1  (1<<7)
#define PACKET_FLAG_ECHO_INTERNAL (1<<9)
#define PACKET_FLAG_ECHO_INTERNAL_EXTERNAL (1<<10)
#define PACKET_FLAG_ECHO   ((1<<11) | PACKET_FLAG_ECHO_INTERNAL_EXTERNAL | PACKET_FLAG_ECHO_INTERNAL)
#define PACKET_FLAG_SEQNUM ((1<<15) | (1<<14) | (1<<13) | (1<<12))

#define NUR_MAX_SENSORS		2
#define NUR_SZ_SENSOR_CONF  2

#define NUR_SENSOR_TAP		(1<<0)
#define NUR_SENSOR_LIGHT	(1<<1)

#define NUR_SENSOR_EVENT_FLAG     (1<<7)
#define NUR_SENSOR_EVENT_MASK     (~(1<<7))
#define NUR_TAP_EVENT_VALUE       0
#define NUR_LIGHT_EVENT_VALUE     1
#define NUR_SENSOR_EVENT_TAP      (SENSOR_EVENT_FLAG | TAP_EVENT_VALUE)
#define NUR_SENSOR_EVENT_LIGHT    (SENSOR_EVENT_FLAG | LIGHT_EVENT_VALUE)

#define NUR_READERINFO_VERSION1		0x52444901

#define NUR_MAX_SERIAL_LENGTH		(16)
#define NUR_MAX_NAME_LENGTH			(16)
#define NUR_MAX_FCCID_LENGTH		(48)
#define NUR_MAX_HWVER_LENGTH		(8)

#define NUR_VARIANT_FLAG_NONE  		            0
#define NUR_VARIANT_FLAG_USB_TABLE            (1<<0)
#define NUR_VARIANT_FLAG_ETH_TABLE	          (1<<1)
#define NUR_VARIANT_FLAG_STIX		              (1<<2)
#define _DO_NOT_USE_NUR_VARIANT_FLAG_ONEWATT_	(1<<3) // Removed
#define _DO_NOT_USE_NUR_VARIANT_FLAG_GRIDANT_	(1<<4) // Removed
#define NUR_VARIANT_FLAG_ONEWATT	            (1<<5)
#define NUR_VARIANT_FLAG_BEAMANT	            (1<<6)
#define NUR_VARIANT_FLAG_MULTIPORT	          (1<<7)
#define NUR_VARIANT_BEAM_READER_EB            (1<<8)
#define NUR_VARIANT_BEAM_READER_EB2	          (1<<9)
#define NUR_VARIANT_AR_LOWGAIN		            (1<<10)
#define NUR_VARIANT_4PORT			                (1<<11)
#define NUR_VARIANT_HAS_TEMPSENSOR            (1<<12)
#define NUR_VARIANT_ZUMTOBEL_READER           (1U<<13)

#define NUR_MAX_SEND_SZ				((2*1024)-1)
#define NUR_MAX_RCV_SZ				((8*1024)-1)

/** Minimum number of bytes to write into a scratch page. */
#define MIN_SCRATCHBYTES	1
/** Maximum number of bytes to write into a scratch page. */
#define MAX_SCRATCHBYTES	256

#define CRYPTO_PERMISSION_LENGTH    32


#ifdef _WIN32
#pragma pack(push, 1)
#endif

struct NUR_HEADER
{
	uint8_t start;
	uint16_t payloadlen;
	uint16_t flags;
	uint8_t checksum;
} NUR_PACKED;

#define PACKET_START    0xA5
#define CS_STARTBYTE    0xFF
#define HDR_SIZE sizeof(struct NUR_HEADER)

/** One tag, as passed to the fetch callback (pFetchTagsFunction). Valid only during the callback: epcData points into the RX buffer. The metadata fields are set only when fetching with includeMeta. */
struct NUR_IDBUFFER_ENTRY
{
	int8_t rssi;	/**< RSSI in dBm. */
	uint8_t scaledRssi;	/**< RSSI scaled to 0-100. */
	uint16_t timestamp;	/**< Time in ms from the start of the inventory command; bit 15 is set if inventory read data was cut to 64 bytes. Tag phase with NUR_OPFLAGS_EN_TAG_PHASE. */
	uint32_t freq;	/**< Frequency in kHz (exact BLF in Hz with NUR_OPFLAGS_EN_EXACT_BLF). */
	uint8_t dataLen;	/**< Bytes of inventory read data after the EPC; 0 without inventory read. */
	uint16_t pc;	/**< Tag PC word. */
	uint8_t channel;	/**< Channel index in the hop table. */
	uint8_t antennaId;	/**< Zero-based ID of the antenna that read the tag with the strongest RSSI. */
	uint8_t epcLen;	/**< EPC length in bytes. */
	/* EPC + associated data */
	uint8_t *epcData;	/**< EPC, followed by dataLen bytes of inventory read data. */
} NUR_PACKED;

/////////////////////////////////////////////////////////////////////////////
// PARAMETERS

struct NUR_CMD_BAUDRATE_PARAMS
{
	uint8_t setting;
} NUR_PACKED;

struct NUR_CMD_PAGEREAD_PARAMS
{
	uint16_t pagetoread;
	uint8_t cPermission[CRYPTO_PERMISSION_LENGTH];
} NUR_PACKED;

struct NUR_CMD_PAGEWRITE_PARAMS
{
	uint16_t pagetowrite;
	uint32_t crc;
	uint8_t data[NUR_FLASH_PAGE_SIZE];
} NUR_PACKED;

struct NUR_CMD_SCRATCHDATA_PARAMS
{
	uint8_t read;
	uint8_t page;
	uint8_t offset;
	uint16_t dataLen;
	uint32_t dwReserved;
	uint8_t data[MIN_SCRATCHBYTES];
} NUR_PACKED;

struct NUR_CMD_APPVALIDATE_PARAMS
{
	uint32_t appsize;
	uint32_t appcrc;
} NUR_PACKED;

struct NUR_CMD_SCANSINGLE_PARAMS
{
	uint16_t timeout;
} NUR_PACKED;

/** Parameters of NurApiInventory(). */
struct NUR_CMD_INVENTORY_PARAMS
{
	uint8_t Q;	/**< Q value 1-15 (2^Q slots per round); 0 = automatic. */
	uint8_t session;	/**< Session, NUR_SESSION_S0 to NUR_SESSION_S3. */
	uint8_t rounds;	/**< Query rounds; 0 = automatic. */
} NUR_PACKED;

/** One Gen2 Select filter of NurApiInventoryEx(). */
struct NUR_CMD_INVENTORYEX_FILTER
{
	uint8_t truncate;	/**< Truncated replies; not supported, use 0. */
	uint8_t target;	/**< Flag the filter changes: NUR_SESSION_S0 to NUR_SESSION_S3, or NUR_SESSION_SL. */
	uint8_t action;	/**< What happens to matching and non-matching tags, a NUR_FACTION_* value. */
	uint8_t bank;	/**< Memory bank the mask is compared with (enum NUR_BANK). */
	uint32_t address;	/**< Bit address of the mask in bank (the EPC starts at bit 32 of the EPC bank). */
	uint8_t maskbitlen;	/**< Mask length in bits. */
	uint8_t maskdata[NUR_MAX_SELMASK];	/**< Mask; only the first (maskbitlen + 7) / 8 bytes are sent. */
} NUR_PACKED;

/** Parameters of NurApiInventoryEx(). */
struct NUR_CMD_INVENTORYEX_PARAMS
{
	uint8_t flags;	/**< Inventory flags; 0 for normal use. */
	uint8_t Q;	/**< Q value 1-15; 0 = automatic. */
	uint8_t session;	/**< Session, NUR_SESSION_S0 to NUR_SESSION_S3. */
	uint8_t rounds;	/**< Query rounds; 0 = automatic. */
	uint16_t transitTime;	/**< Transit time in ms; 0 = not used. */
	uint8_t inventoryTarget;	/**< Queried session flag value, a NUR_INVTARGET_* value. */
	uint8_t inventorySelState;	/**< Which tags are queried by their SL flag, a NUR_SELSTATE_* value. */
	uint8_t filterCount;	/**< Number of used entries in filters, 0 to NUR_MAX_FILTERS. */
	struct NUR_CMD_INVENTORYEX_FILTER filters[NUR_MAX_FILTERS];	/**< Select filters, applied in order before the inventory. */
} NUR_PACKED;

/** Inventory read configuration: NurApiSetInventoryReadConfig() and the result of NurApiGetInventoryReadConfig(). */
struct NUR_CMD_IRCONFIG_PARAMS
{
  uint8_t active;	/**< 1 = on, 0 = off. */
  uint8_t type;	/**< NUR_IR_EPCDATA: EPC and data; NUR_IR_DATAONLY: data only, returned in the EPC field. */
  uint8_t bank;	/**< Memory bank to read (enum NUR_BANK). */
  uint32_t wAddress;	/**< Word address to start reading at. */
  uint8_t wLength;	/**< Number of words to read. */
} NUR_PACKED;

/** Selects the tag a tag access command operates on, when RW_SBP is set in the command's flags. */
struct NUR_SINGULATIONBLOCK
{
	uint8_t bytestofollow;	/**< Set by the API. */
	uint8_t bank;	/**< Memory bank the mask is compared with (enum NUR_BANK). */
	union {
		uint32_t address32;	/**< Bit address of the mask in bank (the EPC starts at bit 32 of the EPC bank). */
		uint64_t address64;	/**< 64-bit bit address, used with the RW_EA1 flag. */
	};
	uint16_t maskbitlen;	/**< Mask length in bits, at most NUR_MAX_SELMASKBITS. */
	uint8_t maskdata[NUR_MAX_SELMASK];	/**< Mask. */
} NUR_PACKED;

/** What NurApiReadTag() reads. */
struct NUR_READBLOCK
{
	uint8_t bytestofollow;	/**< Set by the API. */
	uint8_t bank;	/**< Memory bank to read (enum NUR_BANK). */
	union {
		uint32_t address32;	/**< Word address to start reading at. */
		uint64_t address64;	/**< 64-bit word address, used with the RW_EA2 flag. */
	};
	uint8_t wordcount;	/**< Number of words to read; 0 = to the end of the bank (not supported by all modules). */
} NUR_PACKED;

/** What NurApiWriteTag() writes. */
struct NUR_WRITEBLOCK
{
	uint8_t bytestofollow;	/**< Set by the API. */
	uint8_t bank;	/**< Memory bank to write (enum NUR_BANK). */
	union {
		uint32_t address32;	/**< Word address to start writing at. */
		uint64_t address64;	/**< 64-bit word address, used with the RW_EA2 flag. */
	};
	uint8_t wordcount;	/**< Number of words to write, 1-124 (1-122 with RW_EA2); some modules accept fewer. */
	uint8_t data[255];	/**< Data to write, wordcount * 2 bytes. */
} NUR_PACKED;

struct NUR_WRITEBLOCK_EX
{
	uint8_t bytestofollow;
	uint8_t bank;
	union {
		uint32_t address32;
		uint64_t address64;
	};
	uint8_t wordcount;
	uint8_t blSize;
	uint8_t data[255];
} NUR_PACKED;

/** Gen2 lock payload of NurApiSetLockRaw(). */
struct NUR_LOCKBLOCK
{
	uint8_t bytestofollow;	/**< Set by the API. */
	uint16_t mask;	/**< Areas to change: two bits per area (see NurApiSetLockRaw()). */
	uint16_t action;	/**< New state of each selected area: a NUR_LOCK_* value per two bits. */
} NUR_PACKED;

/** Block permalock of NurApiPermalock(). */
struct NUR_PERMALOCKBLOCK
{
	uint8_t lock;	/**< 0 = read the permalock bits; 1 = permalock the blocks set in wMask (irreversible). */
	uint8_t bank;	/**< Memory bank, normally NUR_BANK_USER. */
	uint32_t addr;	/**< First mask word; each word covers 16 blocks. */
	uint8_t range;	/**< Number of mask words, 1-255 (1-124 when locking). */
	uint16_t wMask[255];	/**< Mask words when locking; the most significant bit is the first block. */
} NUR_PACKED;

/** One antenna ID to name mapping, from NurApiGetAntennaMap(). */
struct NUR_ANTENNA_MAPPING
{
	int antennaId;	/**< Zero-based antenna ID. */
	char name[NUR_MAX_MAPPINGLEN + 1];	/**< Antenna name, NUL-terminated. */
} NUR_PACKED;

struct NUR_SINGULATED_CMD_PARAMS
{
	uint8_t flags;
	uint32_t passwd;
	struct NUR_SINGULATIONBLOCK sb;
} NUR_PACKED;

/** Parameters of NurApiReadTag(). */
struct NUR_CMD_READ_PARAMS
{
	uint8_t flags;	/**< RW_* bits: RW_SEC, RW_SBP, RW_EA1, RW_EA2. */
	uint32_t passwd;	/**< Access password, used with RW_SEC. */

	struct NUR_SINGULATIONBLOCK sb;	/**< Tag selection, used with RW_SBP. */
	struct NUR_READBLOCK rb;	/**< What to read. */
} NUR_PACKED;

/** Parameters of NurApiWriteTag(). */
struct NUR_CMD_WRITE_PARAMS
{
	uint8_t flags;	/**< RW_* bits: RW_SEC, RW_SBP, RW_EA1, RW_EA2. */
	uint32_t passwd;	/**< Access password, used with RW_SEC. */

	struct NUR_SINGULATIONBLOCK sb;	/**< Tag selection, used with RW_SBP. */
	struct NUR_WRITEBLOCK wb;	/**< What to write. */
} NUR_PACKED;

struct NUR_CMD_BLWRITEEX_PARAMS
{
	uint8_t flags;
	uint32_t passwd;

	struct NUR_SINGULATIONBLOCK sb;
	struct NUR_WRITEBLOCK_EX wbe;
} NUR_PACKED;

struct NUR_CMD_BLKERASE_PARAMS
{
	uint8_t flags;
	uint32_t passwd;

	struct NUR_SINGULATIONBLOCK sb;
	struct NUR_READBLOCK erb;
} NUR_PACKED;

/** Parameters of NurApiSetLockRaw(). */
struct NUR_CMD_LOCK_PARAMS
{
	uint8_t flags;	/**< RW_SEC to use passwd and RW_SBP to select the tag. */
	uint32_t passwd;	/**< Access password, used with RW_SEC; needed if the tag has a non-zero one. */

	struct NUR_SINGULATIONBLOCK sb;	/**< Tag selection, used with RW_SBP. */
	struct NUR_LOCKBLOCK lb;	/**< Lock payload. */
} NUR_PACKED;

/** Parameters of NurApiPermalock(). */
struct NUR_CMD_PERMALOCK_PARAM
{
	uint8_t flags;	/**< RW_* bits: RW_SEC, RW_SBP, RW_EA1. */
	uint32_t passwd;	/**< Access password, used with RW_SEC. */

	struct NUR_SINGULATIONBLOCK sb;	/**< Tag selection, used with RW_SBP. */
	struct NUR_PERMALOCKBLOCK plb;	/**< Blocks to read or lock. */
} NUR_PACKED;

/** Parameters of NurApiKillTag(). */
struct NUR_CMD_KILL_PARAMS
{
	uint8_t flags;	/**< RW_SEC (needed) and RW_SBP to select the tag. */
	uint32_t passwd;	/**< Kill password; must be non-zero. */

	struct NUR_SINGULATIONBLOCK sb;	/**< Tag selection, used with RW_SBP. */
} NUR_PACKED;

struct NUR_NXP_PARAMS
{
	uint8_t flags;
	uint32_t passwd;
	int32_t set;

	struct NUR_SINGULATIONBLOCK sb;
} NUR_PACKED;

struct NUR_MONZAQTPARAMS
{
	uint8_t flags;
	uint32_t passwd;
	int32_t write;
	// N/ for the time being.
	//int32_t persist;
	int32_t reduce;
	int32_t pubmem;
	struct NUR_SINGULATIONBLOCK sb;
} NUR_PACKED;

/** Parameters of NurApiTraceTag(). */
struct NUR_CMD_TRACETAG_PARAMS
{
	uint8_t flags;	/**< NUR_TRACETAG_* bits, and RW_EA1 for a 64-bit address. */
	uint8_t bank;	/**< Memory bank the mask is compared with (enum NUR_BANK). */
	union {
		uint32_t address32;	/**< Bit address of the mask in bank. */
		uint64_t address64;	/**< 64-bit bit address, used with RW_EA1. */
	};
	uint8_t maskbitlen;	/**< Mask length in bits, at most 255. */
	uint8_t maskdata[NUR_MAX_SELMASK];	/**< Mask. */
} NUR_PACKED;

struct NUR_CMD_PRODUCTION_CFG_PARAMS
{
	uint32_t programmingCode;
	uint32_t configFlags;
	uint8_t serialLength;
	uint8_t serial[NUR_MAX_SERIAL_LENGTH];
	uint8_t altSerialLength;
	uint8_t altSerial[NUR_MAX_SERIAL_LENGTH];
	uint8_t nameLength;
	uint8_t name[NUR_MAX_NAME_LENGTH];
	uint8_t fccIDLength;
	uint8_t fccId[NUR_MAX_FCCID_LENGTH];
} NUR_PACKED;

struct NUR_CMD_PRODUCTION_CFG_PARAMS2
{
	uint32_t programmingCode;
	uint32_t configFlags;
	uint8_t serialLength;
	uint8_t serial[NUR_MAX_SERIAL_LENGTH];
	uint8_t altSerialLength;
	uint8_t altSerial[NUR_MAX_SERIAL_LENGTH];
	uint8_t nameLength;
	uint8_t name[NUR_MAX_NAME_LENGTH];
	uint8_t fccIDLength;
	uint8_t fccId[NUR_MAX_FCCID_LENGTH];
	uint8_t hwVerLength;
	uint8_t hwVer[NUR_MAX_HWVER_LENGTH];
} NUR_PACKED;

struct NUR_CMD_SENSORS_PARAMS
{
	uint8_t flags;
	uint8_t config[NUR_MAX_SENSORS * NUR_SZ_SENSOR_CONF];
} NUR_PACKED;

/** Settings of one GPIO pin. */
struct NUR_GPIO_SETUP
{
	uint8_t enabled;	/**< Non-zero if the pin is used. */
	uint8_t type;	/**< Pin function, a NUR_GPIO_TYPE_* value. */
	uint8_t edge;	/**< When the action triggers, a NUR_GPIO_EDGE_* value. */
	uint8_t action;	/**< What a change does, a NUR_GPIO_ACT_* value. */
} NUR_PACKED;

/** GPIO configuration: NurApiSetGPIOConfig() and the result of NurApiGetGPIOConfig(). */
struct NUR_CMD_CONFIGGPIO_PARAMS
{
	uint8_t flags;	/**< Bit n selects GPIO n. */
	struct NUR_GPIO_SETUP config[NUR_MAX_GPIO];	/**< Settings of the selected GPIOs, packed from config[0] in increasing GPIO order. */
} NUR_PACKED;

struct NUR_GPIO_SETSTATE
{
	uint8_t state;
} NUR_PACKED;

struct NUR_CMD_SETGPIO_PARAMS
{
	uint8_t flags;
	union {
		struct NUR_GPIO_SETSTATE state;
		struct NUR_GPIO_SETSTATE states[NUR_MAX_GPIO];
	};
} NUR_PACKED;

struct NUR_CMD_GETGPIO_PARAMS
{
	uint8_t flags;
} NUR_PACKED;

struct NUR_SETUPLOAD_PARAMS
{
	uint16_t flags;
	uint8_t regionId;
	uint32_t linkfreq;
	uint8_t miller;
	uint8_t txLevel;
	uint8_t modulation;
} NUR_PACKED;

/**
 * Tag RSSI filter.
 * @sa NurApiGetModuleSetup(), NurApiSetModuleSetup()
 */
struct NUR_RSSI_FILTER
{
	int8_t min; /**< Minimum accepted RSSI in dBm. Use 0 to disable filtering. */
	int8_t max; /**< Maximum accepted RSSI in dBm. Use 0 to disable filtering. */
} NUR_PACKED;

/**
 * Module's autotune setup. Supported from FW 5.0-A in L2 module.
 *
 * @sa AUTOTUNE_MODE_ENABLE, AUTOTUNE_MODE_THRESHOLD_ENABLE
*/
struct NUR_AUTOTUNE_SETUP
{
	uint8_t mode;			/**< Autotune mode setting, bits: @sa AUTOTUNE_MODE_ENABLE, AUTOTUNE_MODE_THRESHOLD_ENABLE. */
	int8_t threshold_dBm;	/**< Low level threshold in dBm. Do autotune if current reflected power worse than 'threshold_dBm' */
} NUR_PACKED;

/** Module settings: NurApiSetModuleSetup() and the result of NurApiGetModuleSetup(). Each field has a NUR_SETUP_* flag; flags tells which fields are valid. */
struct NUR_CMD_LOADSETUP_PARAMS
{
	uint32_t flags;	/**< NUR_SETUP_* bits of the valid fields. */
	uint32_t linkFreq;	/**< Backscatter link frequency in Hz: 160000, 256000 or 320000. */
	uint8_t rxDecoding;	/**< Tag data encoding, a NUR_RXDECODING_* value (FM0, Miller-2, -4 or -8). */
	uint8_t txLevel;	/**< TX level: 0 is the maximum power; each step lowers it by txAttnStep dB (device caps). */
	uint8_t txModulation;	/**< NUR_TXMODULATION_ASK or NUR_TXMODULATION_PRASK. */
	uint8_t regionId;	/**< Region, a NUR_REGIONID_* value. */
	uint8_t inventoryQ;	/**< Default Q; 0 = automatic. */
	uint8_t inventorySession;	/**< Default session, NUR_SESSION_S0 to NUR_SESSION_S3. */
	uint8_t inventoryRounds;	/**< Default query rounds; 0 = automatic. */
	uint8_t antennaMask;	/**< Enabled antennas 1-4 (NUR_ANTENNAMASK_* bits); prefer antennaMaskEx. */
	uint16_t scanSingleTriggerTimeout;	/**< Timeout of the GPIO-triggered single scan, in ms. */
	uint16_t inventoryTriggerTimeout;	/**< Timeout of the GPIO-triggered inventory, in ms. */
	uint8_t selectedAntenna;	/**< Zero-based antenna ID for single-antenna use, or NUR_ANTENNAID_AUTOSELECT. */
	uint32_t opFlags;	/**< NUR_OPFLAGS_* bits, e.g. to enable notifications. */
	uint8_t inventoryTarget;	/**< Default queried session flag, a NUR_INVTARGET_* value. */
	uint8_t inventoryEpcLength;	/**< EPC length filter in bytes; 0xFF reports tags of any EPC length. */
	struct NUR_RSSI_FILTER readRssiFilter;	/**< RSSI limits for tag reads. */
	struct NUR_RSSI_FILTER writeRssiFilter;	/**< RSSI limits for tag writes. */
	struct NUR_RSSI_FILTER inventoryRssiFilter;	/**< RSSI limits for inventory. */

	uint16_t readTO;	/**< Tag read timeout in ms. */
	uint16_t writeTO;	/**< Tag write timeout in ms. */
	uint16_t lockTO;	/**< Tag lock timeout in ms. */
	uint16_t killTO;	/**< Tag kill timeout in ms. */

	/** Defines how the periodic auto-inventory power saving is configured.
	 * When in use, reader will be power save mode while no tags in view.
	 */
	uint16_t periodSetup;

	/** DEPRECATED! Per antenna specific power levels. Use antPowerEx instead. */
	uint8_t antPower[NUR_MAX_ANTENNAS];

	/** Modify power levels' offset values (-1, 0, 1) NOTE: First entry in array used for all antennas! Rest of the entries are discarded. */
	int8_t powerOffset[NUR_MAX_ANTENNAS];

	/** Bitmask of enabled antennas, support up to 32 antennas. Value 0x1 - 0xFFFFFFFF.
	 * Example: Value 0x4 means that only antenna 3 is enabled.
	 * Example: Value 0x30300 means that antennas 9,10,17,18 are enabled.
	 */
	uint32_t antennaMaskEx;

	/** Runtime auto tuning settings. */
	struct NUR_AUTOTUNE_SETUP autotune;

	/** Per antenna specific tx levels. Array of the per antenna tx level values. Range is 0..19; Defaults to -1. If set to -1 default tx level is used from the module setup. */
	int8_t antPowerEx[NUR_MAX_ANTENNAS_EX];

	/** The receiver sensitivity field. 0 = Nominal, 1 = Low, 2 = High */
	uint8_t rxSensitivity;

	// ADDED NUR2 7.0
	uint8_t rfProfile;	/**< RF profile, a NUR_RF_PROFILE_* value (NUR2 firmware 7.0 and later). */

	// ADDED NUR2 7.5, NanoNur 10.2
	uint16_t toSleepTime;	/**< Idle time before the module sleeps, 0 = never (needs NUR_DC_SLEEP). */
} NUR_PACKED;

struct NUR_CMD_BEEP_PARAMS
{
	uint32_t freq;
	uint32_t time;
	uint8_t duty;
} NUR_PACKED;

struct NUR_CMD_RESETTARGET_PARAMS
{
	uint8_t session;
	uint8_t targetIsA;
} NUR_PACKED;

#define NUR_CMD_CUSTOMHOP_PARAMS	NUR_CUSTOMHOP_PARAMS

struct NUR_CMD_ETHDEV_PARAMS
{
	uint8_t titleLength;
	uint8_t title[32];
	uint8_t mask[4];	//Subnet mask (used in static IP mode)
	uint8_t gw[4];		//Gateway	(used in static IP)
	uint8_t addrType; //Address type 0=DHCP(default) 1=STATIC
	uint8_t staticip[4];
	uint8_t serverPort[2];
	uint8_t hostmode;	 //Mode: 0=Server (default) 1=Client
	uint8_t hostip[4]; //Client host IP (if Mode=Client)
	uint8_t hostPort[2];	//Client mode port (if Mode=Client)
	uint8_t reserved[8]; //For future usage
} NUR_PACKED;

struct NUR_CMD_EPCENUMPARAM
{
	uint8_t ant;			/* Selected antenna */
	uint8_t twAddr;		/* Word address of the TID data i.e. where to read the TID info */
	uint8_t twLen;			/* TID data word length. */
	uint8_t useBlWrite;	/* Block write type if any: 0 = no, 1 = one word, 2 = two words. */
	uint8_t startVal[8];	/* Start value of the enumerated value in the EPC : equals to "unsigned long long" i.e. 64-bit unsigned integer. */
	uint8_t epcLen;		/* EPC length in words; 4...8 */
	uint8_t modAddr;		/* Bit address where the enumerated value is located in the EPC memory */
	uint8_t bitLen;		/* Bit length of the modified value: 1...64 */
	uint8_t bReset;		/* If non-zero then the current TID information is cleared */
	uint8_t baseEPC[MAX_EE_EPCLEN];	/* Base EPC to be used & modified. */
} NUR_PACKED;

#define PRODUCTION_TUNE_MAGICLEN    8

struct NUR_CMD_TUNECOMMANDPARAM
{
	uint32_t type;
	uint32_t antenna;
	uint32_t band;
	uint32_t userSave;
	int32_t goodEnough;
	uint8_t code[PRODUCTION_TUNE_MAGICLEN];
} NUR_PACKED;

struct NUR_CMD_DIAG_CFG_PARAMS
{
    uint32_t flags;    // See enum NUR_DIAG_CFG_FLAGS
    uint32_t interval; // Report interval in seconds
} NUR_PACKED;

struct NUR_CMD_DIAG_GETREPORT_PARAMS
{
    uint32_t flags;    // See enum NUR_DIAG_GETREPORT_FLAGS
} NUR_PACKED;

struct NUR_CMD_DIAG_PARAMS
{
    uint8_t subCmd; // One of NUR_CMD_DIAG sub commands
    union {
        struct NUR_CMD_DIAG_GETREPORT_PARAMS getReportParams;   // Sent only with NUR_CMD_DIAG_GETREPORT
        struct NUR_CMD_DIAG_CFG_PARAMS cfgParams;               // Sent only with NUR_CMD_DIAG_CFG
    } u;
} NUR_PACKED;

/** USB HID keyboard configuration, see NurApiHidGetConfig() and NurApiHidSetConfig(). The members are in the order of the NUR_HID_FIELD_* bits. */
struct NUR_HID_CONFIG
{
	uint8_t mode;	/**< NUR_HID_MODE_*. A change takes effect when the module restarts. */
	uint8_t triggers;	/**< NUR_HID_TRIGGER_* bits: what starts reading. */
	uint8_t layout;	/**< NUR_HID_LAYOUT_*: the keyboard layout the host uses. */
	uint8_t options;	/**< NUR_HID_OPTION_* bits. */
	uint8_t keyDelayMs;	/**< Pause after each key in milliseconds. */
	uint8_t ledKey;	/**< NUR_HID_LEDKEY_*: the lock key of the NUR_HID_TRIGGER_LED trigger. */
	uint8_t ledAction;	/**< NUR_HID_LEDACTION_*: what the NUR_HID_TRIGGER_LED trigger starts. */
	uint16_t holdOffMs;	/**< Time in ms a tag must be out of the field before it is typed again. */
	uint16_t hostQuietMs;	/**< Time in ms without NUR commands before typing resumes; at least NUR_HID_HOSTQUIET_MIN. */
	uint16_t autoIntervalMs;	/**< Pause in ms after a read round that typed no new tag, with NUR_HID_TRIGGER_AUTO. */
} NUR_PACKED;

/** Response of NurApiHidGetConfig() and NurApiHidSetConfig(). */
struct NUR_CMD_HIDCONFIG_CFG_RESP
{
	uint32_t fieldMask;	/**< NUR_HID_FIELD_* bits of the fields the module firmware has. */
	uint8_t state;	/**< NUR_HID_STATE_* bits. */
	struct NUR_HID_CONFIG cfg;	/**< Configuration in use. */
} NUR_PACKED;

/**
 * Diagnostics report data.
 * @sa NurApiDiagGetReport
 * @sa NurApiDiagGetConfig
 * @sa NurApiDiagSetConfig
 */
struct NUR_DIAG_REPORT
{
    uint32_t flags;        /**< Report flags. see enum NUR_DIAG_REPORT_FLAGS */
    uint32_t uptime;       /**< Uptime in milliseconds */
    uint32_t rfActiveTime; /**< RF on time in milliseconds */
    int   temperature;  /**< Temperature in celcius. 1000 if not supported */
    uint32_t bytesIn;      /**< Number of bytes in to module */
    uint32_t bytesOut;     /**< Number of bytes out from module */
    uint32_t bytesIgnored; /**< Number of ignored (invalid) bytes */
    uint32_t antennaErrors; /**< Number of bad antenna errors */
    uint32_t hwErrors;     /**< Number of automatically recovered internal HW failures */
    uint32_t invTags;      /**< Number of successfully inventoried tags */
    uint32_t invColl;      /**< Number of collisions during inventory */
    uint32_t readTags;     /**< Number of successfully read tag commands */
    uint32_t readErrors;   /**< Number of failed read tag commands */
    uint32_t writeTags;    /**< Number of successfully write tag commands */
    uint32_t writeErrors;  /**< Number of failed write tag commands */
    uint32_t errorConds;   /**< Number of temporary error conditions (over temp, low voltage) occured */
    uint32_t setupErrs;    /**< Number of invalid setup errors */
    uint32_t invalidCmds;  /**< Number of invalid (not supported) commands received */
} NUR_PACKED;

/**
 * Gen2X configuration
 * @sa NurApiGetGen2XConfig
 * @sa NurApiSetGen2XConfig
*/
struct NUR_GEN2X_CONFIG
{
	uint16_t flags;                 /**< Gen2X control flags. see enum NUR_GEN2X_FLAGS */

	uint8_t inventoryMode;         /**< Inventory mode: 0=Gen2, 1=Gen2X, 2=Hybrid */

	uint8_t scanCodeType;          /**< Scan/ScanId encoding method: 0=Rfu, 1=Antipodal, 2=CCOneHalf, 3=CCThreeQuarters */
	uint8_t scanCRType;            /**< Scan/ScanId collision resolution: 0=ID32, 1=ID16, 2=StoredCRC, 3=RN16 */
	uint8_t scanProtectionType;    /**< Scan/ScanId data protection setting: 0=None, 1=Parity, 2=CRC5, 3=CRC5Plus */
	uint8_t scanIdType;            /**< Scan/ScanId ID setting: 0=NoAckResponse, 1=TMNPlusTSN, 2=Part, 3=Full */
	uint8_t scanCrypto;            /**< Scan/ScanId Crypto setting: 0=All tags, 1=S=1 tags only */

	uint8_t scanIdAppSize;         /**< ScanId application size: 0=Rfu, 1=24 bits, 2=16 bits, 3=8 bits */
	uint32_t scanIdAppId;          /**< ScanId AppId setting used to select certain tag population */

	uint32_t protectedModePin;     /**< Protected mode PIN code */
} NUR_PACKED;

/////////////////////////////////////////////////////////////////////////////
// RESPONSES

#define NUR_CMD_DIAG_REPORT_RESP NUR_DIAG_REPORT

/** Tuning result of one band. */
struct NUR_TUNERESULT
{
	int32_t I;	/**< I component. */
	int32_t Q;	/**< Q component. */
	int32_t dBm;	/**< Reflected power in dBm * 1000. */
} NUR_PACKED;

/** Result of NurApiTuneAntenna(). */
struct NUR_CMD_TUNEANTENNA_RESP
{
	int32_t antenna;	/**< Zero-based antenna ID. */
	int32_t resrv[3];	/**< Reserved. */
	struct NUR_TUNERESULT bands[NR_TUNEBANDS];	/**< Result per band. */
} NUR_PACKED;

struct NUR_SINGLETUNE_RESP
{
	int32_t antenna;
	int32_t band;
	struct NUR_TUNERESULT result;
} NUR_PACKED;

/** Result of NurApiGetBaudrate(). */
struct NUR_CMD_BAUDRATE_RESP
{
	uint8_t setting;	/**< Baud rate, a NUR_BR_* value. */
} NUR_PACKED;

/** Result of NurApiPing(). */
struct NUR_CMD_PING_RESP
{
	char status[2];
} NUR_PACKED;

/** Result of NurApiGetMode(). */
struct NUR_CMD_GETMODE_RESP
{
	char type;	/**< 'A' application or 'B' bootloader. */
} NUR_PACKED;

/** Result of NurApiScanSingle(). */
struct NUR_CMD_SCANSINGLE_RESP
{
	uint8_t antennaID;	/**< Zero-based ID of the antenna that read the tag. */
	int8_t rssi;	/**< RSSI in dBm. */
	uint8_t scaledRssi;	/**< RSSI scaled to 0-100. */
	uint8_t epcdata[NUR_MAX_EPC_LENGTH];	/**< EPC. */
	uint8_t epcLen;	/**< EPC length in bytes; computed by the API from the response size. */
} NUR_PACKED;

/** Result of NurApiInventory() and NurApiInventoryEx(). */
struct NUR_CMD_INVENTORY_RESP
{
	uint16_t numTagsFound;	/**< Tags found in this inventory. */
	uint16_t numTagsMem;	/**< Tags in the module's tag buffer: fetch these. */
	uint8_t roundsDone;	/**< Query rounds done. */
	uint16_t collisions;	/**< Collisions detected. */
	uint8_t Q;	/**< Q value at the end of the inventory. */
} NUR_PACKED;

enum NUR_NXPCMD_EASALARM_FLAGS
{
	NUR_EASALARM_ARMED = (1<<0),
	NUR_EASALARM_STOPPPED = (1<<1)
};

enum MONZA4_QTBITS
{
	QT_MEM = (1<<14),
	QT_SR = (1<<15)
};

struct NUR_CMD_MZ4_RESP
{
	uint16_t qtParam;
} NUR_PACKED;

/** Result of NurApiTraceTag(). */
struct NUR_CMD_TRACETAG_RESP
{
	int8_t rssi;	/**< RSSI in dBm. */
	uint8_t scaledRssi;	/**< RSSI scaled to 0-100. */
	uint8_t antennaID;	/**< Zero-based ID of the antenna that read the tag. */
	uint8_t epcdata[NUR_MAX_EPC_LENGTH];	/**< EPC. */
	uint8_t epcLen;	/**< EPC length in bytes; computed by the API from the response size. */
} NUR_PACKED;

#define RINFO_NAME_LENGTH		16
#define RINFO_SERIAL_LEN		RINFO_NAME_LENGTH
#define RINFO_ALTSERIAL_LEN		RINFO_NAME_LENGTH
#define RINFO_HWVERSION_LEN		8
#define RINFO_FCCID_LEN			48

/** Result of NurApiGetReaderInfo(). The strings are not NUL-terminated: use the length before each one. */
struct NUR_CMD_READERINFO_RESP
{
	uint32_t version;	/**< Format version of this information. */
	uint8_t serialLen;	/**< Length of serial. */
	char serial[RINFO_SERIAL_LEN];	/**< Serial number. */
	uint8_t altSerialLen;	/**< Length of altSerial. */
	char altSerial[RINFO_ALTSERIAL_LEN];	/**< Alternative serial number. */
	uint8_t nameLen;	/**< Length of name. */
	char name[RINFO_NAME_LENGTH];	/**< Module name. */
	uint8_t fccIdLen;	/**< Length of fccId. */
	char fccId[RINFO_FCCID_LEN];	/**< FCC ID. */
	uint8_t hwVersionLen;	/**< Length of hwVersion. */
	char hwVersion[RINFO_HWVERSION_LEN];	/**< Hardware version. */
	uint8_t swVersion[3];	/**< Firmware version: major, minor and build character. */
	uint8_t numGpio;	/**< Number of GPIO pins. */
	uint8_t numSensors;	/**< Number of sensors. */
	uint8_t numRegions;	/**< Number of supported regions. */
	uint8_t numAntennas;	/**< Number of antennas. */
	uint8_t maxAntennas;	/**< Maximum number of antennas. */
} NUR_PACKED;

#define SZ_DEVCAPS		128
/** Result of NurApiGetDeviceCaps(). */
struct NUR_CMD_DEVCAPS_RESP
{
	uint32_t dwSize;	/**< Size of this structure in bytes. */
	uint32_t flagSet1;	/**< NUR_DC_* feature bits (enum NUR_DEVCAPS_F1). */
	uint32_t flagSet2;	/**< More feature bits; reserved. */

	int32_t maxTxdBm;	/**< TX power at TX level 0, in dBm. */
	int32_t txAttnStep;	/**< TX power step per TX level, in dB. */
	uint16_t maxTxmW;	/**< Maximum TX power in mW. */
	uint16_t txSteps;	/**< Number of TX levels. */

	uint16_t szTagBuffer;	/**< Size of the module's tag buffer, in tags. */
	uint16_t curCfgMaxAnt;	/**< Antennas in the current configuration. */
	uint16_t curCfgMaxGPIO;	/**< GPIO pins in the current configuration. */

	uint16_t chipVersion;	/**< RFID chip, a NUR_CHIPVER_* value. */
	uint16_t moduleType;	/**< Module type, a NUR_MODULETYPE_* value. */
	uint32_t moduleConfigFlags;	/**< Module configuration flags. */
	uint16_t ver2Level;	/**< Gen2 version 2 support level. */

	uint32_t secChipMajorVersion;	/**< Security chip version, major. */
	uint32_t secChipMinorVersion;	/**< Security chip version, minor. */
	uint32_t secChipMaintenanceVersion;	/**< Security chip version, maintenance. */
	uint32_t secChipReleaseVersion;	/**< Security chip version, release. */

	uint8_t res[SZ_DEVCAPS - 8*sizeof(uint32_t) - 2*sizeof(int) - 8*sizeof(uint16_t)];	/**< Reserved. */
} NUR_PACKED;

struct NUR_CMD_ETHDEVCONFIG_RESP
{
	uint8_t titleLen;
	char title[32]; //Default "Nordic ID Sampo S1"

	uint32_t version;	//Current Revision (read only)
	uint8_t ip[4];		//Current IP (Read only)
	uint8_t mask[4];	//Subnet mask (used in static IP mode)
	uint8_t gw[4];		//Gateway	(used in static IP)

	uint8_t addrType; //Address type 0=DHCP(default) 1=STATIC
	uint8_t staticip[4];
	uint8_t mac[6];   //READ ONLY
	uint32_t serverPort;//Default 1300

	uint8_t hostmode;	 //Mode: 0=Server (default) 1=Client
	uint8_t hostip[4]; //Client host IP (if Mode=Client)
	uint32_t hostPort;	//Client mode port (if Mode=Client)

	uint8_t reserved[8];
} NUR_PACKED;

/** Result of NurApiGetRegionInfo(). */
struct NUR_CMD_REGIONINFO_RESP
{
	uint8_t regionId;	/**< Region, a NUR_REGIONID_* value. */
	uint32_t baseFreq;	/**< Frequency of the first channel in kHz. */
	uint32_t channelSpacing;	/**< Channel spacing in kHz. */
	uint8_t channelCount;	/**< Number of channels. */
	uint32_t channelTime;	/**< Time on one channel in ms. */
	uint8_t nameLen;	/**< Length of name. */
	char name[64];	/**< Region name, NUL-terminated by the API. */
} NUR_PACKED;

struct NUR_CMD_IOCHANGE_RESP
{
	uint8_t source;  // 1...127 = GPIO, 128-> sensor
	uint8_t dir;
} NUR_PACKED;

struct NUR_CMD_TRIGGERREAD_RESP
{
	uint8_t source;
	uint8_t antennaID;
	char rssi;
	char scaledRssi;
	uint8_t epcdata[NUR_MAX_EPC_LENGTH];
} NUR_PACKED;

#define NUR_CMD_SENSORS_RESP		NUR_CMD_SENSORS_PARAMS
#define NUR_CMD_CONFIGGPIO_RESP		NUR_CMD_CONFIGGPIO_PARAMS

/** State of one GPIO pin. */
struct NUR_GPIO_PIN_STATE
{
  uint8_t number;	/**< GPIO number. */
  uint8_t state;	/**< Pin state. */
} NUR_PACKED;

/** Result of NurApiSetGPIOStatus(). */
struct NUR_CMD_SETGPIO_RESP
{
  uint8_t mask;	/**< Bits of the GPIOs in the response. */
  union {
    struct NUR_GPIO_PIN_STATE state;	/**< State of the GPIO that was set. */
    struct NUR_GPIO_PIN_STATE states[NUR_MAX_GPIO];
  };
} NUR_PACKED;

/** State and configuration of one GPIO pin. */
struct NUR_GPIO_PIN_STATE_RESULT
{
	uint8_t number;	/**< GPIO number. */
	uint8_t enabled;	/**< Non-zero if the pin is used. */
	uint8_t type;	/**< Pin function, a NUR_GPIO_TYPE_* value. */
	uint8_t state;	/**< Pin state. */
} NUR_PACKED;

/** Result of NurApiGetGPIOStatus(). */
struct NUR_CMD_GETGPIO_RESP
{
  uint8_t mask;	/**< Bits of the GPIOs in the response. */
  union {
    struct NUR_GPIO_PIN_STATE_RESULT state;	/**< The requested GPIO. */
    struct NUR_GPIO_PIN_STATE_RESULT states[NUR_MAX_GPIO];
  };
} NUR_PACKED;

/** Result of NurApiGetVersions(). */
struct NUR_CMD_VERSION_RESP
{
	uint8_t mode;	/**< 'A' if the application runs, 'B' if the bootloader runs. */
	uint8_t vMajor;	/**< Running firmware, major version. */
	uint8_t vMinor;	/**< Running firmware, minor version. */
	uint8_t vBuild;	/**< Running firmware, build character (e.g. 'A'). */
	uint8_t otherMajor;	/**< Other firmware, major version. */
	uint8_t otherMinor;	/**< Other firmware, minor version. */
	uint8_t otherBuild;	/**< Other firmware, build character. */
} NUR_PACKED;

struct NUR_CMD_GETREFPOWER_RESP
{
	int32_t iPart;
	int32_t qPart;
	int32_t div;
} NUR_PACKED;

/** Result of NurApiGetReflectedPowerEx(). */
struct NUR_CMD_GETREFPOWEREX_RESP
{
	int32_t iPart;	/**< I component. */
	int32_t qPart;	/**< Q component. */
	int32_t div;	/**< Divider of the I and Q components. */
	uint32_t freqKhz;	/**< Frequency used, in kHz. */
} NUR_PACKED;

/** Result of NurApiPermalock() when reading the permalock bits. */
struct NUR_CMD_PERMALOCK_RD_RESP
{
	uint8_t bank;	/**< Memory bank. */
	uint32_t addr;	/**< First mask word. */
	uint8_t nMask;	/**< Number of mask words. */
	uint16_t wResp[255];	/**< Mask words; the most significant bit is the first block. */
} NUR_PACKED;

struct NUR_ANTMAP_RESP
{
	uint8_t antennaId;
	uint8_t nameLen;
	char name[1];
} NUR_PACKED;

/**
 * Data of the NUR_NOTIFY_HOPEVENT notification, in hNurApi->resp->hopeventdata.
 */
struct NUR_HOPEVENT_DATA
{
	uint8_t hopTableId;	/**< Current hop table region id */
	uint8_t freqIdx;		/**< Index of frequency in hop table */
	uint32_t freqKhz;		/**< Frequency in kHz */
} NUR_PACKED;

/**
 * Data of the NUR_NOTIFY_AUTOTUNE notification, in hNurApi->resp->tuneeventdata.
 */
struct NUR_TUNEEVENT_DATA
{
	uint8_t cap1;				/**< Tuning capacitor 1 value */
	uint8_t cap2;				/**< Tuning capacitor 2 value */
	int32_t reflPower_dBm;		/**< Reflected power in dBm*1000 */
	uint8_t antenna;			/**< Antenna ID */
	uint32_t freqKhz;			/**< Frequency in kHz */
} NUR_PACKED;

/**
 * Contains the custom hoptable configuration, extended version: + LBT + max TX level.
 * @sa NurApiGetCustomHoptableEx()
 */
struct NUR_CUSTOMHOP_PARAMS_EX
{
	uint32_t count;        /**< Number of channels in this table. */
	uint32_t chTime;       /**< Channel time in milliseconds. */
	uint32_t silentTime;   /**< Silent time in milliseconds, if any, between channel change. */
	uint32_t maxBLF;       /**< Maximum link frequency. */
	uint32_t Tari;         /**< Tari: 1=12.5 and 2 = 25. */
	int32_t lbtThresh;      /**< LBT threshold; minimum value is -90. */
	uint32_t maxTxLevel;   /**< Maximum TX level; range is 0...19. */
	uint32_t freqs[NUR_MAX_CUSTOM_FREQS];  /**< Frequencies in kHz. Number of populated antries is stated with the 'count'. */
} NUR_PACKED;

/** A response or notification in the RX buffer; hNurApi->resp points to it and it is overwritten by the next call. Which union member is valid depends on the command: see each function. */
struct NUR_CMD_RESP
{
	uint8_t cmd;	/**< Command code of the response, or NUR_NOTIFY_* for a notification. */
	uint8_t status;	/**< Module status: NUR_SUCCESS or a module error code. */

	union {
		struct NUR_CMD_PING_RESP			ping;	/**< NurApiPing(). */
		struct NUR_CMD_GETMODE_RESP		    mode;	/**< NurApiGetMode(). */
		struct NUR_CMD_INVENTORY_RESP	    inventory;	/**< NurApiInventory(), NurApiInventoryEx(). */
		struct NUR_CMD_LOADSETUP_PARAMS		loadsetup;	/**< NurApiGetModuleSetup(), NurApiSetModuleSetup(). */
		struct NUR_CMD_BAUDRATE_RESP	    baudrate;	/**< NurApiGetBaudrate(). */
		struct NUR_CMD_SCANSINGLE_RESP	    scansingle;	/**< NurApiScanSingle(). */
		struct NUR_CMD_TRACETAG_RESP		tracetag;	/**< NurApiTraceTag(). */
		struct NUR_CMD_REGIONINFO_RESP		regioninfo;	/**< NurApiGetRegionInfo(). */
		struct NUR_CMD_READERINFO_RESP		readerinfo;	/**< NurApiGetReaderInfo(). */
		struct NUR_CMD_SENSORS_RESP			sensors;	/**< Sensor configuration (no function in this API). */
		struct NUR_CMD_CONFIGGPIO_RESP		gpioconfig;	/**< NurApiGetGPIOConfig(). */
		struct NUR_CMD_SETGPIO_RESP			gpioset;	/**< NurApiSetGPIOStatus(). */
		struct NUR_CMD_GETGPIO_RESP			gpioget;	/**< NurApiGetGPIOStatus(). */
		struct NUR_CMD_TUNEANTENNA_RESP		antennatune;	/**< NurApiTuneAntenna(). */
		struct NUR_CMD_MZ4_RESP				mz4;	/**< Impinj Monza 4 QT (no function in this API). */
    	struct NUR_CMD_VERSION_RESP			versions;	/**< NurApiGetVersions(). */
    	struct NUR_SINGLETUNE_RESP			tuneres;	/**< Single-band tuning (no function in this API). */
		struct NUR_CMD_DEVCAPS_RESP			devcaps;	/**< NurApiGetDeviceCaps(). */
		struct NUR_CMD_IRCONFIG_PARAMS		irconfig;	/**< NurApiGetInventoryReadConfig(). */
		struct NUR_CUSTOMHOP_PARAMS_EX		customhop;	/**< NurApiGetCustomHoptableEx(). */
		struct NUR_CMD_GETREFPOWER_RESP		getrefpower;	/**< Reflected power (no function in this API). */
		struct NUR_CMD_GETREFPOWEREX_RESP	getrefpowerex;	/**< NurApiGetReflectedPowerEx(). */
		struct NUR_HOPEVENT_DATA			hopeventdata;	/**< NUR_NOTIFY_HOPEVENT notification. */
		struct NUR_TUNEEVENT_DATA			tuneeventdata;	/**< NUR_NOTIFY_AUTOTUNE notification. */
		struct NUR_CMD_PERMALOCK_RD_RESP	permalock;	/**< NurApiPermalock() when reading. */
		struct NUR_CMD_DIAG_REPORT_RESP     diagreport;	/**< NUR_NOTIFY_DIAG notification; NurApiDiagGetReport() copies it. */
		struct NUR_CMD_HIDCONFIG_CFG_RESP	hidconfig;	/**< NurApiHidGetConfig(), NurApiHidSetConfig(). */
		struct NUR_GEN2X_CONFIG gen2x;	/**< NurApiGetGen2XConfig(). */

		uint8_t rawdata[1];	/**< Payload bytes, hNurApi->respLen of them. */
	};
} NUR_PACKED;

#ifdef _WIN32
#pragma pack(pop)
#endif

////////////////////////////////////////////////////////

#define PacketByte(Buf, b, Ptr) { \
	(Buf)[(*(Ptr))++] = b; \
}

#define PacketBytes(Buf, Src, n, Ptr) { \
	if ((n) > 0) { \
		nurMemcpy((void*)&(Buf)[*(Ptr)], (void*)(Src), (n)); \
		(*(Ptr)) += (n); \
	} \
}

#define PacketWordPos(Buf, w, Pos) { \
	(Buf)[(Pos)+1] = (uint8_t)(((uint16_t)(w)>>8) & 0xFF); \
	(Buf)[(Pos)+0] = (uint8_t)((uint16_t)(w) & 0xFF); \
}

#define PacketWord(Buf, w, Ptr) { \
	PacketWordPos(Buf, w, *Ptr); \
	(*(Ptr)) += 2; \
}

#define PacketDwordPos(Buf, dw, Pos) { \
	(Buf)[(Pos)+3] = (uint8_t)(((uint32_t)(dw)>>24) & 0xFF); \
	(Buf)[(Pos)+2] = (uint8_t)(((uint32_t)(dw)>>16) & 0xFF); \
	(Buf)[(Pos)+1] = (uint8_t)(((uint32_t)(dw)>>8) & 0xFF); \
	(Buf)[(Pos)+0] = (uint8_t)((uint32_t)(dw) & 0xFF); \
}

#define PacketDword(Buf, dw, Ptr) { \
	PacketDwordPos(Buf, dw, *Ptr); \
	(*(Ptr)) += 4; \
}

#define PacketInt PacketDword
#define PacketShort PacketWord

#define PacketQwordPos(Buf, ull, Pos) { \
	(Buf)[(Pos)+7] = (uint8_t)(((uint64_t)(ull)>>56) & 0xFF); \
	(Buf)[(Pos)+6] = (uint8_t)(((uint64_t)(ull)>>48) & 0xFF); \
	(Buf)[(Pos)+5] = (uint8_t)(((uint64_t)(ull)>>40) & 0xFF); \
	(Buf)[(Pos)+4] = (uint8_t)(((uint64_t)(ull)>>32) & 0xFF); \
	(Buf)[(Pos)+3] = (uint8_t)(((uint64_t)(ull)>>24) & 0xFF); \
	(Buf)[(Pos)+2] = (uint8_t)(((uint64_t)(ull)>>16) & 0xFF); \
	(Buf)[(Pos)+1] = (uint8_t)(((uint64_t)(ull)>>8) & 0xFF); \
	(Buf)[(Pos)+0] = (uint8_t)((uint64_t)(ull) & 0xFF); \
}

#define PacketQword(Buf, ull, Ptr) { \
	PacketQwordPos(Buf, ull, *Ptr); \
	(*(Ptr)) += 8; \
}

/**********************/

#define BytesToWord(Buf) \
	((uint16_t)((uint16_t)(Buf)[0] | \
	((uint16_t)(Buf)[1] << 8)))

#define BytesToWordPos(Buf, Pos) \
	((uint16_t)((uint16_t)(Buf)[(Pos)+0] | \
	((uint16_t)(Buf)[(Pos)+1] << 8)))

#define BytesToDword(Buf) \
	((uint32_t)((uint32_t)(Buf)[0] | \
	((uint32_t)(Buf)[1] << 8) | \
	((uint32_t)(Buf)[2] << 16) | \
	((uint32_t)(Buf)[3] << 24)))

#define BytesToDwordPos(Buf, Pos) \
	((uint32_t)((uint32_t)(Buf)[(Pos)+0] | \
	((uint32_t)(Buf)[(Pos)+1] << 8) | \
	((uint32_t)(Buf)[(Pos)+2] << 16) | \
	((uint32_t)(Buf)[(Pos)+3] << 24)))

#define BytesToQword(Buf) \
	((uint64_t)((uint64_t)(Buf)[0] | \
	((uint64_t)(Buf)[1] << 8) | \
	((uint64_t)(Buf)[2] << 16) | \
	((uint64_t)(Buf)[3] << 24) | \
	((uint64_t)(Buf)[4] << 32) | \
	((uint64_t)(Buf)[5] << 40) | \
	((uint64_t)(Buf)[6] << 48) | \
	((uint64_t)(Buf)[7] << 56)))

#define BytesToQwordPos(Buf, Pos) \
	((uint64_t)((Buf)[(Pos)+0] | \
	((uint64_t)(Buf)[(Pos)+1] << 8) | \
	((uint64_t)(Buf)[(Pos)+2] << 16) | \
	((uint64_t)(Buf)[(Pos)+3] << 24) | \
	((uint64_t)(Buf)[(Pos)+4] << 32) | \
	((uint64_t)(Buf)[(Pos)+5] << 40) | \
	((uint64_t)(Buf)[(Pos)+6] << 48) | \
	((uint64_t)(Buf)[(Pos)+7] << 56)))

/** @} */ // end of NURPROTO

#ifdef __cplusplus
}
#endif

#endif
