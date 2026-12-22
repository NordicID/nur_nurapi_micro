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

#ifndef _NURMICROAPI_H_
#define _NURMICROAPI_H_ 1

/** NurMicroApi version (Semantic Versioning, https://semver.org).
 *  Must match the latest released entry in CHANGELOG.md and the release tag (vMAJOR.MINOR.PATCH). */
#define NUR_MICRO_API_VERSION_MAJOR	1
#define NUR_MICRO_API_VERSION_MINOR	0
#define NUR_MICRO_API_VERSION_PATCH	0

#define _NUR_STRINGIFY(x)	#x
#define _NUR_XSTRINGIFY(x)	_NUR_STRINGIFY(x)
/** Version as a string, e.g. "0.9.0" */
#define NUR_MICRO_API_VERSION_STR	_NUR_XSTRINGIFY(NUR_MICRO_API_VERSION_MAJOR) "." _NUR_XSTRINGIFY(NUR_MICRO_API_VERSION_MINOR) "." _NUR_XSTRINGIFY(NUR_MICRO_API_VERSION_PATCH)
/** Version as a single comparable number: 0x00MMmmpp (unsigned long: int may be 16 bits on small MCUs) */
#define NUR_MICRO_API_VERSION		(((unsigned long)NUR_MICRO_API_VERSION_MAJOR << 16) | ((unsigned long)NUR_MICRO_API_VERSION_MINOR << 8) | (unsigned long)NUR_MICRO_API_VERSION_PATCH)

#ifndef _NURAPICONFIG_H_
	#define HAVE_NUR_MEMSET
	#define HAVE_NUR_STRNCPY
	#define HAVE_NUR_MEMCPY
	#define IMPLEMENT_CRC16
	#define CONFIG_GENERIC_READ
	#define CONFIG_GENERIC_WRITE
#endif

#define _UNUSED(_uuVarName)	(void)_uuVarName

#include <stdint.h>

// Allow build time customization without modifying NurMicroApi
#ifdef NUR_INCLUDE_CONFIG
 #define _NUR_INCLUDE_CONFIG_A(x)  <x> // add angled bracket
 #define _NUR_INCLUDE_CONFIG_EA(x) _NUR_INCLUDE_CONFIG_A(x) // expand angled bracket
 #include _NUR_INCLUDE_CONFIG_EA(NUR_INCLUDE_CONFIG)
#endif

#ifndef TRUE
	#define TRUE 1
#endif
#ifndef FALSE
	#define FALSE 0
#endif

#ifdef HAVE_NUR_MEMSET
#ifdef __cplusplus
extern "C" {
#endif
void *nurMemset(void *destination, int val, int num);
#ifdef __cplusplus
}
#endif
#else
	#define nurMemset	memset
#endif

#ifdef HAVE_NUR_MEMCPY
#ifdef __cplusplus
extern "C" {
#endif
void *nurMemcpy(void *destination, const void *source, int num);
#ifdef __cplusplus
}
#endif
#else
	#define nurMemcpy	memcpy
#endif

#ifdef HAVE_NUR_STRNCPY
#ifdef __cplusplus
extern "C" {
#endif
char *nurStrncpy(char *destination, const char *source, int num);
#ifdef __cplusplus
}
#endif
#else
#define nurStrncpy	strncpy
#endif

#ifdef __cplusplus
extern "C" {
#endif

/** @addtogroup MicroAPI
 *  @{
 */

/** Maximum length of EPC data in bytes. */
#define NUR_MAX_EPC_LENGTH		(62)

/** Maximum length of EPC data in bytes. Increased to 64 so that placed inventory read data will fit into EPC buffer too. */
#define NUR_MAX_EPC_LENGTH_EX	(64)

/** Maximum length for accompanied inventory read data. */
#define NUR_MAX_IRDATA_LENGTH   (64)

/** Maximum length of the EPC enumeration response's EPC content. */
#define MAX_EE_EPCLEN			16

/** Maximum length of the EPC enumeration response's TID content. */
#define MAX_EE_TIDLEN			16

/** Maximum length of antenna mapping's name. */
#define NUR_MAX_MAPPINGLEN		16

/** Maximum length of select mask in bytes. */
#define NUR_MAX_SELMASK			(62)

/** Maximum length of select mask in bits. */
#define NUR_MAX_SELMASKBITS		(NUR_MAX_SELMASK * 8)

/** Default NUR module baudrate. */
#define NUR_DEFAULT_BAUDRATE	(115200)

/** Maximum number of GPIOs. */
#define NUR_MAX_GPIO			(8)

/** Maximum number of regions. */
#define NUR_MAX_CONFIG_REGIONS  16

/** Maximum number of invetoryex filters. */
#define NUR_MAX_FILTERS			(8)

/** Maximum number of custom frequencies in custom hop table. */
#define NUR_MAX_CUSTOM_FREQS	100

/** Maximum number of TX bits in the custom bit stream. */
#define NUR_MAX_BITS_IN_STREAM	1024

/** Size reserved for NUR device capabilities structure. */
#define SZ_NUR_DEVCAPS			128

/** Number of bands the antenna tuning uses. */
#define NR_TUNEBANDS			6

/** If PC-word masked with this value is nonzero, then the XPC is present.  */
#define XPC_W1_MASK		0x0200

/** If XPC_W1 masked with this value is nonzero, then the XPC_W2 is present.  */
#define XPC_EXT_MASK	0x8000	/* XEB location is the MSB in the XPC_W1. */

/** Receiver sensitivity "low" setting.  */
#define NUR_RXSENS_LOW		1
/** Receiver sensitivity "nominal" setting.  */
#define NUR_RXSENS_NOMINAL	0
/** Receiver sensitivity "high" setting.  */
#define NUR_RXSENS_HIGH		2

/** Enable run-time automatic tuning. */
#define AUTOTUNE_MODE_ENABLE	(1 << 0)
/** Use threshold in the run-time automatic tuning. */
#define AUTOTUNE_MODE_THRESHOLD_ENABLE	(1 << 1)

/**
 * NUR module baudrate indices.
 * @sa NurApiGetBaudrate(), NurApiSetBaudrate()
 */
enum NUR_BAUDRATE
{
	NUR_BR_115200 = 0,	/**< 115200 bps. */
	NUR_BR_230400,		/**< 230400 bps. */
	NUR_BR_500000,		/**< 500000 bps. */
	NUR_BR_1000000,		/**< 1000000 bps. */
	NUR_BR_1500000,		/**< 1500000 bps (use with care). */
	NUR_BR_38400		/**< 38400 bps. */
};

/**
 * Log levels of the full NurApi. Not used by NurMicroApi.
 */
enum NUR_LOG
{
	NUR_LOG_VERBOSE = (1L<<0),	/**< Verbose log. */
	NUR_LOG_ERROR = (1L<<1),		/**< Error log. */
	NUR_LOG_USER = (1L<<2),		/**< User log. */
	NUR_LOG_DATA = (1L<<3),		/**< Data log. */
	NUR_LOG_ALL = (NUR_LOG_VERBOSE | NUR_LOG_ERROR | NUR_LOG_USER | NUR_LOG_DATA) /**< All flags log combined. */
};

/**
  * Filter types for broadcast messaging of the full NurApi. Not used by NurMicroApi.
*/
enum NUR_BC_FILTER_TYPE
{
	NUR_BC_FILTER_TYPE_NONE = 0,	/**< No filter */
	NUR_BC_FILTER_TYPE_MAC,			/**< Broadcast filter type MAC address (12 hexstring like: "0021ad0a0007)" */
	NUR_BC_FILTER_TYPE_IP,			/**< IP address (x.x.x.x) */
	NUR_BC_FILTER_TYPE_VERSION,		/**< Version (Numeric) */
	NUR_BC_FILTER_TYPE_SERVERPORT,	/**< Server port(Numeric) */
	NUR_BC_FILTER_TYPE_ADDRTYPE,	/**< Address type (0=DHCP 1=static) */
	NUR_BC_FILTER_TYPE_MODE,		/**< Host mode (0=server 1=client) */
	NUR_BC_FILTER_TYPE_NURVER,		/**< Nur version (Numeric) */
	NUR_BC_FILTER_TYPE_STATUS,		/**< Status (0=Disconnected 1=Connected) */
	NUR_BC_FILTER_TYPE_NAME			/**< Name (part of name string for filtering with device name) */
};

/**
  * Filter operations for broadcast messaging of the full NurApi. Not used by NurMicroApi.
*/
enum NUR_BC_FILTER_OP
{
	NUR_BC_FILTER_OP_EQUAL = 0,	/**< EQUAL */
	NUR_BC_FILTER_OP_HIGHER,	/**< HIGHER */
	NUR_BC_FILTER_OP_LOWER		/**< LOWER */
};

/**
  * Broadcast commands of the full NurApi. Not used by NurMicroApi.
*/
enum NUR_BC_CMD
{
	NUR_BC_GET_DEV_INFO	= 1,	/**< Request for device info. Sampo responds with a device search notification. */
	NUR_BC_GET_ETHCONFIG,		/**< NOT USED */
	NUR_BC_GET_GPIO,			/**< NOT USED */
	NUR_BC_SET_ETHCONFIG,		/**< Set Ethernet configuration */
	NUR_BC_BEEP					/**< Generates beep */
};

/**
	* Transport method when sending ethernet configuration to device.
	* Not used by NurMicroApi.
*/
enum NUR_SETCONFIG_TRANSPORT_METHOD
{
	NUR_TRANSPORT_NUR = 0,		/**< Transport will be via currently connected NUR device */
	NUR_TRANSPORT_BROADCAST		/**< Transport is Broadcast and filtering is set to MAC address */
};



/**
 * EPC memory banks for singulation, read and write operations.
 */
enum NUR_BANK
{
	NUR_BANK_PASSWD = 0,	/**< Password memory bank. */
	NUR_BANK_EPC,			/**< EPC memory bank. */
	NUR_BANK_TID,			/**< TID memory bank. */
	NUR_BANK_USER			/**< User memory bank. */
};

/**
 * Lock state of a memory area: the 2-bit action value per area of NurApiSetLockRaw().
 * @sa NurApiSetLockRaw()
 */
enum NUR_LOCKACTION
{
	NUR_LOCK_OPEN = 0,		/**< Associated memory bank is readable from open/secured states. */
	NUR_LOCK_PERMAWRITE,	/**< Associated memory bank is permanently writable from open/secured states and may never be locked. */
	NUR_LOCK_SECURED,		/**< Associated memory bank is writable only from secured state. */
	NUR_LOCK_PERMALOCK		/**< Associated memory bank is not writable from any state. If locked memory is AccessPwd or KillPwd memory is not readable from any state. */
};

/**
 * Memory area bits of the full NurApi's lock functions, one bit per area. Not used by NurMicroApi.
 * NurApiSetLockRaw() uses two bits per area instead.
 */
enum NUR_LOCKMEM
{
	NUR_LOCK_USERMEM	= (1L<<0),	/**< User memory bank lock mask. */
	NUR_LOCK_TIDMEM		= (1L<<1),	/**< TID memory bank lock mask. */
	NUR_LOCK_EPCMEM		= (1L<<2),	/**< EPC memory bank lock mask. */
	NUR_LOCK_ACCESSPWD	= (1L<<3),	/**< Access password memory lock mask. */
	NUR_LOCK_KILLPWD	= (1L<<4)	/**< Kill password memory lock mask. */
};

/**
 * Flags of NurApiTraceTag() (struct NUR_CMD_TRACETAG_PARAMS).
 * @sa NurApiTraceTag(), NUR_NOTIFY_TRACETAG
 */
enum NUR_TRACETAG
{
	NUR_TRACETAG_NO_EPC				= (1L<<0), /**< Do not transfer EPC back from trace tag function. */
	NUR_TRACETAG_START_CONTINUOUS	= (1L<<1), /**< Start continuous tag tracing. */
	NUR_TRACETAG_STOP_CONTINUOUS	= (1L<<3), /**< Stop continuous tag tracing. */
};

/**
 * Flags of the custom bit stream command of the full NurApi. Not used by NurMicroApi.
 */
enum NUR_CUSTXCHGFLAGS
{
	CXF_ASWRITE     = (1L<<0),     /**< "Act if this was a write operation" */
	CXF_USEHANDLE   = (1L<<1),     /**< RN16 resulting from sinulation shall be appended to the bit stream */
	CXF_XORRN16     = (1L<<2),     /**< if CXF_ASWRITE == '1' and TX bit length == 16, XOR the TX data with RN16 received from the tag access. */
	CXF_TXONLY      = (1L<<3),     /**< Transmit only. No response is expected. */
	CXF_NOTXCRC     = (1L<<4),     /**< No TX CRC. */
	CXF_NORXCRC     = (1L<<5),     /**< Do not decode RX CRC, return the response as is. */
	CXF_CRC5        = (1L<<6),     /**< TX uses CRC-5 instead of CRC-16. */
	CXF_NORXLEN     = (1L<<7),     /**< Unknown RX length. RX length is ignored. */
	CXF_STRIPHND    = (1L<<8),		/**< Leave out the bacscattered handle in the response. */
	CXF_SKIPRESEL   = (1L<<9),     /**< Skip tag re-selection during the custom exchange. */
};

/**
 * Action field of struct NUR_GPIO_SETUP.
 * @sa NurApiSetGPIOConfig(), NurApiGetGPIOConfig(), NUR_NOTIFY_IOCHANGE, NUR_NOTIFY_TRIGGERREAD
 */
enum NUR_GPIO_ACTION
{
	NUR_GPIO_ACT_NONE = 0,		/**< No action. GPIO state can be read manually. */
	NUR_GPIO_ACT_NOTIFY,		/**< Send NUR_NOTIFY_IOCHANGE notification on GPIO/sensor change. */
	NUR_GPIO_ACT_SCANTAG,		/**< Start single tag scan on GPIO/sensor change. Tag result is received with NUR_NOTIFY_TRIGGERREAD notification. */
	NUR_GPIO_ACT_INVENTORY		/**< Start inventory on GPIO/sensor change. Result is received with NUR_NOTIFY_INVENTORY notifications. */
};

/**
 * Edge field of struct NUR_GPIO_SETUP.
 * @sa NurApiSetGPIOConfig(), NurApiGetGPIOConfig()
 */
enum NUR_GPIO_EDGE
{
	NUR_GPIO_EDGE_FALLING = 0,	/**< Trigger IO's configured action on falling edge of IO */
	NUR_GPIO_EDGE_RISING,		/**< Trigger IO's configured action on rising edge of IO */
	NUR_GPIO_EDGE_BOTH			/**< Trigger IO's configured action on both edges of IO */
};

/** Type of the GPIO
 * @sa struct NUR_GPIO_SETUP, NurApiSetGPIOConfig(), NurApiGetGPIOConfig()
 */
enum NUR_GPIO_TYPE
{
	NUR_GPIO_TYPE_OUTPUT = 0,	/**< GPIO is configured as output pin. */
	NUR_GPIO_TYPE_INPUT,		/**< GPIO is configured as input pin. */
	NUR_GPIO_TYPE_RFIDON,		/**< GPIO will act as a Sampo S1 RFID on led (high active) */
	NUR_GPIO_TYPE_RFIDREAD,		/**< GPIO will act as a Sampo S1 RFID read led (high active) */
	NUR_GPIO_TYPE_BEEPER,		/**< GPIO will act as a beeper (high active) */
	NUR_GPIO_TYPE_ANTCTL1,		/**< GPIO is configured as antenna control 1 (bit0) */
	NUR_GPIO_TYPE_ANTCTL2,		/**< GPIO is configured as antenna control 2 (bit1) */
	NUR_GPIO_TYPE_DCE_RTS
};

/**
 * Module General Purpose IO (GPIO) numbers
 * @sa NurApiSetGPIOStatus(), NurApiGetGPIOStatus()
 */
enum NUR_GPIO
{
	NUR_GPIO1 = 0,	/**< Module GPIO 1 */
	NUR_GPIO2,		/**< Module GPIO 2 */
	NUR_GPIO3,		/**< Module GPIO 3 */
	NUR_GPIO4,		/**< Module GPIO 4 */
	NUR_GPIO5		/**< Module GPIO 5 */
};

/**
 * Region ID's indices
 * @sa NurApiGetRegionInfo(), struct NUR_CMD_LOADSETUP_PARAMS
 */
enum NUR_REGIONID
{
	NUR_REGIONID_EU = 0,		/**< Europe */
	NUR_REGIONID_FCC,			/**< North-America */
	NUR_REGIONID_PRC,			/**< People's Republic of China (Upper Band) */
	NUR_REGIONID_MALAYSIA,		/**< Malaysia */
	NUR_REGIONID_BRAZIL,		/**< Brazil */
	NUR_REGIONID_AUSTRALIA,		/**< Australia */
	NUR_REGIONID_NEWZEALAND,	/**< New Zealand */
	NUR_REGIONID_JA250MW,		/**< Japan 250mW LBT (NUR Fw 2.4-A or later) */
	NUR_REGIONID_JA500MW,		/**< Japan 500mW DRM (NUR Fw 2.4-A or later) */
	NUR_REGIONID_KOREA_LBT,		/**< Korea LBT (NUR Fw 2.7-A or later) */
	NUR_REGIONID_INDIA, 		/**< India (NUR Fw 2.7-A or later) */
	NUR_REGIONID_RUSSIA, 		/**< Russia (NUR Fw 3.0-A or later) */
	NUR_REGIONID_VIETNAM, 		/**< Vietnam (NUR Fw 3.0-A or later) */
	NUR_REGIONID_SINGAPORE,		/**< Singapore (NUR Fw 3.0-A or later) */
	NUR_REGIONID_THAILAND,		/**< Thailand (NUR Fw 3.0-A or later) */
	NUR_REGIONID_PHILIPPINES,	/**< Philippines (NUR Fw 3.0-A or later) */
	NUR_REGIONID_MOROCCO,		/**< Morocco (NUR Fw 5.0-A or later) */
	NUR_REGIONID_PERU,			/**< Peru (NUR Fw 5.0-A or later) */
	NUR_REGIONID_ISRAEL,		/**< Israel (NUR Fw 5.6-A or later) */
	NUR_REGIONID_HONGKONG,		/**< Hong Kong (NUR Fw 5.7-A or later) */
	NUR_REGIONID_BAHRAIN,		/**< Bahrain (NUR Fw 7.1-A or later) */
	NUR_REGIONID_TAIWAN,		/**< Taiwan (NUR Fw 7.1-A or later) */
	NUR_REGIONID_SOUTHAFRICA,	/**< South Africa (NUR Fw 7.1-A or later) */
	NUR_REGIONID_INDONESIA,		/**< Indonesia */
	NUR_REGIONID_EU_UPPER,		/**< Europe, upper band */
	NUR_REGIONID_ISRAEL_2,		/**< Israel, 1% duty cycle */
	NUR_REGIONID_CHILE,			/**< Chile */
	NUR_REGIONID_SINGAPORE_2,	/**< Singapore (NUR3 Fw 17.1-I or later) */
	NUR_REGIONID_LAST,			/**< Number of regions above, not a region; a module may support fewer or more (numRegions of NurApiGetReaderInfo()) */
	NUR_REGIONID_CUSTOM = 0xFE,	/**< Custom hop table */
	NUR_REGIONID_CURRENT = 0xFF	/**< The current region; only for NurApiGetRegionInfo() */
};

/**
 * RX coding indices
 * @sa struct NUR_CMD_LOADSETUP_PARAMS
 */
enum NUR_RXDECODING
{
	NUR_RXDECODING_FM0 = 0,		/**< FM-0 */
	NUR_RXDECODING_M2,  		/**< Miller-2 */
	NUR_RXDECODING_M4,  		/**< Miller-4 */
	NUR_RXDECODING_M8,  		/**< Miller-8 */
	NUR_RXDECODING_LAST
};

/**
 * TX modulation indices
 * @sa struct NUR_CMD_LOADSETUP_PARAMS
 */
enum NUR_TXMODULATION
{
	NUR_TXMODULATION_ASK = 0,	/**< ASK */
	NUR_TXMODULATION_PRASK, 	/**< PR-ASK */
	NUR_TXMODULATION_LAST
};

/**
 * Zero based antenna ID definitions.
 * @sa NurApiTuneAntenna(), struct NUR_CMD_LOADSETUP_PARAMS
 */
enum NUR_ANTENNAID
{
	NUR_ANTENNAID_AUTOSELECT = -1, /**< Auto switch antenna based on supported antenna count. */
	NUR_ANTENNAID_1 = 0,	/**< Antenna ID 1. */
	NUR_ANTENNAID_2,		/**< Antenna ID 2. */
	NUR_ANTENNAID_3,		/**< Antenna ID 3. */
	NUR_ANTENNAID_4,		/**< Antenna ID 4. */
	NUR_MAX_ANTENNAS = 4,		/**< Old maximum number of antennas. Provided for compatibility. Use NUR_MAX_ANTENNAS_EX instead */
	NUR_MAX_ANTENNAS_EX = 32	/**< Maximum number of antennas. */
};

/**
 * Bits of the antennaMask setting (antennas 1-4; antennaMaskEx covers up to 32).
 * @sa NurApiSetModuleSetup()
 */
enum NUR_ANTENNAMASK
{
	NUR_ANTENNAMASK_1 = (1L<<NUR_ANTENNAID_1),	/**< Mask for antenna ID 1. */
	NUR_ANTENNAMASK_2 = (1L<<NUR_ANTENNAID_2),	/**< Mask for antenna ID 2. */
	NUR_ANTENNAMASK_3 = (1L<<NUR_ANTENNAID_3),	/**< Mask for antenna ID 3. */
	NUR_ANTENNAMASK_4 = (1L<<NUR_ANTENNAID_4),	/**< Mask for antenna ID 4. */
	NUR_ANTENNAMASK_ALL = (NUR_ANTENNAMASK_1 | NUR_ANTENNAMASK_2 | NUR_ANTENNAMASK_3 | NUR_ANTENNAMASK_4) /**< All antenna mask ids combined. */
};

/**
 * NUR_RF_PROFILE defines the modulation used for RF communication.
 */
enum NUR_RF_PROFILE
{
	NUR_RF_PROFILE_ROBUST = 0,
	NUR_RF_PROFILE_NOMINAL,
	NUR_RF_PROFILE_HIGHSPEED,
	NUR_RF_PROFILE_HIGHSPEED_2,
	NUR_RF_PROFILE_FAST,
	NUR_RF_PROFILE_AUTOSET,
	NUR_RF_PROFILE_LAST
};

/**
 * NUR_AUTOPERIOD defines how the periodic auto-inventory is configured.
 */
enum NUR_AUTOPERIOD
{
	NUR_AUTOPER_OFF	= 0,		/**< Autoperiod not in use */
	NUR_AUTOPER_25,			/**< 25% cycle. */
	NUR_AUTOPER_33,			/**< 33% cycle. */
	NUR_AUTOPER_50,			/**< 50/50 cycle. */
	NUR_AUTOPER_LAST = NUR_AUTOPER_50
};

/**
 * Setup flags for NurApiSetModuleSetup() function.
 * @sa NurApiSetModuleSetup(), NurApiGetModuleSetup(), struct NUR_CMD_LOADSETUP_PARAMS
 */
enum NUR_MODULESETUP_FLAGS
{
	NUR_SETUP_LINKFREQ		= (1L<<0),	/**< linkFreq field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_RXDEC			= (1L<<1),	/**< rxDecoding field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_TXLEVEL		= (1L<<2),	/**< txLevel field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_TXMOD			= (1L<<3),	/**< txModulation field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_REGION		= (1L<<4),	/**< regionId field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_INVQ			= (1L<<5),	/**< inventoryQ field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_INVSESSION	= (1L<<6),	/**< inventorySession field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_INVROUNDS		= (1L<<7),	/**< inventoryRounds field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_ANTMASK		= (1L<<8),	/**< antennaMask field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_SCANSINGLETO	= (1L<<9),	/**< scanSingleTriggerTimeout field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_INVENTORYTO	= (1L<<10),	/**< inventoryTriggerTimeout field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_SELECTEDANT	= (1L<<11),	/**< selectedAntenna field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_OPFLAGS		= (1L<<12),	/**< opFlags field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_INVTARGET		= (1L<<13),	/**< inventoryTarget field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_INVEPCLEN		= (1L<<14),	/**< inventoryEpcLength field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_READRSSIFILTER	= (1L<<15), /**< readRssiFilter field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_WRITERSSIFILTER	= (1L<<16), /**< writeRssiFilter field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_INVRSSIFILTER = (1L<<17), /**< inventoryRssiFilter field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_READTIMEOUT	= (1L<<18), /**< readTO field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_WRITETIMEOUT	= (1L<<19), /**< writeTO field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_LOCKTIMEOUT	= (1L<<20), /**< lockTO field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_KILLTIMEOUT	= (1L<<21), /**< killTO field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_AUTOPERIOD	= (1L<<22), /**< periodSetup field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_PERANTPOWER	= (1L<<23), /**< antPower field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_PERANTOFFSET	= (1L<<24), /**< powerOffset field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_ANTMASKEX		= (1L<<25),	/**< antennaMaskEx field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_AUTOTUNE		= (1L<<26),	/**< autotune field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_PERANTPOWER_EX = (1L<<27), /**< antPowerEx field in struct NUR_CMD_LOADSETUP_PARAMS is valid */
	NUR_SETUP_RXSENS		= (1L<<28),	/**< rxSensitivity field in struct NUR_CMD_LOADSETUP_PARAMS is valid */

	// ADDED NUR2 7.0
	NUR_SETUP_RFPROFILE		= (1L<<29), /**< rfProfile field in struct NUR_CMD_LOADSETUP_PARAMS is valid */

	// ADDED NUR2 7.5, NanoNur 10.2
	NUR_SETUP_TO_SLEEP_TIME = (1L<<30), /**< toSleepTime field in struct NUR_CMD_LOADSETUP_PARAMS is valid */

	NUR_SETUP_ALL			=	((1U << 31) - 1)	/**< All setup flags in the structure. */
};

/** Possible inventory targets.
 * @sa NurApiSetModuleSetup(), NurApiGetModuleSetup(), struct NUR_CMD_LOADSETUP_PARAMS
 */
enum NUR_INVENTORY_TARGET
{
	NUR_INVTARGET_A = 0,	/**< Query tags with inventoried flag set to A */
	NUR_INVTARGET_B,		/**< Query tags with inventoried flag set to B */
	NUR_INVTARGET_AB		/**< Query tags with inventoried flag set to A or B */
};

/** Possible G2 query command sel states. See UHF G2 standard section 6.3.2.11.2.1
 * @sa NurApiInventoryEx(), struct NUR_CMD_INVENTORYEX_PARAMS
 */
enum NUR_INVENTORY_SELSTATE
{
	NUR_SELSTATE_ALL = 0,		/**< All tags respond, ignoring SL flag */
	NUR_SELSTATE_NOTSL = 2,		/**< Only tags with SL deasserted responds */
	NUR_SELSTATE_SL = 3			/**< Only tags with SL asserted responds */
};

/** Possible target sessions for inventory or inventory filters. */
enum NUR_INVENTORY_SESSION
{
	NUR_SESSION_S0 = 0,	/**< Session 0 */
	NUR_SESSION_S1,		/**< Session 1 */
	NUR_SESSION_S2,		/**< Session 2 */
	NUR_SESSION_S3,		/**< Session 3 */
	NUR_SESSION_SL,		/**< SL flag */
};

/** Possible filter actions for extended inventory. */
enum NUR_FILTER_ACTION
{
	NUR_FACTION_0 = 0,	/**< Matching tags: assert SL or inventoried session flag -> A. Non-matching: deassert SL or inventoried session flag -> B. */
	NUR_FACTION_1,		/**< Matching tags: assert SL or inventoried session flag -> A. Non-matching: do nothing. */
	NUR_FACTION_2,		/**< Matching tags: do nothing. Non-matching: deassert SL or inventoried session -> B. */
	NUR_FACTION_3,		/**< Matching tags: negate SL or invert inventoried session flag (A->B, B->A). Non-matching: do nothing. */
	NUR_FACTION_4,		/**< Matching tags: deassert SL or inventoried session flag -> B. Non-matching: assert SL or inventoried session flag -> A. */
	NUR_FACTION_5,		/**< Matching tags: deassert SL or inventoried session flag -> B. Non-matching: do nothing. */
	NUR_FACTION_6,		/**< Matching tags: do nothing. Non-matching: assert SL or inventoried session flag -> A. */
	NUR_FACTION_7,		/**< Matching tags: do nothing. Non-matching: negate SL or invert inventoried session flag (A->B, B->A). */
};

/**
 * Defines inventory read type.
 * @sa NurApiSetInventoryReadConfig()
 */
enum NUR_IRTYPE
{
	NUR_IR_EPCDATA = 0,     /**< EPC + data combined, strip by EPC */
	NUR_IR_DATAONLY,			/**< Duplicates are stripped based on data */
	NUR_IR_LAST = NUR_IR_DATAONLY
};

/** Operation flags.
 * @sa NurApiSetModuleSetup(), NurApiGetModuleSetup(), struct NUR_CMD_LOADSETUP_PARAMS
 */
enum NUR_OPFLAGS
{
	NUR_OPFLAGS_EN_HOPEVENTS = (1L<<0),		/**< Notification NUR_NOTIFY_HOPEVENT is enabled. */
	NUR_OPFLAGS_INVSTREAM_ZEROS = (1L<<1),	/**< Inventory stream frunction will report zero count inventory rounds also. */
	NUR_OPFLAGS_INVENTORY_TID = (1L<<2),	/**< DO NOT USE */
	NUR_OPFLAGS_INVENTORY_READ = (1L<<3),	/**< DO NOT USE */
	/* Keyboard : scan single -> key presses */
	NUR_OPFLAGS_SCANSINGLE_KBD	= (1L<<4),	/**< DO NOT USE */
	NUR_OPFLAGS_STANDALONE_APP1	= (1L<<5),	/**< DO NOT USE */
	NUR_OPFLAGS_STANDALONE_APP2	= (1L<<6),	/**< DO NOT USE */
	NUR_OPFLAGS_EXTIN_EVENTS 	= (1L<<7),
	// Ext out lines 0-3 can be set to predefined state after boot.
	NUR_OPFLAGS_STATE_EXTOUT_0 	= (1L<<8),
	NUR_OPFLAGS_STATE_EXTOUT_1 	= (1L<<9),
	NUR_OPFLAGS_STATE_EXTOUT_2 	= (1L<<10),
	NUR_OPFLAGS_STATE_EXTOUT_3 	= (1L<<11),
	NUR_OPFLAGS_EN_TUNEEVENTS   = (1L<<12),		/**< Notification NUR_NOTIFY_AUTOTUNE is enabled. */
	NUR_OPFLAGS_EN_EXACT_BLF    = (1L<<13),		/**< Return exact BLF in Hz in tag meta data frequency field. Supported only in NUR L2 modules. */
	NUR_OPFLAGS_EN_TAG_PHASE	= (1L<<14),		/**< Return tag phase angle in units of tenths of degrees in tag meta data timestamp field. Supported only in NUR2 modules. */
	NUR_OPFLAGS_EN_NXP_BID		= (1<<15),		/**< NXP Brand ID in NXP UCODE8 tag is enabled */
	NUR_OPFLAGS_EN_IR_MEM_OVERRUN = (1<<16),	/**< Inventory read will report EPC even if there is memory overrun error (f.ex. no user mem bank) */
	NUR_OPFLAGS_EN_PHASE_DIFF	= (1 << 17),	/**< Return tag phase angle difference in units of tenths of degrees in tag meta data timestamp field. Supported only in NUR3 modules. */
};

/**
 * Defines which settings to store module internal non-volatile memory.
 * @sa NurApiStoreCurrentSetup()
 */
enum NUR_STORE_FLAGS
{
	NUR_STORE_RF = (1L<<0),			/**< Store RF settings */
	NUR_STORE_GPIO = (1L<<1),		/**< Store GPIO/Sensor settings */
	NUR_STORE_BAUDRATE = (1L<<2),	/**< Store Baudrate setting */
	NUR_STORE_OPFLAGS = (1L<<3),		/**< Store OpFlags setting. Current modules store opFlags with NUR_STORE_RF and ignore this bit. */
	NUR_STORE_ALL = (NUR_STORE_RF | NUR_STORE_GPIO | NUR_STORE_BAUDRATE | NUR_STORE_OPFLAGS) /**< Store all settings */
};


/**
 * Defines error flags in the custom hoptable set command.
 * @sa NurApiSetCustomHoptableEx()
 */
enum NUR_CUSTHOP_ERROR
{
	NUR_CHERR_COUNT = (1L<<0),
	NUR_CHERR_CHTIME = (1L<<1),
	NUR_CHERR_PAUSETIME = (1L<<2),
	NUR_CHERR_LF = (1L<<3),
	NUR_CHERR_TARI = (1L<<4),
	NUR_CHERR_SIZE = (1L<<5),
	NUR_CHERR_FREQ = (1L<<6),
	NUR_CHERR_TXLIMIT = (1L<<7)
};

/**
 * How a NUR binary file was recognized by the full NurApi. Not used by NurMicroApi.
 */
enum NUR_BINFILEFORMAT
{
	NUR_FILE_NONE = 0,		/**< Not recognized at all */
	NUR_FILE_NURLDR,		/**< NUR05W L1 bootloader. */
	NUR_FILE_NURAPP,		/**< NUR05W L1 application. */
	NUR_FILE_XNURLDR,		/**< XNUR bootloader. */
	NUR_FILE_XNURAPP,		/**< XNUR application. */
	NUR_FILE_NUR05WL2LDR,	/**< NUR05WL2 bootloader. */
	NUR_FILE_NUR05WL2APP	/**< NUR05WL2 application. */
};

/**
 * How the device capabilities are presented in the flag field 1.
 * @sa NurApiGetDeviceCaps(), struct NUR_CMD_DEVCAPS_RESP
 */
enum NUR_DEVCAPS_F1
{
	NUR_DC_RXDECFM0		= (1L<<0),	/**< RX modulation FM0. */
	NUR_DC_RXDECM2		= (1L<<1), 	/**< RX modulation Miller-2. */
	NUR_DC_RXDECM4		= (1L<<2), 	/**< RX modulation Miller-4. */
	NUR_DC_RXDECM8		= (1L<<3), 	/**< RX modulation Miller-8. */

	NUR_DC_RXLF40k		= (1L<<4), 	/**< Backscatter LF of 40kHz. */
	NUR_DC_RXLF80k		= (1L<<5), 	/**< Backscatter LF of 80kHz. */
	NUR_DC_RXLF160k		= (1L<<6), 	/**< Backscatter LF of 160kHz. */
	NUR_DC_RXLF256k		= (1L<<7), 	/**< Backscatter LF of 256kHz. */
	NUR_DC_RXLF320k		= (1L<<8), 	/**< Backscatter LF of 320kHz. */
	NUR_DC_RXLF640k		= (1L<<9), 	/**< Backscatter LF of 640kHz. */
	NUR_DC_RXLFres1		= (1L<<10), 	/**< Reserved LF 1. */
	NUR_DC_RXLFres2		= (1L<<11), 	/**< Reserved LF 2. */

	NUR_DC_HASBEEP		= (1L<<12), 	/**< The device has beeper available. */
	NUR_DC_HASLIGHT		= (1L<<13), 	/**< The device has light sensor available. */
	NUR_DC_HASTAP		= (1L<<14), 	/**< The device has tap sensor available. */
	NUR_DC_ANTTUNE		= (1L<<15), 	/**< The antenna or antennas in this device can be tuned. */
	NUR_DC_CHSCANNER	= (1L<<16),	/**< This module can run channel scan. */
	NUR_DC_INVREAD		= (1L<<17),	/**< This module can run inventory + read. */
	NUR_DC_ANTPOWER		= (1L<<18),  /**< This module supports per antenna power setting. */
	NUR_DC_POWEROFS		= (1L<<19),  /**< This module supports per antenna low power setting offset -1...1. */
	NUR_DC_BEAMANTENNA	= (1L<<20),  /**< This module supports beam forming antenna. */
	NUR_DC_FETCHSINGLE	= (1L<<21),  /**< This module supports fetching tags one by one. */
	NUR_DC_ANTENNAMAP	= (1L<<22),  /**< This module provides antenna mapping information. */
	NUR_DC_GEN2VER2		= (1L<<23),  /**< The module FW supports Gen2 version 2 at some level. */
	NUR_DC_RFPROFILE	= (1L<<24),  /**< The module FW supports RF profile setting. */
	NUR_DC_DIAG		= (1L<<25),	/**< This module FW supports diagnostics commands. */
	NUR_DC_TAGPHAS		= (1L<<26),	/**< This module FW supports tag phase info. see NUR_OPFLAGS_EN_TAG_PHASE */
	NUR_DC_SLEEP		= (1L<<27),	/**< This module FW supports sleep. See NUR_SETUP_TO_SLEEP_TIME */
	NUR_DC_PHASEDIFF	= (1L<<28),	/**< This module FW supports tag phase diff info. see NUR_OPFLAGS_EN_PHASE_DIFF */
	NUR_DC_GEN2X		= (1L<<29),	/**< The module FW supports impinj Gen2X at some level. */
	NUR_DC_LASTBITF1	= (1L<<30),	/**< Next available bit for future extensions. */
};

/** Flag field 1 'all device caps' bitmask. */
#define NUR_DC_F1MASK	(NUR_DC_LASTBITF1-1)
/** Flag field 1 RX decoding mask. */
#define NUR_DC_RXDECMASK	(0x0F)
/** Flag field 1 'all RX decodings' mask. */
#define NUR_DC_RXDECALL		NUR_DC_RXDECMASK
/** Flag field 1 link frequency mask. */
#define NUR_DC_RXLFMASK		(0xFF << 4)
/** Flag field 1 sensor mask. */
#define NUR_DC_SENSOR_MASK	(0x03 << 13)

/**
 * RFID Chip version.
 * @sa NurApiGetDeviceCaps(), struct NUR_CMD_DEVCAPS_RESP
 */
enum NUR_CHIPVER
{
	/** Chip version AS3992 */
	NUR_CHIPVER_AS3992 = 1,
	/** Chip version AS3993 */
	NUR_CHIPVER_AS3993 = 2,
	/** Chip version R2000 */
	NUR_CHIPVER_R2000 = 3,
	/** Chip version R2000D */
	NUR_CHIPVER_R2000D = 4,
	/** Chip version E310 */
	NUR_CHIPVER_E310 = 5,
	/** Chip version E510 */
	NUR_CHIPVER_E510 = 6,
	/** Chip version E710 */
	NUR_CHIPVER_E710 = 7,
	/** Chip version E910 */
	NUR_CHIPVER_E910 = 8
};

/**
 * Module type.
 * @sa NurApiGetDeviceCaps(), struct NUR_CMD_DEVCAPS_RESP
 */
enum NUR_MODULETYPE
{
	/** Module type NUR05W */
	NUR_MODULETYPE_NUR05W = 1,
	/** Module type NUR05WL */
	NUR_MODULETYPE_NUR05WL = 2,
	/** Module type NUR05WL2 */
	NUR_MODULETYPE_NUR05WL2 = 3,
	/** Module type NUR10W (1W module)*/
	NUR_MODULETYPE_NUR10W = 4,
	/** Module type NUR2-1W (1W module)*/
	NUR_MODULETYPE_NUR2_1W = 5,
	/** Module type NUR2-01W */
	NUR_MODULETYPE_NUR2_01W = 6,
	/** Module type NUR3IE-1W */
	NUR_MODULETYPE_NUR3IE_1W = 7,
	/** Module type NUR3FR-1W */
	NUR_MODULETYPE_NUR3FR_1W = 8,
	/** Module type NUR3MOD-1W */
	NUR_MODULETYPE_NUR3MOD_1W = 9,
	/** Module type NUR3IR-1W */
	NUR_MODULETYPE_NUR3IR_1W = 10,
	/** Module type NUR3MOD-0W1 */
	NUR_MODULETYPE_NUR3MOD_0W1 = 11,
	/** Module type NUR3MOD-0W5 */
	NUR_MODULETYPE_NUR3MOD_0W5 = 12,
	/** Module type NUR3IOLINK-1W */
	NUR_MODULETYPE_NUR3IOLINK_1W = 13,
	/** Module type NUR3FR26-1W */
	NUR_MODULETYPE_NUR3FR26_1W = 14
};

/**
 * Types of grid antenna tuning.
 */
enum NUR_GANT_TUNE
{
	/** Fastest, least number of iterations. */
	GANT_TUNE_FAST = 0,
	/** Medium number of iterations. */
	GANT_TUNE_MEDIUM,
	/** Most number of iterations. */
	GANT_TUNE_WIDE
};

/**
 * WLAN status bits
 */
enum WLAN_STATUS
{
    STATUS_BIT_CONNECTION = (1<<0),		/**< the device is connected to the AP */
    STATUS_BIT_STA_CONNECTED = (1<<1),  /**< client is connected to device */
    STATUS_BIT_IP_ACQUIRED = (1<<2),    /**< the device has acquired an IP */
    STATUS_BIT_IP_LEASED = (1<<3),      /**< the device has leased an IP */
    STATUS_BIT_CONNECTION_FAILED = (1<<4), /**< failed to connect to device */
};

/**
 * Flags for diagnostics configuration.
 * @sa NurApiDiagGetConfig
 * @sa NurApiDiagSetConfig
 */
enum NUR_DIAG_CFG_FLAGS
{
    NUR_DIAG_CFG_NOTIFY_NONE = 0,               /**< Never send diagnostics report notification */
    NUR_DIAG_CFG_NOTIFY_PERIODIC = (1<<0),      /**< Send diagnostics report notification periodically. */
    NUR_DIAG_CFG_NOTIFY_WARN = (1<<1),          /**< Send diagnostics report notification on warning/error. */
    NUR_DIAG_CFG_FW_ERROR_LOG = (1<<2),         /**< Module sends error log messages. Messages are prefixed with "FW:". @sa NUR_NOTIFY_DEBUGMSG */
    NUR_DIAG_CFG_FW_DEBUG_LOG = (1<<3),         /**< Module sends verbose debug log messages. Messages are prefixed with "FW:". @sa NUR_NOTIFY_DEBUGMSG */
};

/**
 * Flags for NurApiDiagGetReport function.
 * @sa NurApiDiagGetReport
 */
enum NUR_DIAG_GETREPORT_FLAGS
{
    NUR_DIAG_GETREPORT_NONE = 0,                /**< None */
    NUR_DIAG_GETREPORT_RESET_STATS = (1<<0),    /**< Reset all diagnostics statistics to zero. */
};

/**
 * Flags for diagnostics report. see struct NUR_DIAG_REPORT.
 * @sa struct NUR_CMD_DIAG_CFG_PARAMS
 * @sa NurApiDiagGetReport
 */
enum NUR_DIAG_REPORT_FLAGS
{
    NUR_DIAG_REPORT_PERIODIC = (1<<0),  /**< Set in NUR_CMD_DIAG_CFG_PARAMS.flags when module sends periodic report. */
    NUR_DIAG_REPORT_TEMP_HIGH = (1<<1), /**< Set in NUR_CMD_DIAG_CFG_PARAMS.flags if module temperature is high. Host application SHOULD stop performing RF operations for a while. */
    NUR_DIAG_REPORT_TEMP_OVER = (1<<2), /**< Set in NUR_CMD_DIAG_CFG_PARAMS.flags if module temperature is over limits. All RF operations will fail with error NUR_ERROR_OVER_TEMP in this stage. */
    NUR_DIAG_REPORT_LOWVOLT = (1<<3),   /**< Set in NUR_CMD_DIAG_CFG_PARAMS.flags if low voltage is detected. All RF operations will fail with error NUR_ERROR_LOW_VOLTAGE in this stage. */
};

/** Maximum length of the USB HID keyboard format string in characters, see NurApiHidSetFormat(). */
#define NUR_HID_FORMAT_MAX_LEN	128
/** Maximum length of the text of NurApiHidTest() in characters. */
#define NUR_HID_TEST_MAX_LEN	32
/** Shortest hostQuietMs the module accepts, in milliseconds. */
#define NUR_HID_HOSTQUIET_MIN	500

/**
 * USB HID keyboard mode, NUR_HID_CONFIG.mode.
 * @sa NurApiHidSetConfig
 */
enum NUR_HID_MODE
{
	NUR_HID_MODE_OFF = 0,		/**< The module is a USB serial port only. */
	NUR_HID_MODE_KEYBOARD,		/**< The module is a USB serial port and a USB keyboard that types the tags it reads. */
};

/**
 * What starts reading in USB HID keyboard mode, NUR_HID_CONFIG.triggers. Bits can be combined.
 * @sa NurApiHidSetConfig
 */
enum NUR_HID_TRIGGER
{
	NUR_HID_TRIGGER_AUTO = (1<<0),	/**< Read all the time. */
	NUR_HID_TRIGGER_GPIO = (1<<1),	/**< Read when a GPIO or sensor input configured to scan a single tag or to inventory fires. */
	NUR_HID_TRIGGER_LED = (1<<2),	/**< Read when the lock key is pressed twice on the host keyboard. */
};

/**
 * Keyboard layout the host uses, NUR_HID_CONFIG.layout.
 * @sa NurApiHidSetConfig
 */
enum NUR_HID_LAYOUT
{
	NUR_HID_LAYOUT_US = 0,		/**< United States. */
	NUR_HID_LAYOUT_DE,			/**< Germany. */
	NUR_HID_LAYOUT_FR,			/**< France. */
	NUR_HID_LAYOUT_UK,			/**< United Kingdom. */
	NUR_HID_LAYOUT_NORDIC,		/**< Finland and Sweden. */
};

/**
 * USB HID keyboard output options, NUR_HID_CONFIG.options.
 * @sa NurApiHidSetConfig
 */
enum NUR_HID_OPTION
{
	NUR_HID_OPTION_NUMPAD_DIGITS = (1<<0),	/**< Type digits with the numeric keypad keys. */
	NUR_HID_OPTION_CAPSLOCK_COMP = (1<<1),	/**< Type the right letter case also when Caps Lock is on in the host. */
	NUR_HID_OPTION_UPPERCASE_HEX = (1<<2),	/**< Type the hexadecimal digits A-F in upper case. */
};

/**
 * Lock key of the host keyboard used as a trigger, NUR_HID_CONFIG.ledKey.
 * @sa NurApiHidSetConfig
 */
enum NUR_HID_LEDKEY
{
	NUR_HID_LEDKEY_NUMLOCK = 0,		/**< Num Lock. */
	NUR_HID_LEDKEY_CAPSLOCK,		/**< Caps Lock. */
	NUR_HID_LEDKEY_SCROLLLOCK,		/**< Scroll Lock. */
};

/**
 * What the lock key trigger starts, NUR_HID_CONFIG.ledAction.
 * @sa NurApiHidSetConfig
 */
enum NUR_HID_LEDACTION
{
	NUR_HID_LEDACTION_SINGLE = 0,	/**< Read and type the strongest tag. */
	NUR_HID_LEDACTION_INVENTORY,	/**< Read and type every new tag until none is found. */
};

/**
 * Field mask bits of NurApiHidSetConfig(), in the order of the NUR_HID_CONFIG members.
 * @sa NurApiHidSetConfig
 * @sa NurApiHidGetConfig
 */
enum NUR_HID_FIELD
{
	NUR_HID_FIELD_MODE = (1<<0),			/**< mode */
	NUR_HID_FIELD_TRIGGERS = (1<<1),		/**< triggers */
	NUR_HID_FIELD_LAYOUT = (1<<2),			/**< layout */
	NUR_HID_FIELD_OPTIONS = (1<<3),			/**< options */
	NUR_HID_FIELD_KEYDELAY = (1<<4),		/**< keyDelayMs */
	NUR_HID_FIELD_LEDKEY = (1<<5),			/**< ledKey */
	NUR_HID_FIELD_LEDACTION = (1<<6),		/**< ledAction */
	NUR_HID_FIELD_HOLDOFF = (1<<7),			/**< holdOffMs */
	NUR_HID_FIELD_HOSTQUIET = (1<<8),		/**< hostQuietMs */
	NUR_HID_FIELD_AUTOINTERVAL = (1<<9),	/**< autoIntervalMs */
	NUR_HID_FIELD_ALL = 0x3FF				/**< All fields. */
};

/**
 * USB HID keyboard state bits, NUR_CMD_HIDCONFIG_CFG_RESP.state.
 * @sa NurApiHidGetConfig
 */
enum NUR_HID_STATE
{
	NUR_HID_STATE_USB_KEYBOARD = (1<<0),	/**< The module presents a keyboard to the USB host since its last start. */
	NUR_HID_STATE_READY = (1<<1),			/**< The USB host has taken the keyboard into use. */
	NUR_HID_STATE_PAUSED = (1<<2),			/**< Typing is paused because a host uses the NUR protocol. */
};

/**
 * Gen2X control flags.
 * @sa struct NUR_GEN2X_CONFIG
 * @sa NurApiGetGen2XConfig
 * @sa NurApiSetGen2XConfig
 */
enum NUR_GEN2X_FLAGS
{
    NUR_GEN2X_ENABLE_SCANID         = (1 << 0),     /**< Enable ScanId feature */
    NUR_GEN2X_ENABLE_TAGFOCUS       = (1 << 1),     /**< Enable TagFocus feature */
    NUR_GEN2X_ENABLE_FASTID         = (1 << 2),     /**< Enable FastID feature */
    NUR_GEN2X_ACCEPT_CRC5_CRC5PLUS  = (1 << 3),     /**< Enable accepting both CRC5 and CRC5Plus for CR protection */
    NUR_GEN2X_POWER_BOOST           = (1 << 4),     /**< Enable gen2v3 power boost feature */
    NUR_GEN2X_ENABLE_PROTECTED_MODE = (1 << 5),     /**< Enable protected mode feature */
    NUR_GEN2X_ALL_FLAGS             = 0x3F          /**< All supported flags */
};

/**
 * NurApi error codes
 */
enum NUR_ERRORCODES
{
	/** Call succeeded; Same as NUR_NO_ERROR  */
	NUR_SUCCESS = 0,
	/** Call succeeded; Same as NUR_SUCCESS */
	NUR_NO_ERROR = NUR_SUCCESS,
	/** Invalid command sent to module */
	NUR_ERROR_INVALID_COMMAND,
	/** Invalid packet length sent to module */
	NUR_ERROR_INVALID_LENGTH,
	/** Command parametr(s) out of range */
	NUR_ERROR_PARAMETER_OUT_OF_RANGE,
	/** Data receive timeout */
	NUR_ERROR_RECEIVE_TIMEOUT,
	/** Invalid command parameter(s); Invalid function parameter(s) */
	NUR_ERROR_INVALID_PARAMETER,
	/** Programming failure */
	NUR_ERROR_PROGRAM_FAILED,
	/** Parameter mismatch */
	NUR_ERROR_PARAMETER_MISMATCH,
	/** HW mismatch */
	NUR_ERROR_HW_MISMATCH,
	NUR_ERROR_RESERVED1,
	/** Page programming failure */
	NUR_ERROR_PAGE_PROGRAM,
	/** Memory check failed */
	NUR_ERROR_CRC_CHECK,
	/** CRC mismatch in parameter */
	NUR_ERROR_CRC_MISMATCH,
	/** Device not ready or region that is being programmed is not unlocked */
	NUR_ERROR_NOT_READY,
	/** Module application not present */
	NUR_ERROR_APP_NOT_PRESENT,

	/** Generic, non-interpreted / unexpected error */
	NUR_ERROR_GENERAL = 0x10,
	/** Device wants to have last packet again due to the transfer failure. */
	NUR_ERROR_RESEND_PACKET,

	/** No tag(s) found */
	NUR_ERROR_NO_TAG = 0x20,
	/** Air error */
	NUR_ERROR_RESP_AIR,
	/** G2 select error */
	NUR_ERROR_G2_SELECT,
	/** G2 select data missing */
	NUR_ERROR_MISSING_SELDATA,
	/** G2 access error */
	NUR_ERROR_G2_ACCESS,

	/** G2 Read error, unspecified */
	NUR_ERROR_G2_READ = 0x30,
	/** G2 Partially successful read */
	NUR_ERROR_G2_RD_PART,
	/** G2 Write error, unspecified */
	NUR_ERROR_G2_WRITE = 0x40,
	/** G2 Partially successful write */
	NUR_ERROR_G2_WR_PART,
	/** G2 Tag read responded w/ error */
	NUR_ERROR_G2_TAG_RESP,

	/** Special error; Some additional debug data is returned with this error */
	NUR_ERROR_G2_SPECIAL = 0x50,

	/** HW error */
	NUR_ERROR_READER_HW = 0x60,
	/** Antenna too bad */
	NUR_ERROR_BAD_ANTENNA,
	/** Low voltage */
	NUR_ERROR_LOW_VOLTAGE,
	/** Over temperature */
	NUR_ERROR_OVER_TEMP,

	/** Invalid handle passed to function */
	NUR_ERROR_INVALID_HANDLE = 0x1000,
	/** Transport error */
	NUR_ERROR_TRANSPORT,
	/** Transport not connected */
	NUR_ERROR_TR_NOT_CONNECTED,
	/** Transport timeout */
	NUR_ERROR_TR_TIMEOUT,
	/** Buffer too small */
	NUR_ERROR_BUFFER_TOO_SMALL,
	/** Functionality not supported */
	NUR_ERROR_NOT_SUPPORTED,
	/** Packet contains no payload */
	NUR_ERROR_NO_PAYLOAD,
	/** Packet is invalid */
	NUR_ERROR_INVALID_PACKET,
	/** Packet too long */
	NUR_ERROR_PACKET_TOO_LONG,
	/** Packet Checksum failure */
	NUR_ERROR_PACKET_CS_ERROR,
	/** Data not in WORD boundary */
	NUR_ERROR_NOT_WORD_BOUNDARY,
	/** File not found */
	NUR_ERROR_FILE_NOT_FOUND,
	/** File error; not in NUR format */
	NUR_ERROR_FILE_INVALID,
	/** NUR file and module's MCU architecture mismatch  */
	NUR_ERROR_MCU_ARCH,

	/** The specified memory location does not exists or the EPC length field is not supported by the tag */
	NUR_ERROR_G2_TAG_MEM_OVERRUN,
	/** The specified memory location is locked and/or permalocked and is either not writeable or not readable */
	NUR_ERROR_G2_TAG_MEM_LOCKED,
	/** The tag has insufficient power to perform the memory-write operation */
	NUR_ERROR_G2_TAG_INSUF_POWER,
	/** The tag does not support error-specific codes */
	NUR_ERROR_G2_TAG_NON_SPECIFIC,
	/** Transport suspended error */
	NUR_ERROR_TR_SUSPENDED,
	/** TCP/IP Server error. Not returned by this API itself, only by transport functions that use it */
	NUR_ERROR_SERVER,
};

/** @} */ // end of API

#define NUR_API
#define NURAPICONV

#include "NurProtocol.h"

//#define LOGIFERROR(x) if ((x) != NUR_NO_ERROR) printf("ERROR %d @ %s %d\n", (x), __FILE__, __LINE__);
//#define RETLOGERROR(x) { printf("ERROR %d @ %s %d\n", (x), __FILE__, __LINE__); return (x); }
#ifndef LOGIFERROR
 #define LOGIFERROR(x) do { } while(0)
#endif
#ifndef RETLOGERROR
 #define RETLOGERROR(x) return (x)
#endif

// --- Handle and transport ---

struct NUR_API_HANDLE;

/** Transport read function, provided by the application.
 *
 * Read whatever has arrived, up to bufferLen bytes, into buffer. When nothing arrives, wait about
 * 1 ms and return NUR_ERROR_TR_TIMEOUT: the API has no clock of its own, so its timeouts count
 * calls to this function and this wait makes them approximately milliseconds.
 * Always set *bytesRead, also to 0 on timeout: the API reuses the previous value otherwise.
 *
 * @return NUR_SUCCESS with *bytesRead > 0, NUR_ERROR_TR_TIMEOUT when nothing arrived, or
 *         another NUR_ERROR_* code (e.g. NUR_ERROR_TR_NOT_CONNECTED) when the link failed.
 */
typedef int (*pTransportReadDataFunction)(struct NUR_API_HANDLE *hNurApi, uint8_t *buffer, uint32_t bufferLen, uint32_t *bytesRead);
/** Transport write function, provided by the application.
 *
 * Send all bufferLen bytes and set *bytesWritten. Do not return before the data is sent or
 * copied elsewhere: the API reuses the buffer right after this returns.
 *
 * @return NUR_SUCCESS, or a NUR_ERROR_* code.
 */
typedef int (*pTransportWriteDataFunction)(struct NUR_API_HANDLE *hNurApi, uint8_t *buffer, uint32_t bufferLen, uint32_t *bytesWritten);

/** Callback for a received packet that no command is waiting for; the packet is in
 *  hNurApi->resp (for IgnoredByteHandler the byte is hNurApi->RxBuffer[0] and resp is not
 *  updated). Do not call NurApi functions from it: the call in progress would be broken. */
typedef void (*pUnsolEventHandler)(struct NUR_API_HANDLE *hNurApi);

/** Callback for each fetched tag (NurApiFetchTags(), NurApiFetchTagAt()). The tag is valid only
 *  during the call. Return NUR_SUCCESS to continue, non-zero to stop fetching. */
typedef int (*pFetchTagsFunction)(struct NUR_API_HANDLE *hNurApi, struct NUR_IDBUFFER_ENTRY *tag);

/** The API handle: transport functions, buffers and the last response.
 *
 * The API keeps no other state per handle and allocates no memory. Zero the handle, set the
 * transport functions and the buffers, then call NurApi functions with it. The packet parser
 * has one global state, so use one handle at a time, from one thread.
 */
struct NUR_API_HANDLE
{
	void *UserData;	/**< For the application, e.g. the transport's state. Not used by the API. */

	pTransportReadDataFunction TransportReadDataFunction;	/**< Required: reads from the link. */
	pTransportWriteDataFunction TransportWriteDataFunction;	/**< Required: writes to the link. */

	pUnsolEventHandler UnsolEventHandler;	/**< Optional: called for each notification (NUR_NOTIFY_*), also during other commands. */
    pUnsolEventHandler UnexpectedCmdHandler;	/**< Optional: called for a response to a command other than the one being waited for. */
    pUnsolEventHandler IgnoredByteHandler;	/**< Optional: called for each byte received between packets that is not the 0xA5 start byte. */

	uint8_t *TxBuffer;	/**< Required: buffer for one outgoing command; also stages received bytes. Not bounds-checked when a command is built: size it for the largest command sent. */
	uint32_t TxBufferLen;	/**< Size of TxBuffer in bytes. */

	uint8_t *RxBuffer;	/**< Required: buffer for one complete response; must hold the largest response received. */
	uint32_t RxBufferLen;	/**< Size of RxBuffer in bytes. */
	uint32_t RxBufferUsed;	/**< Owned by the API. */

	uint32_t respLen;	/**< Set by the API: payload bytes in resp after cmd and status. */
	struct NUR_CMD_RESP *resp;	/**< Set by the API: the last response, in RxBuffer. Overwritten by the next call. */
};

// --- Connection and module info ---

/** Check that the module answers.
 *
 * Use it after power-up or after opening the link, repeating until it succeeds: the module
 * needs a moment to start.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @return NUR_SUCCESS, or a NUR_ERROR_* code (NUR_ERROR_TR_TIMEOUT when nothing answers).
 * @sa NurApiGetMode()
 */
NUR_API int NURAPICONV NurApiPing(struct NUR_API_HANDLE *hNurApi);

/** Get which firmware the module is running: 'A' application or 'B' bootloader.
 *
 * RFID functions work only in the application. The bootloader is used for firmware updates.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param mode    Receives 'A' or 'B'. Not changed on error.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiEnterBoot(), NurApiGetVersions()
 */
int NURAPICONV NurApiGetMode(struct NUR_API_HANDLE *hNurApi, char *mode);

/** Get the versions of the running firmware and of the other firmware stored in the module.
 *
 * The result is in hApi->resp->versions (struct NUR_CMD_VERSION_RESP): mode is 'A' or 'B';
 * vMajor.vMinor-vBuild is the running firmware, otherMajor.otherMinor-otherBuild the other one
 * (the bootloader when the application runs). The build fields are characters, e.g. 'A'.
 *
 * @param hApi Handle with transport and buffers set up.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiGetReaderInfo()
 */
NUR_API int NURAPICONV NurApiGetVersions(struct NUR_API_HANDLE *hApi);

/** Get the module's serial number, name, hardware version and antenna and GPIO counts.
 *
 * The result is in hNurApi->resp->readerinfo (struct NUR_CMD_READERINFO_RESP). The strings are
 * not NUL-terminated: use the matching *Len field (e.g. serialLen) for each one.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @return NUR_SUCCESS, NUR_ERROR_INVALID_PACKET if the response is malformed, or another
 *         NUR_ERROR_* code.
 * @sa NurApiGetVersions(), NurApiGetDeviceCaps()
 */
NUR_API int NURAPICONV NurApiGetReaderInfo(struct NUR_API_HANDLE *hNurApi);

/** Get the module's capabilities: supported features, TX power range, chip and module type.
 *
 * The result is in hNurApi->resp->devcaps (struct NUR_CMD_DEVCAPS_RESP). flagSet1 holds
 * NUR_DC_* feature bits (enum NUR_DEVCAPS_F1); maxTxdBm and txAttnStep give the TX level range
 * (TX level n means maxTxdBm - n * txAttnStep dBm); chipVersion is a NUR_CHIPVER_* value and
 * moduleType a NUR_MODULETYPE_* value.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiGetReaderInfo()
 */
NUR_API int NURAPICONV NurApiGetDeviceCaps(struct NUR_API_HANDLE *hNurApi);

/** Copy the module's firmware information string into a buffer.
 *
 * The copy has exactly hNurApi->respLen characters and is NUL-terminated only if the module's
 * string ends before that. Make buf one byte longer than needed and terminate it yourself.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param buf     Receives the string.
 * @param buflen  Size of buf in bytes.
 * @return NUR_SUCCESS, NUR_ERROR_BUFFER_TOO_SMALL if buflen is smaller than the string, or
 *         another NUR_ERROR_* code.
 * @sa NurApiGetVersions()
 */
NUR_API int NURAPICONV NurApiGetFWINFO(struct NUR_API_HANDLE *hNurApi, char *buf, uint16_t buflen);

/** Get the frequency plan of a region.
 *
 * The result is in hNurApi->resp->regioninfo (struct NUR_CMD_REGIONINFO_RESP): base frequency
 * and channel spacing in kHz, channel count, channel time in ms and the NUL-terminated name.
 *
 * @param hNurApi  Handle with transport and buffers set up.
 * @param regionId Region to query, a NUR_REGIONID_* value; NUR_REGIONID_CURRENT for the current one.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiGetModuleSetup()
 */
NUR_API int NURAPICONV NurApiGetRegionInfo(struct NUR_API_HANDLE *hNurApi, uint8_t regionId);

/** Get the antenna ID to name mapping of the reader (e.g. "Internal", "Beam1").
 *
 * Needs firmware support (NUR_DC_ANTENNAMAP in the device caps).
 *
 * @param hNurApi      Handle with transport and buffers set up.
 * @param antennaMap   Array of maxnMappings entries that receives the mappings; the names are
 *                     NUL-terminated.
 * @param nrMappings   Receives the number of entries written.
 * @param maxnMappings Number of entries in antennaMap; further mappings are left out.
 * @return NUR_SUCCESS, NUR_ERROR_INVALID_PACKET if the response is malformed, or another
 *         NUR_ERROR_* code.
 * @sa NurApiGetDeviceCaps()
 */
int NURAPICONV NurApiGetAntennaMap(struct NUR_API_HANDLE *hNurApi, struct NUR_ANTENNA_MAPPING *antennaMap, uint8_t *nrMappings, uint8_t maxnMappings);

/** Change the baud rate of the module's serial port.
 *
 * Reconfigure the host side of the link to the new rate after this returns. The change is lost when
 * the module restarts unless it is stored with NurApiStoreCurrentSetup() and the NUR_STORE_BAUDRATE
 * flag; not all modules use the stored rate at start-up. USB-connected modules do not use the baud
 * rate.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param setting New rate, a NUR_BR_* value (enum NUR_BAUDRATE), e.g. NUR_BR_115200.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiGetBaudrate()
 */
NUR_API int NURAPICONV NurApiSetBaudrate(struct NUR_API_HANDLE *hNurApi, uint8_t setting);

/** Get the baud rate setting of the module's serial port.
 *
 * The result is in hNurApi->resp->baudrate.setting, a NUR_BR_* value.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiSetBaudrate()
 */
NUR_API int NURAPICONV NurApiGetBaudrate(struct NUR_API_HANDLE *hNurApi);

/** Restart the module.
 *
 * The module answers, then restarts and sends the NUR_NOTIFY_BOOT notification when it is up
 * again. Settings that were not stored with NurApiStoreCurrentSetup() are lost. A USB-connected
 * module re-enumerates, so its serial port disappears for a moment.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiEnterBoot(), NurApiWaitEvent()
 */
int NURAPICONV NurApiModuleRestart(struct NUR_API_HANDLE *hNurApi);

// --- Module setup ---

/** Read the module setup: TX level, region, antennas, inventory Q/session/rounds and more.
 *
 * Only the settings whose NUR_SETUP_* flag is set in setupFlags are read. The result is in
 * hNurApi->resp->loadsetup (struct NUR_CMD_LOADSETUP_PARAMS); fields that were not requested
 * are zero.
 *
 * @param hNurApi    Handle with transport and buffers set up.
 * @param setupFlags NUR_SETUP_* bits (enum NUR_MODULESETUP_FLAGS) of the settings to read, or
 *                   NUR_SETUP_ALL.
 * @return NUR_SUCCESS, NUR_ERROR_INVALID_PARAMETER if setupFlags has no valid bit, or another
 *         NUR_ERROR_* code.
 * @sa NurApiSetModuleSetup(), NurApiStoreCurrentSetup()
 */
NUR_API int NURAPICONV NurApiGetModuleSetup(struct NUR_API_HANDLE *hNurApi, uint32_t setupFlags);

/** Change the module setup.
 *
 * Only the fields whose NUR_SETUP_* flag is set in params->flags are sent; the others are ignored.
 * The change is volatile: it is lost when the module restarts unless it is stored with
 * NurApiStoreCurrentSetup(). After NUR_SUCCESS, or when the module rejects a value, the values the
 * module now uses are in hNurApi->resp->loadsetup; the valid fields of a rejected call are still
 * applied. When params->flags has no valid bit, nothing is sent and resp is not updated. With
 * NUR_SETUP_ALL the command is about 100 bytes: size the TX buffer for it.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param params  New values; params->flags selects which ones are applied.
 * @return NUR_SUCCESS, NUR_ERROR_INVALID_PARAMETER if params->flags has no valid bit or the
 *         module rejects a value, or another NUR_ERROR_* code.
 * @sa NurApiGetModuleSetup(), NurApiStoreCurrentSetup()
 */
NUR_API int NURAPICONV NurApiSetModuleSetup(struct NUR_API_HANDLE *hNurApi, struct NUR_CMD_LOADSETUP_PARAMS *params);

/** Store the current settings in the module's non-volatile memory, so they survive a restart.
 *
 * Writes flash in the module: store once after configuring, not in a loop.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param flags   NUR_STORE_* bits (enum NUR_STORE_FLAGS) of what to store, e.g. NUR_STORE_RF
 *                for the module setup or NUR_STORE_ALL.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiSetModuleSetup(), NurApiSetBaudrate()
 */
NUR_API int NURAPICONV NurApiStoreCurrentSetup(struct NUR_API_HANDLE *hNurApi, uint8_t flags);

// --- Inventory ---

/** Empty the module's tag buffer.
 *
 * Inventories add the tags they find to this buffer, so clear it before an inventory unless
 * you want the results of several inventories together.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiInventory(), NurApiFetchTags()
 */
NUR_API int NURAPICONV NurApiClearTags(struct NUR_API_HANDLE *hNurApi);

/** Run an inventory: find the tags in the field and store them in the module's tag buffer.
 *
 * The counts are in hNurApi->resp->inventory (struct NUR_CMD_INVENTORY_RESP): numTagsFound in
 * this inventory, numTagsMem in the tag buffer, roundsDone, collisions and the final Q. Then
 * read the tags with NurApiFetchTags() or NurApiFetchTagAt(). Uses the DEF_LONG_TIMEOUT timeout.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param params  Q and rounds (0 = automatic) and session (NUR_SESSION_S0-S3) for this
 *                inventory, or NULL to use the module setup's values.
 * @return NUR_SUCCESS, NUR_ERROR_NO_TAG when no tag answered (normally not a failure), or
 *         another NUR_ERROR_* code. With several antennas, NUR_ERROR_NO_TAG can mean that only the
 *         last antenna found none: check numTagsMem too.
 * @sa NurApiClearTags(), NurApiInventoryEx(), NurApiFetchTagAt()
 */
NUR_API int NURAPICONV NurApiInventory(struct NUR_API_HANDLE *hNurApi,
							   struct NUR_CMD_INVENTORY_PARAMS *params);

/** Run an inventory with Gen2 Select filters, so that only matching tags answer.
 *
 * The filters (struct NUR_CMD_INVENTORYEX_FILTER) set the SL or session flag of matching tags; the
 * inventory then queries tags by inventorySelState and inventoryTarget. Results and the
 * DEF_LONG_TIMEOUT timeout are as for NurApiInventory(), but each call uses only the next enabled
 * antenna, and finding no tags is not an error.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param params  Inventory settings and up to NUR_MAX_FILTERS filters (filterCount). Do not
 *                pass NULL: the module then runs no inventory (it only stops an InventoryEx
 *                stream) and returns NUR_SUCCESS without a result.
 * @return NUR_SUCCESS, also when no tag answered (numTagsFound is then 0),
 *         NUR_ERROR_INVALID_PARAMETER if filterCount is too large, or another NUR_ERROR_* code.
 * @sa NurApiInventory(), enum NUR_FILTER_ACTION, enum NUR_INVENTORY_SELSTATE
 */
NUR_API int NURAPICONV NurApiInventoryEx(struct NUR_API_HANDLE *hNurApi,
										struct NUR_CMD_INVENTORYEX_PARAMS *params);

/** Read all tags in the module's tag buffer in one response and pass each one to a callback.
 *
 * The RX buffer must hold the whole response, which grows with the number of tags (up to
 * NUR_MAX_RCV_SZ): with a small RX buffer use NurApiFetchTagAt() instead. The tag passed to tagFunc
 * points into the RX buffer and is valid only during the call. With inventory read active and
 * includeMeta set, the read data follows the EPC: epcData + epcLen, dataLen bytes. Without
 * includeMeta the module leaves the data out.
 *
 * @param hNurApi         Handle with transport and buffers set up.
 * @param includeMeta     Non-zero to get RSSI, timestamp, frequency, PC word and channel with each
 *                        tag; zero for the EPC and antenna only (smaller response).
 * @param clearModuleTags Non-zero to empty the module's tag buffer after reading it.
 * @param tagsReceived    Receives the number of tags read, not counting one for which tagFunc
 *                        returned non-zero; may be NULL.
 * @param tagFunc         Called once per tag; return non-zero to stop. May be NULL.
 * @return NUR_SUCCESS, NUR_ERROR_BUFFER_TOO_SMALL if the RX buffer is too small, or another
 *         NUR_ERROR_* code.
 * @sa NurApiFetchTagAt(), NurApiParseTagXPC(), struct NUR_IDBUFFER_ENTRY
 */
NUR_API int NURAPICONV NurApiFetchTags(struct NUR_API_HANDLE *hNurApi, int32_t includeMeta, int32_t clearModuleTags, int *tagsReceived, pFetchTagsFunction tagFunc);

/** Read one tag from the module's tag buffer and pass it to a callback.
 *
 * Needs an RX buffer for one tag only: loop tagNum from 0 to
 * hNurApi->resp->inventory.numTagsMem - 1 after an inventory (save the count first, because
 * this call overwrites resp). The tag stays in the module's buffer. Needs firmware support
 * (NUR_DC_FETCHSINGLE in the device caps).
 *
 * @param hNurApi     Handle with transport and buffers set up.
 * @param includeMeta As in NurApiFetchTags().
 * @param tagNum      Zero-based index in the module's tag buffer.
 * @param tagFunc     Called with the tag; the tag is valid only during the call. May be NULL.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiFetchTags(), NurApiInventory()
 */
NUR_API int NURAPICONV NurApiFetchTagAt(struct NUR_API_HANDLE *hNurApi, int32_t includeMeta, int tagNum, pFetchTagsFunction tagFunc);

/** Take the XPC words off the start of a fetched tag's EPC.
 *
 * A tag whose PC word has the XI bit (XPC_W1_MASK) sends XPC_W1, and XPC_W2 when XPC_W1 has
 * the XEB bit (XPC_EXT_MASK), before its EPC; the module reports them as part of the EPC. Call
 * this in the fetch callback: it moves entry->epcData past them and shortens entry->epcLen.
 * Needs the PC word, so fetch with includeMeta set.
 *
 * @param entry  Tag passed to the fetch callback; adjusted in place.
 * @param xpc_w1 Receives XPC_W1 if present; unchanged otherwise.
 * @param xpc_w2 Receives XPC_W2 if present; unchanged otherwise.
 * @return The number of XPC words found and removed: 0, 1 or 2.
 * @sa NurApiFetchTags(), NurApiFetchTagAt()
 */
NUR_API int NURAPICONV NurApiParseTagXPC(struct NUR_IDBUFFER_ENTRY* entry, uint16_t* xpc_w1, uint16_t* xpc_w2);

/** Get the inventory read configuration.
 *
 * The result is in hNurApi->resp->irconfig (struct NUR_CMD_IRCONFIG_PARAMS).
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiSetInventoryReadConfig()
 */
NUR_API int NURAPICONV NurApiGetInventoryReadConfig(struct NUR_API_HANDLE *hNurApi);

/** Turn inventory read on or off: read tag memory (e.g. TID) together with the EPC.
 *
 * While active, every inventory also reads wLength words from bank at word address wAddress of each
 * tag. Fetch the tags with includeMeta set: the data follows the EPC, or replaces it with
 * NUR_IR_DATAONLY. It stays in effect for later inventories until turned off, so restore the
 * previous configuration when done. Needs firmware support (NUR_DC_INVREAD in the device caps).
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param params  active 1 to turn on (with type NUR_IR_EPCDATA or NUR_IR_DATAONLY, bank,
 *                wAddress and wLength), 0 to turn off.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiGetInventoryReadConfig(), NurApiFetchTags()
 */
NUR_API int NURAPICONV NurApiSetInventoryReadConfig(struct NUR_API_HANDLE *hNurApi,
													struct NUR_CMD_IRCONFIG_PARAMS *params);

/** Find one tag: search until the first tag answers and read its EPC.
 *
 * The result is in hNurApi->resp->scansingle (struct NUR_CMD_SCANSINGLE_RESP): antenna, RSSI and
 * the EPC (epcdata, epcLen bytes). With several tags in the field, any of them can be the one
 * found. The API waits up to timeout + 1000 ms for the answer.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param timeout How long the module searches, in milliseconds (at most 5000).
 * @return NUR_SUCCESS, NUR_ERROR_NO_TAG when no tag was found in time (or its scaled RSSI was 0),
 *         or another NUR_ERROR_* code.
 * @sa NurApiInventory()
 */
int NURAPICONV NurApiScanSingle(struct NUR_API_HANDLE *hNurApi, uint16_t timeout);

/** Look for one particular tag and measure its RSSI.
 *
 * The tag is selected by a mask of maskbitlen bits compared with bank from bit address
 * address32 (address64 with the RW_EA1 flag). The result is in hNurApi->resp->tracetag
 * (struct NUR_CMD_TRACETAG_RESP): RSSI, antenna and EPC.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param params  Mask and options; flags are NUR_TRACETAG_* values (enum NUR_TRACETAG).
 * @return NUR_SUCCESS, NUR_ERROR_NO_TAG when the tag was not found or the search failed for another
 *         reason (e.g. a bad antenna), NUR_ERROR_INVALID_PARAMETER for bank 0, or another
 *         NUR_ERROR_* code.
 * @sa NurApiStopContinuous()
 */
int NURAPICONV NurApiTraceTag(struct NUR_API_HANDLE *hNurApi, struct NUR_CMD_TRACETAG_PARAMS *params);

/** Stop any continuous operation running in the module, such as an inventory stream.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 */
NUR_API int NURAPICONV NurApiStopContinuous(struct NUR_API_HANDLE *hNurApi);

// --- Tag access ---

#ifdef CONFIG_GENERIC_READ
/** Read words from a tag's memory.
 *
 * Singulation: with RW_SBP in params->flags, only the tag whose params->sb.bank memory at bit
 * address sb.address32 matches sb.maskdata (sb.maskbitlen bits) is accessed; without it, any tag in
 * the field answers. With RW_SEC, params->passwd is used as the access password. The read block
 * params->rb gives bank, word address (address32) and wordcount; wordcount 0 reads to the end of
 * the bank (not supported by all modules). The RX buffer must hold the data and 10 more bytes.
 * Waits up to DEF_LONG_TIMEOUT.
 *
 * @param hNurApi     Handle with transport and buffers set up.
 * @param params      Singulation and read block.
 * @param rdBuffer    Receives the data. May be NULL: the data then stays in
 *                    hNurApi->resp->rawdata until the next call.
 * @param rdBufferLen Size of rdBuffer in bytes. Also caps the count in rdWords, so with a NULL
 *                    rdBuffer pass the expected byte count (wordcount * 2), not 0. With wordcount 0,
 *                    pass the largest count you accept, e.g. RxBufferLen.
 * @param rdWords     Receives the number of words read; may be NULL.
 * @return NUR_SUCCESS, NUR_ERROR_INVALID_PARAMETER if rdBuffer is not NULL and smaller than
 *         wordcount words or the mask is longer than NUR_MAX_SELMASK bytes, a tag error such as NUR_ERROR_G2_TAG_MEM_OVERRUN or
 *         NUR_ERROR_G2_TAG_MEM_LOCKED, or another NUR_ERROR_* code.
 * @sa NurApiWriteTag(), enum NUR_BANK
 */
NUR_API int NURAPICONV NurApiReadTag(struct NUR_API_HANDLE *hNurApi, struct NUR_CMD_READ_PARAMS *params, uint8_t *rdBuffer, uint16_t rdBufferLen, uint16_t *rdWords);
#endif

#ifdef CONFIG_GENERIC_WRITE
/** Write words to a tag's memory.
 *
 * Singulation and password work as in NurApiReadTag(). The write block params->wb gives bank, word
 * address (address32), wordcount (1-124, or 1-122 with RW_EA2) and the data. Some modules accept
 * fewer words per write: on NUR2, more than 32 fail with NUR_ERROR_READER_HW after the module's
 * write timeout. The whole command must fit in the TX buffer (about 30 bytes plus the mask and the data).
 * Waits up to DEF_LONG_TIMEOUT.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param params  Singulation and write block.
 * @return NUR_SUCCESS, NUR_ERROR_INVALID_PARAMETER if wordcount is out of range or the mask is too
 *         long, a tag error
 *         such as NUR_ERROR_G2_TAG_MEM_LOCKED or NUR_ERROR_G2_TAG_INSUF_POWER, or another
 *         NUR_ERROR_* code.
 * @sa NurApiWriteSingulatedTag32(), NurApiReadTag()
 */
NUR_API int NURAPICONV NurApiWriteTag(struct NUR_API_HANDLE *hNurApi, struct NUR_CMD_WRITE_PARAMS *params);

/** Write bytes to a tag's memory, selecting the tag by a mask.
 *
 * A shortcut for NurApiWriteTag() with the parameters as separate arguments.
 *
 * @param hNurApi        Handle with transport and buffers set up.
 * @param passwd         Access password; used only if secured is non-zero.
 * @param secured        Non-zero to use passwd.
 * @param sBank          Memory bank the mask is compared with (enum NUR_BANK).
 * @param sAddress       Bit address of the mask in sBank (the EPC starts at bit 32 of the EPC bank).
 * @param sMaskBitLength Mask length in bits; 0 for no singulation (any tag answers).
 * @param sMask          Mask data.
 * @param wrBank         Memory bank to write (enum NUR_BANK).
 * @param wrAddress      Word address to write at.
 * @param wrByteCount    Number of bytes to write: even, at most 244.
 * @param wrBuffer       Data to write.
 * @return NUR_SUCCESS, NUR_ERROR_NOT_WORD_BOUNDARY if wrByteCount is odd,
 *         NUR_ERROR_INVALID_PARAMETER if a length is too large, or another NUR_ERROR_* code.
 * @sa NurApiWriteTag(), NurApiWriteTagByEPC()
 */
NUR_API int NURAPICONV NurApiWriteSingulatedTag32(struct NUR_API_HANDLE *hNurApi, uint32_t passwd, int32_t secured, uint8_t sBank, uint32_t sAddress, int sMaskBitLength, uint8_t *sMask, uint8_t wrBank, uint32_t wrAddress, int wrByteCount, uint8_t *wrBuffer);

/** Write bytes to the memory of the tag with a given EPC.
 *
 * @param hNurApi      Handle with transport and buffers set up.
 * @param passwd       Access password; used only if secured is non-zero.
 * @param secured      Non-zero to use passwd.
 * @param epcBuffer    EPC of the tag to write.
 * @param epcBufferLen EPC length in bytes.
 * @param wrBank       Memory bank to write (enum NUR_BANK).
 * @param wrAddress    Word address to write at.
 * @param wrByteCount  Number of bytes to write: even, at most 244.
 * @param wrBuffer     Data to write.
 * @return As for NurApiWriteSingulatedTag32().
 * @sa NurApiWriteSingulatedTag32(), NurApiWriteEPCByEPC()
 */
NUR_API int NURAPICONV NurApiWriteTagByEPC(struct NUR_API_HANDLE *hNurApi, uint32_t passwd, int32_t secured, uint8_t *epcBuffer, uint32_t epcBufferLen, uint8_t wrBank, uint32_t wrAddress, int wrByteCount, uint8_t *wrBuffer);

/** Write a new EPC to a tag selected by a mask, and set the EPC length in its PC word.
 *
 * Writes the PC word and the EPC from word 1 of the EPC bank. The PC word gets the new length
 * and all its other bits cleared (UMI, XI and the numbering system bits).
 *
 * @param hNurApi         Handle with transport and buffers set up.
 * @param passwd          Access password; used only if secured is non-zero.
 * @param secured         Non-zero to use passwd.
 * @param sBank           Memory bank the mask is compared with (enum NUR_BANK).
 * @param sAddress        Bit address of the mask in sBank.
 * @param sMaskBitLength  Mask length in bits; 0 for no singulation (any tag answers).
 * @param sMask           Mask data.
 * @param newEpcBuffer    New EPC.
 * @param newEpcBufferLen New EPC length in bytes: even, 2 to NUR_MAX_EPC_LENGTH.
 * @return NUR_SUCCESS, NUR_ERROR_NOT_WORD_BOUNDARY if newEpcBufferLen is odd,
 *         NUR_ERROR_INVALID_PARAMETER if a length is out of range, or another NUR_ERROR_* code.
 * @sa NurApiWriteEPCByEPC()
 */
NUR_API int NURAPICONV NurApiWriteEPC(struct NUR_API_HANDLE *hNurApi, uint32_t passwd, int32_t secured,uint8_t sBank, uint32_t sAddress, int sMaskBitLength, uint8_t *sMask, uint8_t *newEpcBuffer, uint32_t newEpcBufferLen);

/** Write a new EPC to the tag with a given EPC.
 *
 * As NurApiWriteEPC(), singulating the tag by its current EPC.
 *
 * @param hNurApi         Handle with transport and buffers set up.
 * @param passwd          Access password; used only if secured is non-zero.
 * @param secured         Non-zero to use passwd.
 * @param epcBuffer       Current EPC of the tag.
 * @param epcBufferLen    Current EPC length in bytes.
 * @param newEpcBuffer    New EPC.
 * @param newEpcBufferLen New EPC length in bytes: even, 2 to NUR_MAX_EPC_LENGTH.
 * @return As for NurApiWriteEPC().
 * @sa NurApiWriteEPC()
 */
NUR_API int NURAPICONV NurApiWriteEPCByEPC(struct NUR_API_HANDLE *hNurApi, uint32_t passwd, int32_t secured, uint8_t *epcBuffer, uint32_t epcBufferLen, uint8_t *newEpcBuffer, uint32_t newEpcBufferLen);
#endif

// --- Lock, kill and permalock ---

#ifdef CONFIG_GENERIC_WRITE
/** Set the lock state of tag memory areas. Permawrite and permalock CANNOT be undone.
 *
 * lb.mask and lb.action have two bits per area: USER (bits 0-1), TID (2-3), EPC (4-5), access
 * password (6-7), kill password (8-9). mask is 3 for each area to change; action is its new state,
 * a NUR_LOCK_* value. E.g. secure the EPC bank: mask = 3 << 4, action = NUR_LOCK_SECURED << 4. A
 * tag with a non-zero access password also needs RW_SEC and the password. Singulation works as in
 * NurApiReadTag(). Waits up to DEF_LONG_TIMEOUT.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param params  Singulation, password and lock block.
 * @return NUR_SUCCESS, a tag error such as NUR_ERROR_G2_TAG_MEM_LOCKED, or another
 *         NUR_ERROR_* code.
 * @sa NurApiPermalock(), NurApiKillTag()
 */
NUR_API int NURAPICONV NurApiSetLockRaw(struct NUR_API_HANDLE* hNurApi, struct NUR_CMD_LOCK_PARAMS* params);

/** Kill a tag: it never answers again. This CANNOT be undone.
 *
 * Needs the tag's non-zero kill password in params->passwd, with RW_SEC set in params->flags.
 * Singulate the tag (RW_SBP) so that only the intended tag is killed. Waits up to
 * DEF_LONG_TIMEOUT.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param params  Singulation and kill password.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiSetLockRaw()
 */
NUR_API int NURAPICONV NurApiKillTag(struct NUR_API_HANDLE* hNurApi, struct NUR_CMD_KILL_PARAMS* params);

/** Read or set the block permalock bits of a tag's memory. Setting them CANNOT be undone.
 *
 * params->plb: lock 0 reads the bits, lock 1 permanently locks the blocks whose bits are set in
 * wMask. addr is the first mask word (each word covers 16 blocks; the most significant bit is the
 * first block) and range the number of mask words (1-255 when reading, 1-124 when locking). The
 * block size depends on the tag chip, and only some chips support block permalock. When reading,
 * the result is in hNurApi->resp->permalock (struct NUR_CMD_PERMALOCK_RD_RESP). Waits up to
 * DEF_LONG_TIMEOUT.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param params  Singulation, password and permalock block.
 * @return NUR_SUCCESS, NUR_ERROR_INVALID_PARAMETER if range is too large for locking or the mask
 *         is too long, or another NUR_ERROR_* code.
 * @sa NurApiSetLockRaw()
 */
NUR_API int NURAPICONV NurApiPermalock(struct NUR_API_HANDLE* hNurApi, struct NUR_CMD_PERMALOCK_PARAM* params);
#endif

// --- Events ---

/** Wait for one unsolicited notification from the module and pass it to UnsolEventHandler.
 *
 * Notifications (NUR_NOTIFY_* in hNurApi->resp->cmd) are sent by the module on its own, e.g.
 * NUR_NOTIFY_BOOT after a restart or NUR_NOTIFY_HOPEVENT when enabled in opFlags.
 * Notifications that arrive during another command are passed to the handler too.
 * Do not call NurApi functions from the handler. A notification still arriving when the wait
 * ends is dropped.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param timeout How long to wait, in polling iterations (about one transport read each, so
 *                about milliseconds).
 * @return NUR_SUCCESS when a packet arrived (a notification is passed to the handler),
 *         NUR_ERROR_TR_TIMEOUT when none came, or another NUR_ERROR_* code.
 * @sa struct NUR_API_HANDLE
 */
NUR_API int NURAPICONV NurApiWaitEvent(struct NUR_API_HANDLE *hNurApi, int timeout);

// --- RF and antenna ---

/** Tune an antenna for the lowest reflected power and apply the result.
 *
 * Takes up to about 25 seconds. NUR2 and NUR3 modules do not tune: they only measure the reflected
 * power, of the first enabled antenna, and ignore antenna, wideTune and bSaveResults. Needs
 * firmware support (NUR_DC_ANTTUNE in the device caps).
 *
 * @param hNurApi      Handle with transport and buffers set up.
 * @param antenna      Zero-based antenna ID (NUR_ANTENNAID_1 = 0).
 * @param wideTune     Non-zero to search the whole tuning range (slower, better result).
 * @param bSaveResults Non-zero to also store the result in the module's non-volatile memory.
 * @param dBmResults   Receives NR_TUNEBANDS values, the reflected power per frequency band in
 *                     dBm * 1000 (lower is better); may be NULL.
 * @return NUR_SUCCESS, NUR_ERROR_INVALID_LENGTH if dBmResults is set and the response is too
 *         short, or another NUR_ERROR_* code.
 * @sa NurApiGetReflectedPowerEx()
 */
int NURAPICONV NurApiTuneAntenna(struct NUR_API_HANDLE *hNurApi, int antenna, int32_t wideTune, int32_t bSaveResults, int *dBmResults);

/** Measure the reflected power of the selected antenna at a frequency.
 *
 * The result is in hNurApi->resp->getrefpowerex (struct NUR_CMD_GETREFPOWEREX_RESP): the I and
 * Q parts, their divider and the frequency used.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param freq    Frequency in kHz, or 0 for the middle frequency of the current region.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiTuneAntenna()
 */
NUR_API int NURAPICONV NurApiGetReflectedPowerEx(struct NUR_API_HANDLE *hNurApi, uint32_t freq);

/** Set a custom frequency hop table, with listen-before-talk threshold and TX level limit.
 *
 * The API checks the parameters before sending them: count 1-NUR_MAX_CUSTOM_FREQS, silentTime at
 * most 1000 ms, maxBLF 160000, 256000 or 320000, Tari 1 or 2, maxTxLevel 0-19 and lbtThresh at
 * least -90. When the module rejects the table with NUR_ERROR_INVALID_PARAMETER,
 * hNurApi->resp->rawdata[0] holds NUR_CHERR_* bits (enum NUR_CUSTHOP_ERROR) that tell why. When the
 * API's own check fails, the same code is returned but nothing is sent and resp is not updated. Use
 * only frequencies your local regulations allow.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param params  The hop table; only the first count entries of freqs are sent.
 * @return NUR_SUCCESS, NUR_ERROR_INVALID_PARAMETER, or another NUR_ERROR_* code.
 * @sa NurApiGetCustomHoptableEx(), NUR_REGIONID_CUSTOM
 */
NUR_API int NURAPICONV NurApiSetCustomHoptableEx(struct NUR_API_HANDLE *hNurApi, struct NUR_CUSTOMHOP_PARAMS_EX *params);

/** Get the custom frequency hop table.
 *
 * The result is in hNurApi->resp->customhop (struct NUR_CUSTOMHOP_PARAMS_EX).
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiSetCustomHoptableEx()
 */
NUR_API int NURAPICONV NurApiGetCustomHoptableEx(struct NUR_API_HANDLE *hNurApi);

/** Keep the carrier on after commands, without hopping to a new frequency.
 *
 * The carrier on time is still limited by the region's maximum channel time.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param on      Non-zero to leave the carrier on after the next command; zero switches it off
 *                at once.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 */
NUR_API int NURAPICONV NurApiSetExtCarrier(struct NUR_API_HANDLE *hNurApi, int32_t on);

/** Transmit a continuous carrier on one channel, for RF testing.
 *
 * The carrier stays on until NurApiStopContCarrier().
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param channel Channel index in the current hop table.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiStopContCarrier()
 */
NUR_API int NURAPICONV NurApiContCarrier(struct NUR_API_HANDLE *hNurApi, int channel);

/** Stop the continuous carrier started with NurApiContCarrier().
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiContCarrier()
 */
NUR_API int NURAPICONV NurApiStopContCarrier(struct NUR_API_HANDLE *hNurApi);

/** Use one channel of the current hop table only, instead of hopping.
 *
 * Use with care: the RF frequency stays locked until normal hopping is restored.
 *
 * @param hNurApi    Handle with transport and buffers set up.
 * @param channelIdx Channel index in the current hop table, or 0xFF (-1) to restore hopping.
 *                   An index past the end of the table is not an error: depending on the module,
 *                   the last channel is used or hopping is restored.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 */
NUR_API int NURAPICONV NurApiSetConstantChannelIndex(struct NUR_API_HANDLE *hNurApi, uint8_t channelIdx);

// --- GPIO ---

/** Configure the module's GPIO pins: type, edge and the action on a change.
 *
 * Bit n of gpioParams->flags selects GPIO n (NUR_GPIO1 = bit 0). The config entries are packed:
 * config[0] is for the lowest selected GPIO, config[1] for the next one, and so on.
 *
 * @param hNurApi    Handle with transport and buffers set up.
 * @param gpioParams Selected GPIOs and their settings (enum NUR_GPIO_TYPE, NUR_GPIO_EDGE and
 *                   NUR_GPIO_ACTION values).
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiGetGPIOConfig(), NurApiStoreCurrentSetup()
 */
int NURAPICONV NurApiSetGPIOConfig(struct NUR_API_HANDLE *hNurApi, struct NUR_CMD_CONFIGGPIO_PARAMS *gpioParams);

/** Get the configuration of the module's GPIO pins.
 *
 * The result is in hNurApi->resp->gpioconfig (struct NUR_CMD_CONFIGGPIO_PARAMS).
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiSetGPIOConfig()
 */
int NURAPICONV NurApiGetGPIOConfig(struct NUR_API_HANDLE *hNurApi);

/** Set the state of a GPIO output pin.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param gpio    GPIO number, a NUR_GPIO* value (zero-based).
 * @param state   1 for high, 0 for low.
 * @return NUR_SUCCESS, NUR_ERROR_INVALID_PARAMETER if the module reports a different state
 *         afterwards (e.g. the pin is not an output), or another NUR_ERROR_* code.
 * @sa NurApiGetGPIOStatus()
 */
int NURAPICONV NurApiSetGPIOStatus(struct NUR_API_HANDLE *hNurApi, int gpio, int32_t state);

/** Get the state of a GPIO pin.
 *
 * The result is in hNurApi->resp->gpioget.state (struct NUR_GPIO_PIN_STATE_RESULT): pin number,
 * enabled, type and state.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param gpio    GPIO number, a NUR_GPIO* value (zero-based).
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiSetGPIOStatus()
 */
int NURAPICONV NurApiGetGPIOStatus(struct NUR_API_HANDLE *hNurApi, int gpio);

// --- Gen2X ---

/** Get the Impinj Gen2X configuration.
 *
 * Needs firmware support (NUR_DC_GEN2X in the device caps).
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param cfg     Receives the configuration; unchanged on error.
 * @return NUR_SUCCESS, NUR_ERROR_INVALID_PACKET if the response is shorter than
 *         struct NUR_GEN2X_CONFIG, or another NUR_ERROR_* code.
 * @sa NurApiSetGen2XConfig(), enum NUR_GEN2X_FLAGS
 */
int NURAPICONV NurApiGetGen2XConfig(struct NUR_API_HANDLE *hNurApi, struct NUR_GEN2X_CONFIG* cfg);

/** Set the Impinj Gen2X configuration.
 *
 * The change is volatile: it is lost when the module restarts unless it is stored with
 * NurApiStoreCurrentSetup().
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param cfg     New configuration; NULL is rejected.
 * @return NUR_SUCCESS, NUR_ERROR_INVALID_PARAMETER if cfg is NULL or a field is out of range,
 *         or another NUR_ERROR_* code.
 * @sa NurApiGetGen2XConfig(), NurApiStoreCurrentSetup()
 */
int NURAPICONV NurApiSetGen2XConfig(struct NUR_API_HANDLE *hNurApi, struct NUR_GEN2X_CONFIG* cfg);

// --- Diagnostics ---

/** Get the module's diagnostics report: uptime, temperature, error and tag counters.
 *
 * Needs firmware support (NUR_DC_DIAG in the device caps).
 *
 * @param hNurApi    Handle with transport and buffers set up.
 * @param flags      NUR_DIAG_GETREPORT_* bits, e.g. NUR_DIAG_GETREPORT_RESET_STATS to zero the
 *                   counters after reading them.
 * @param report     Receives the report.
 * @param reportSize Size of report in bytes; a longer response is cut to this size.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiDiagSetConfig()
 */
int NURAPICONV NurApiDiagGetReport(struct NUR_API_HANDLE *hNurApi, uint32_t flags, struct NUR_DIAG_REPORT *report, uint32_t reportSize);

/** Configure when the module sends diagnostics reports as NUR_NOTIFY_DIAG notifications.
 *
 * The module stores this setting in its non-volatile memory at once: it survives a restart, and
 * each call writes flash.
 *
 * @param hNurApi  Handle with transport and buffers set up.
 * @param flags    NUR_DIAG_CFG_* bits (enum NUR_DIAG_CFG_FLAGS).
 * @param interval Period of the periodic report in seconds.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiDiagGetConfig(), NurApiWaitEvent()
 */
int NURAPICONV NurApiDiagSetConfig(struct NUR_API_HANDLE *hNurApi, uint32_t flags, uint32_t interval);

/** Get the diagnostics report configuration.
 *
 * @param hNurApi  Handle with transport and buffers set up.
 * @param flags    Receives the NUR_DIAG_CFG_* bits; may be NULL.
 * @param interval Receives the report period in seconds; may be NULL.
 * @return NUR_SUCCESS, NUR_ERROR_INVALID_LENGTH if the response is too short, or another
 *         NUR_ERROR_* code.
 * @sa NurApiDiagSetConfig()
 */
int NURAPICONV NurApiDiagGetConfig(struct NUR_API_HANDLE *hNurApi, uint32_t *flags, uint32_t *interval);

// --- USB HID keyboard ---

/** Read the USB HID keyboard configuration and state.
 *
 * In keyboard mode a module connected by USB reads tags by itself and types them to the USB
 * host as key strokes. The Stix and FR1 readers have the keyboard, and NUR3 modules for which
 * it was enabled in production: other products and firmware without the feature answer
 * NUR_ERROR_INVALID_COMMAND.
 *
 * The whole response is also in hNurApi->resp->hidconfig (struct NUR_CMD_HIDCONFIG_CFG_RESP).
 *
 * @param hNurApi   Handle with transport and buffers set up.
 * @param config    Receives the configuration; may be NULL.
 * @param fieldMask Receives the NUR_HID_FIELD_* bits of the fields the module firmware has;
 *                  may be NULL.
 * @param state     Receives the NUR_HID_STATE_* bits; may be NULL.
 * @return NUR_SUCCESS, NUR_ERROR_INVALID_COMMAND if the module has no USB keyboard,
 *         NUR_ERROR_INVALID_LENGTH if the response is too short, or another NUR_ERROR_* code.
 * @sa NurApiHidSetConfig(), NurApiHidGetFormat()
 */
int NURAPICONV NurApiHidGetConfig(struct NUR_API_HANDLE *hNurApi, struct NUR_HID_CONFIG *config, uint32_t *fieldMask, uint8_t *state);

/** Change the USB HID keyboard configuration.
 *
 * Only the members named in fieldMask are changed; the others are not read by the module. The
 * module stores the change in its non-volatile memory at once: it survives a restart, and each
 * call writes flash. All members except mode are used at once.
 *
 * A new mode takes effect when the module restarts (NurApiModuleRestart()). The module then
 * has another USB identity, so its serial port gets another name: close the port and find it
 * again. NUR_HID_STATE_USB_KEYBOARD tells which identity is in use.
 *
 * The configuration in use after the change is in hNurApi->resp->hidconfig
 * (struct NUR_CMD_HIDCONFIG_CFG_RESP).
 *
 * @param hNurApi   Handle with transport and buffers set up.
 * @param fieldMask NUR_HID_FIELD_* bits of the members to change.
 * @param config    The new values. Members not named in fieldMask are ignored.
 * @return NUR_SUCCESS, NUR_ERROR_INVALID_PARAMETER if fieldMask is 0 or has an unknown bit or
 *         the module rejects a value, NUR_ERROR_INVALID_COMMAND if the module has no USB
 *         keyboard, or another NUR_ERROR_* code.
 * @sa NurApiHidGetConfig(), NurApiHidSetFormat()
 */
int NURAPICONV NurApiHidSetConfig(struct NUR_API_HANDLE *hNurApi, uint32_t fieldMask, const struct NUR_HID_CONFIG *config);

/** Read the USB HID keyboard format string.
 *
 * @param hNurApi    Handle with transport and buffers set up.
 * @param format     Receives the format string, zero-terminated.
 * @param formatSize Size of format in bytes; NUR_HID_FORMAT_MAX_LEN + 1 always fits.
 * @return NUR_SUCCESS, NUR_ERROR_BUFFER_TOO_SMALL if formatSize is too small for the string and
 *         its terminator, NUR_ERROR_INVALID_COMMAND if the module has no USB keyboard, or another
 *         NUR_ERROR_* code.
 * @sa NurApiHidSetFormat()
 */
int NURAPICONV NurApiHidGetFormat(struct NUR_API_HANDLE *hNurApi, char *format, uint32_t formatSize);

/** Set the USB HID keyboard format string: what is typed for each tag.
 *
 * The string is literal text (characters 0x20..0x7E) with tokens in braces: {EPC}, {ASCIIEPC},
 * {PC}, {RSSI}, {ANT}, {FREQ}, {TAB}, {ENTER}, {CR}, {LF}, and one of {READ:bank,address,words}
 * or {ASCIIREAD:bank,address,words} for tag memory. The default is "{EPC}{ENTER}".
 * The module stores the string in its non-volatile memory at once: it survives a restart, and
 * each call writes flash.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param format  Zero-terminated format string of at most NUR_HID_FORMAT_MAX_LEN characters.
 *                NULL or an empty string restores the default.
 * @return NUR_SUCCESS, NUR_ERROR_INVALID_PARAMETER if the string is too long or the module
 *         rejects it (unknown token, character outside 0x20..0x7E), NUR_ERROR_INVALID_COMMAND
 *         if the module has no USB keyboard, or another NUR_ERROR_* code.
 * @sa NurApiHidGetFormat(), NurApiHidTest()
 */
int NURAPICONV NurApiHidSetFormat(struct NUR_API_HANDLE *hNurApi, const char *format);

/** Make the module type a text on its USB keyboard, to check the keyboard and its layout.
 *
 * The keys go to whatever has the keyboard focus on the USB host. The function returns when
 * the text is queued, not when it has been typed.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param text    Zero-terminated text of at most NUR_HID_TEST_MAX_LEN characters 0x20..0x7E.
 *                NULL or an empty string types the format string filled with a sample tag.
 * @return NUR_SUCCESS, NUR_ERROR_NOT_READY if the USB host does not have the keyboard in use
 *         (see NUR_HID_STATE_READY) or the previous text is still being typed,
 *         NUR_ERROR_INVALID_PARAMETER if the text is too long or the module rejects a character,
 *         NUR_ERROR_INVALID_COMMAND if the module has no USB keyboard, or another NUR_ERROR_* code.
 * @sa NurApiHidGetConfig(), NurApiHidSetFormat()
 */
int NURAPICONV NurApiHidTest(struct NUR_API_HANDLE *hNurApi, const char *text);

// --- Firmware update ---

/** Restart the module into its other firmware: from the application into the bootloader, or
 * from the bootloader back into the application.
 *
 * The module answers, then restarts. Wait, then check the new mode with NurApiGetMode(): some
 * modules answer NUR_SUCCESS but stay in the application, and the bootloader starts the application
 * only if its image is valid. A USB-connected module re-enumerates: close its serial port right
 * after this returns, and reopen it after the restart.
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiGetMode(), NurApiProgramApp()
 */
int NURAPICONV NurApiEnterBoot(struct NUR_API_HANDLE *hNurApi);

#define NUR_APP_FIRST_PAGE ((64L * 1024L) / NUR_FLASH_PAGE_SIZE)
#define NUR_BL_FIRST_PAGE (0)

/** Programming progress, passed to the pProgramProgressFunction callback of NurApiProgramApp(). */
struct NUR_PRGPROGRESS_DATA
{
	int error;			/**< Error code returned from page programming. */
	int curPage;		/**< Current page, this is -1 in first notification before programming started. */
	int totalPages;		/**< Total number of pages to program. */
};

/** Called while programming. Return 0 to continue, non-zero to stop programming */
typedef int (*pProgramProgressFunction)(struct NUR_API_HANDLE *hNurApi, struct NUR_PRGPROGRESS_DATA *prg);

/** Program a new application firmware image into the module.
 *
 * The module must be in bootloader mode: check that NurApiGetMode() gives 'B' first (see
 * NurApiEnterBoot()). The API does not check it, and in mode 'A' some modules accept the page
 * writes for another target. The image is written in NUR_FLASH_PAGE_SIZE pages and then validated
 * with a CRC-32; page writes and the validation are each tried up to 5 times, so a failing step can
 * take about 5 * DEF_TIMEOUT.
 * Afterwards switch back to the application with NurApiEnterBoot(). If programming is interrupted,
 * the module stays in the bootloader and can be programmed again. Each page write is about 270
 * bytes: the TX buffer must hold it.
 *
 * @param hNurApi   Handle with transport and buffers set up.
 * @param prgFn     Progress callback, or NULL. Called with curPage -1 before the first page,
 *                  before each page with the pages done so far, and at the end with
 *                  curPage == totalPages, or with error set on failure. Returning non-zero
 *                  stops programming with NUR_ERROR_NOT_READY.
 * @param buffer    The firmware image (the whole file contents). Only read, so a const image can be
 *                  passed with a cast.
 * @param bufferLen Image size in bytes.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiEnterBoot(), NurApiProgramBootloader()
 */
int NURAPICONV NurApiProgramApp(struct NUR_API_HANDLE *hNurApi, pProgramProgressFunction prgFn, uint8_t *buffer, uint32_t bufferLen);

/** Program a new bootloader image into the module.
 *
 * As NurApiProgramApp(), but writes the bootloader from page 0. If this is interrupted the
 * module may not start at all: update the bootloader only when told to, with a stable link
 * and power.
 *
 * @param hNurApi   Handle with transport and buffers set up.
 * @param prgFn     Progress callback, or NULL; see NurApiProgramApp().
 * @param buffer    The bootloader image.
 * @param bufferLen Image size in bytes.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiProgramApp()
 */
int NURAPICONV NurApiProgramBootloader(struct NUR_API_HANDLE *hNurApi, pProgramProgressFunction prgFn, uint8_t *buffer, uint32_t bufferLen);

/** Program an image into the module's flash from a given page.
 *
 * The common implementation of NurApiProgramApp() and NurApiProgramBootloader(); use those.
 *
 * @param hNurApi     Handle with transport and buffers set up.
 * @param prgFn       Progress callback, or NULL; see NurApiProgramApp().
 * @param startPage   First flash page to write (NUR_APP_FIRST_PAGE or NUR_BL_FIRST_PAGE).
 * @param validateCmd Command that validates the image afterwards (NUR_CMD_APPVALIDATE or
 *                    NUR_CMD_BLVALIDATE), or 0 for none.
 * @param buffer      The image.
 * @param bufferLen   Image size in bytes.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiProgramApp()
 */
int NURAPICONV NurApiProgramBuffer(struct NUR_API_HANDLE *hNurApi, pProgramProgressFunction prgFn, uint16_t startPage, uint8_t validateCmd, uint8_t *buffer, uint32_t bufferLen);

// --- Packets ---

/** Send a command and wait for its response; the base of all other functions.
 *
 * Write the command's payload to the TX buffer after the header and command byte (from
 * hNurApi->TxBuffer + HDR_SIZE + 1, i.e. + 7) first. The response is then in hNurApi->resp, with respLen payload
 * bytes after the command and status bytes. Packets that arrive meanwhile are passed on:
 * notifications to UnsolEventHandler, responses to other commands to UnexpectedCmdHandler.
 * Use it for commands this API has no function for; see the NUR protocol documentation.
 *
 * @param hNurApi    Handle with transport and buffers set up.
 * @param cmd        Command code (NUR_CMD_*), or 0 to only wait for a notification.
 * @param payloadLen Number of payload bytes in the TX buffer.
 * @param timeout    How long to wait, in polling iterations of about one transport read each
 *                   (so about milliseconds). Most functions use DEF_TIMEOUT or
 *                   DEF_LONG_TIMEOUT (NurApiConfig.h).
 * @return The module's status for the command: NUR_SUCCESS or a module error (NUR_ERROR_*
 *         below 0x1000); or an API error such as NUR_ERROR_TR_TIMEOUT,
 *         NUR_ERROR_BUFFER_TOO_SMALL (RX buffer) or a transport error.
 * @sa NurApiSetupPacket(), NurApiWaitEvent()
 */
NUR_API int NURAPICONV NurApiXchPacket(struct NUR_API_HANDLE *hNurApi, uint8_t cmd, uint16_t payloadLen, int timeout);

/** Add the packet header and CRC around a command payload in the TX buffer, without sending it.
 *
 * Called by NurApiXchPacket(). The TX buffer length is not checked: it must hold
 * payloadLen + 9 bytes: HDR_SIZE header, command byte, payload and 2-byte CRC.
 *
 * @param hNurApi    Handle with transport and buffers set up.
 * @param cmd        Command code (NUR_CMD_*).
 * @param payloadLen Number of payload bytes, already at hNurApi->TxBuffer + HDR_SIZE + 1.
 * @param flags      Packet header flags (PACKET_FLAG_*), normally 0.
 * @param packetLen  Receives the total packet length in bytes.
 * @return NUR_SUCCESS, or NUR_ERROR_PACKET_TOO_LONG if payloadLen + 3 exceeds NUR_MAX_SEND_SZ.
 * @sa NurApiXchPacket()
 */
NUR_API int NURAPICONV NurApiSetupPacket(struct NUR_API_HANDLE *hNurApi, uint8_t cmd, uint16_t payloadLen, uint16_t flags, uint16_t *packetLen);

// --- Utilities ---

#ifdef HAVE_ERROR_MESSAGES
/** Get a description of an error code; only with HAVE_ERROR_MESSAGES, which is off by default.
 *
 * For example "Transport timeout" for NUR_ERROR_TR_TIMEOUT. The messages take flash.
 *
 * @param error A NUR_ERROR_* code.
 * @return A constant string; "Unknown Error" for unknown codes.
 */
NUR_API const char * NURAPICONV NurApiGetErrorMessage(int error);
#endif

#ifndef IMPLEMENT_CRC16
/** CRC-16 of the packets, provided by the application when IMPLEMENT_CRC16 is not defined.
 *
 * CRC-16/CCITT: polynomial 0x1021, not reflected, no final XOR. The API passes 0xFFFF as the
 * initial crc. Use it to share a CRC routine, e.g. a hardware CRC unit, with the application.
 *
 * @param crc Initial or running CRC value.
 * @param buf Data.
 * @param len Data length in bytes.
 * @return The updated CRC.
 */
extern uint16_t NurCRC16(uint16_t crc, uint8_t *buf, uint32_t len);
#endif

#ifdef __cplusplus
}
#endif

/*
	How the unaligned structure members should be accessed.
*/
#ifdef CONFIG_MEMBER_ACCESS

#ifdef __cplusplus
extern "C" {
#endif

uint16_t GET_U16(void *wSrc);
uint32_t GET_U32(void *dwSrc);
uint64_t GET_U64(void *qwSrc);
void SET_U16(void *wDst, void *wSrc);
void SET_U32(void *dwDst, void *dwSrc);
void SET_U64(void *qwDst, void *qwSrc);

#ifdef __cplusplus
}
#endif

#define GET_WORD(_wSrc)				GET_U16((void*)&(_wSrc))
#define GET_DWORD(_dwSrc)			GET_U32((void*)&(_dwSrc))
#define GET_QWORD(_qwSrc)			GET_U64((void*)&(_qwSrc))
#define SET_WORD(_wDst, _wSrc)		SET_U16((void *)&(_wDst), (void *)&(_wSrc))
#define SET_DWORD(_dwDst, _dwSrc)	SET_U32((void *)&(_dwDst), (void *)&(_dwSrc))
#define SET_QWORD(_qwDst, _qwSrc)	SET_U64((void *)&(_qwDst), (void *)&(_qwSrc))

#else	// Use member access

// Specific member access not used.
#define GET_WORD(_wSrc)		_wSrc
#define GET_DWORD(_dwSrc)	_dwSrc
#define GET_QWORD(_qwSrc)	_qwSrc
#define SET_WORD(_wDst, _wSrc)		_wDst = _wSrc
#define SET_DWORD(_dwDst, _dwSrc)	_dwDst = _dwSrc
#define SET_QWORD(_qwDst, _qwSrc)	_qwDst = _qwSrc

#endif

#define NUR_HTONS(n) (((((unsigned short)(n) & 0xFF)) << 8) | (((unsigned short)(n) & 0xFF00) >> 8))

#define NUR_HTONL(n) (((((unsigned long)(n) & 0xFF)) << 24) | \
                  ((((unsigned long)(n) & 0xFF00)) << 8) | \
                  ((((unsigned long)(n) & 0xFF0000)) >> 8) | \
                  ((((unsigned long)(n) & 0xFF000000)) >> 24))

#define NUR_NTOHL(n) (((((unsigned long)(n) & 0xFF)) << 24) | \
                  ((((unsigned long)(n) & 0xFF00)) << 8) | \
                  ((((unsigned long)(n) & 0xFF0000)) >> 8) | \
                  ((((unsigned long)(n) & 0xFF000000)) >> 24))

#endif
