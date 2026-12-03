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
#define NUR_MICRO_API_VERSION_MAJOR	0
#define NUR_MICRO_API_VERSION_MINOR	9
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

/** Maximum length of EPC data in bytes. Increased to 64 so that placed inventory read data will fit into EPC buffer too. */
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
 * Log levels
 * @sa NurApiSetLogLevel(), NurApiGetLogLevel()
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
  * Filter types for Broadcast messaging
  * @sa NurApiSendBroadcast()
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
  * Filter operations for Broadcast messaging
  * @sa NurApiSendBroadcast()
*/
enum NUR_BC_FILTER_OP
{
	NUR_BC_FILTER_OP_EQUAL = 0,	/**< EQUAL */
	NUR_BC_FILTER_OP_HIGHER,	/**< HIGHER */
	NUR_BC_FILTER_OP_LOWER		/**< LOWER */
};

/**
  * Broadcast commands.
  * @sa NurApiSendBroadcast(), NUR_NOTIFICATION_DEVSEARCH, NUR_NETDEV_INFO
*/
enum NUR_BC_CMD
{
	NUR_BC_GET_DEV_INFO	= 1,	/**< Request for device info. Sampo response with notification NUR_NOTIFICATION_DEVSEARCH*/
	NUR_BC_GET_ETHCONFIG,		/**< NOT USED */
	NUR_BC_GET_GPIO,			/**< NOT USED */
	NUR_BC_SET_ETHCONFIG,		/**< Set Ethernet configuration */
	NUR_BC_BEEP					/**< Generates beep */
};

/**
	* Transport method when sending ethernet configuration to device.
	* See Struct NUR_ETHDEV_CONFIG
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
 * Action parameter for NurApiSetLock() and NurApiSetLockByEPC() functions.
 * @sa NurApiSetLock(), NurApiSetLockByEPC()
 */
enum NUR_LOCKACTION
{
	NUR_LOCK_OPEN = 0,		/**< Associated memory bank is readable from open/secured states. */
	NUR_LOCK_PERMAWRITE,	/**< Associated memory bank is permanently writable from open/secured states and may never be locked. */
	NUR_LOCK_SECURED,		/**< Associated memory bank is writable only from secured state. */
	NUR_LOCK_PERMALOCK		/**< Associated memory bank is not writable from any state. If locked memory is AccessPwd or KillPwd memory is not readable from any state. */
};

/**
 * Memory mask parameter for NurApiSetLock() and NurApiSetLockByEPC() functions.
 * @sa NurApiSetLock(), NurApiSetLockByEPC()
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
 * Flags parameter for NurApiTraceTag32() function.
 * @sa NurApiTraceTag32(), NUR_NOTIFICATION_TRACETAG
 */
enum NUR_TRACETAG
{
	NUR_TRACETAG_NO_EPC				= (1L<<0), /**< Do not transfer EPC back from trace tag function. */
	NUR_TRACETAG_START_CONTINUOUS	= (1L<<1), /**< Start continuous tag tracing. */
	NUR_TRACETAG_STOP_CONTINUOUS	= (1L<<3), /**< Stop continuous tag tracing. */
};

/**
 * Flags parameter for custom bit stream command.
 * @sa NurApiCustomBitStreamSingulated32(), NurApiCustomBitStreamByEPC, NurApiCustomBitStream32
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
 * Action field for struct NUR_GPIO_ENTRY or NUR_SENSOR_CONFIG.
 * @sa struct NUR_GPIO_ENTRY, NUR_GPIO_CONFIG, NUR_SENSOR_CONFIG, NurApiSetGPIOConfig(), NurApiGetGPIOConfig(), NUR_NOTIFICATION_IOCHANGE, NUR_NOTIFICATION_TRIGGERREAD
 */
enum NUR_GPIO_ACTION
{
	NUR_GPIO_ACT_NONE = 0,		/**< No action. GPIO state can be read manually. */
	NUR_GPIO_ACT_NOTIFY,		/**< Send NUR_NOTIFICATION_IOCHANGE notification on GPIO/sensor change. */
	NUR_GPIO_ACT_SCANTAG,		/**< Start single tag scan on GPIO/sensor change. Tag result is received with NUR_NOTIFICATION_TRIGGERREAD notification. */
	NUR_GPIO_ACT_INVENTORY		/**< Start inventory on GPIO/sensor change. Result is received with NUR_NOTIFICATION_INVENTORYSTREAM notification. */
};

/**
 * Edge field for struct NUR_GPIO_ENTRY
 * @sa struct NUR_GPIO_ENTRY, NUR_GPIO_CONFIG, NurApiSetGPIOConfig(), NurApiGetGPIOConfig()
 */
enum NUR_GPIO_EDGE
{
	NUR_GPIO_EDGE_FALLING = 0,	/**< Trigger IO's configured action on falling edge of IO */
	NUR_GPIO_EDGE_RISING,		/**< Trigger IO's configured action on rising edge of IO */
	NUR_GPIO_EDGE_BOTH			/**< Trigger IO's configured action on both edges of IO */
};

/** Type of the GPIO
 * @sa struct NUR_GPIO_ENTRY, NUR_GPIO_CONFIG, NurApiSetGPIOConfig(), NurApiGetGPIOConfig()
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
 * @sa struct NUR_GPIO_STATUS, NurApiSetGPIOStatus(), NurApiGetGPIOStatus()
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
 * @sa NurApiGetRegionInfo(), struct NUR_REGIONINFO, struct NUR_MODULESETUP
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
	NUR_REGIONID_CUSTOM = 0xFE,	/**< Custom hop table */
	NUR_REGIONID_LAST
};

/**
 * RX coding indices
 * @sa struct NUR_MODULESETUP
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
 * @sa struct NUR_MODULESETUP
 */
enum NUR_TXMODULATION
{
	NUR_TXMODULATION_ASK = 0,	/**< ASK */
	NUR_TXMODULATION_PRASK, 	/**< PR-ASK */
	NUR_TXMODULATION_LAST
};

/**
 * Zero based antenna ID definitions.
 * @sa NurApiGetAntenna(), NurApiSetAntenna(), NurApiGetAntennaMask()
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
 * Bit masks for antenna mask.
 * @sa NurApiGetAntenna(), NurApiSetAntenna(), NurApiGetAntennaMask()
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
 * @sa NurApiSetModuleSetup(), NurApiGetModuleSetup(), struct NUR_MODULESETUP
 */
enum NUR_MODULESETUP_FLAGS
{
	NUR_SETUP_LINKFREQ		= (1L<<0),	/**< linkFreq field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_RXDEC			= (1L<<1),	/**< rxDecoding field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_TXLEVEL		= (1L<<2),	/**< txLevel field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_TXMOD			= (1L<<3),	/**< txModulation field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_REGION		= (1L<<4),	/**< regionId field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_INVQ			= (1L<<5),	/**< inventoryQ field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_INVSESSION	= (1L<<6),	/**< inventorySession field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_INVROUNDS		= (1L<<7),	/**< inventoryRounds field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_ANTMASK		= (1L<<8),	/**< antennaMask field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_SCANSINGLETO	= (1L<<9),	/**< scanSingleTriggerTimeout field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_INVENTORYTO	= (1L<<10),	/**< inventoryTriggerTimeout field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_SELECTEDANT	= (1L<<11),	/**< selectedAntenna field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_OPFLAGS		= (1L<<12),	/**< opFlags field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_INVTARGET		= (1L<<13),	/**< inventoryTarget field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_INVEPCLEN		= (1L<<14),	/**< inventoryEpcLength field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_READRSSIFILTER	= (1L<<15), /**< readRssiFilter field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_WRITERSSIFILTER	= (1L<<16), /**< writeRssiFilter field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_INVRSSIFILTER = (1L<<17), /**< inventoryRssiFilter field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_READTIMEOUT	= (1L<<18), /**< readTO field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_WRITETIMEOUT	= (1L<<19), /**< writeTO field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_LOCKTIMEOUT	= (1L<<20), /**< lockTO field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_KILLTIMEOUT	= (1L<<21), /**< killTO field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_AUTOPERIOD	= (1L<<22), /**< stixPeriod field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_PERANTPOWER	= (1L<<23), /**< antPower field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_PERANTOFFSET	= (1L<<24), /**< powerOffset field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_ANTMASKEX		= (1L<<25),	/**< antennaMaskEx field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_AUTOTUNE		= (1L<<26),	/**< autotune field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_PERANTPOWER_EX = (1L<<27), /**< antPowerEx field in struct NUR_MODULESETUP is valid */
	NUR_SETUP_RXSENS		= (1L<<28),	/**< rxSensitivity field in struct NUR_MODULESETUP is valid */

	// ADDED NUR2 7.0
	NUR_SETUP_RFPROFILE		= (1L<<29), /**< rfProfile field in struct NUR_MODULESETUP is valid */

	// ADDED NUR2 7.5, NanoNur 10.2
	NUR_SETUP_TO_SLEEP_TIME = (1L<<30), /**< toSleepTime field in struct NUR_MODULESETUP is valid */

	NUR_SETUP_ALL			=	((1U << 31) - 1)	/**< All setup flags in the structure. */
};

/** Possible inventory targets.
 * @sa NurApiSetModuleSetup(), NurApiGetModuleSetup(), struct NUR_MODULESETUP
 */
enum NUR_INVENTORY_TARGET
{
	NUR_INVTARGET_A = 0,	/**< Query tags with inventoried flag set to A */
	NUR_INVTARGET_B,		/**< Query tags with inventoried flag set to B */
	NUR_INVTARGET_AB		/**< Query tags with inventoried flag set to A or B */
};

/** Possible G2 query command sel states. See UHF G2 standard section 6.3.2.11.2.1
 * @sa NurApiInventoryEx(), NurApiStartInventoryEx(), struct NUR_INVEX_PARAMS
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
 * @sa NurApiConfigInventoryRead()
 */
enum NUR_IRTYPE
{
	NUR_IR_EPCDATA = 0,     /**< EPC + data combined, strip by EPC */
	NUR_IR_DATAONLY,			/**< Duplicates are stripped based on data */
	NUR_IR_LAST = NUR_IR_DATAONLY
};

/** Operation flags.
 * @sa NurApiSetModuleSetup(), NurApiGetModuleSetup(), struct NUR_MODULESETUP
 */
enum NUR_OPFLAGS
{
	NUR_OPFLAGS_EN_HOPEVENTS = (1L<<0),		/**< Notification NUR_NOTIFICATION_HOPEVENT is enabled. */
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
	NUR_OPFLAGS_EN_TUNEEVENTS   = (1L<<12),		/**< Notification NUR_NOTIFICATION_TUNEEVENT is enabled. */
	NUR_OPFLAGS_EN_EXACT_BLF    = (1L<<13),		/**< Return exact BLF in Hz in tag meta data frequency field. Supported only in NUR L2 modules. */
	NUR_OPFLAGS_EN_TAG_PHASE	= (1L<<14),		/**< Return tag phase angle in units of tenths of degrees in tag meta data timestamp field. Supported only in NUR2 modules. */
	NUR_OPFLAGS_EN_NXP_BID		= (1<<15),		/**< NXP Brand ID in NXP UCODE8 tag is enabled */
	NUR_OPFLAGS_EN_IR_MEM_OVERRUN = (1<<16),	/**< Inventory read will report EPC even if there is memory overrun error (f.ex. no user mem bank) */
	NUR_OPFLAGS_EN_PHASE_DIFF	= (1 << 17),	/**< Return tag phase angle difference in units of tenths of degrees in tag meta data timestamp field. Supported only in NUR3 modules. */
};

/**
 * Defines which settings to store module internal non-volatile memory.
 * @sa NurApiStoreCurrentSetupEx()
 */
enum NUR_STORE_FLAGS
{
	NUR_STORE_RF = (1L<<0),			/**< Store RF settings */
	NUR_STORE_GPIO = (1L<<1),		/**< Store GPIO/Sensor settings */
	NUR_STORE_BAUDRATE = (1L<<2),	/**< Store Baudrate setting */
	NUR_STORE_OPFLAGS = (1L<<3),		/**< Store OpFlags setting */
	NUR_STORE_ALL = (NUR_STORE_RF | NUR_STORE_GPIO | NUR_STORE_BAUDRATE | NUR_STORE_OPFLAGS) /**< Store all settings */
};


/**
 * Defines error flags in the custom hoptable set command.
 * @sa NurApiBuildCustomHoptable(), NurApiSetCustomHoptable(), NurApiSetCustomHoptableEx(), NurApiLoadHopTable()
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
 * How a NUR binary file was recognized.
 * @sa NurApiGetImageInfo, struct NUR_IMAGE_INFO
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
 * @sa NurApiGetDeviceCaps, struct NUR_DEVICECAPS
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
 * @sa NurApiGetDeviceCaps, struct NUR_DEVICECAPS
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
 * @sa NurApiGetDeviceCaps, struct NUR_DEVICECAPS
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
	/** TCP/IP Server error */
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

typedef int (*pTransportReadDataFunction)(struct NUR_API_HANDLE *hNurApi, uint8_t *buffer, uint32_t bufferLen, uint32_t *bytesRead);
typedef int (*pTransportWriteDataFunction)(struct NUR_API_HANDLE *hNurApi, uint8_t *buffer, uint32_t bufferLen, uint32_t *bytesWritten);

typedef void (*pUnsolEventHandler)(struct NUR_API_HANDLE *hNurApi);

typedef int (*pFetchTagsFunction)(struct NUR_API_HANDLE *hNurApi, struct NUR_IDBUFFER_ENTRY *tag);

struct NUR_API_HANDLE
{
	void *UserData;

	/*
		Transport:
		Implement the read & write functionality.
		Physical transport can be anything that Sampo or NUR module currently supports: UART, USB or Ethernet.
	*/
	pTransportReadDataFunction TransportReadDataFunction;
	pTransportWriteDataFunction TransportWriteDataFunction;

	/*
		Packet handler can call this funtion to pass events to an application.
	*/
	pUnsolEventHandler UnsolEventHandler;
    pUnsolEventHandler UnexpectedCmdHandler;
    pUnsolEventHandler IgnoredByteHandler;

	uint8_t *TxBuffer;
	uint32_t TxBufferLen;

	uint8_t *RxBuffer;
	uint32_t RxBufferLen;
	uint32_t RxBufferUsed;

	uint32_t respLen;
	struct NUR_CMD_RESP *resp;
};

// --- Connection and module info ---

NUR_API int NURAPICONV NurApiPing(struct NUR_API_HANDLE *hNurApi);
int NURAPICONV NurApiGetMode(struct NUR_API_HANDLE *hNurApi, char *mode);
NUR_API int NURAPICONV NurApiGetVersions(struct NUR_API_HANDLE *hApi);
NUR_API int NURAPICONV NurApiGetReaderInfo(struct NUR_API_HANDLE *hNurApi);
NUR_API int NURAPICONV NurApiGetDeviceCaps(struct NUR_API_HANDLE *hNurApi);
NUR_API int NURAPICONV NurApiGetFWINFO(struct NUR_API_HANDLE *hNurApi, char *buf, uint16_t buflen);
NUR_API int NURAPICONV NurApiGetRegionInfo(struct NUR_API_HANDLE *hNurApi, uint8_t regionId);
int NURAPICONV NurApiGetAntennaMap(struct NUR_API_HANDLE *hNurApi, struct NUR_ANTENNA_MAPPING *antennaMap, uint8_t *nrMappings, uint8_t maxnMappings);
NUR_API int NURAPICONV NurApiSetBaudrate(struct NUR_API_HANDLE *hNurApi, uint8_t setting);
NUR_API int NURAPICONV NurApiGetBaudrate(struct NUR_API_HANDLE *hNurApi);
int NURAPICONV NurApiModuleRestart(struct NUR_API_HANDLE *hNurApi);

// --- Module setup ---

NUR_API int NURAPICONV NurApiGetModuleSetup(struct NUR_API_HANDLE *hNurApi, uint32_t setupFlags);
NUR_API int NURAPICONV NurApiSetModuleSetup(struct NUR_API_HANDLE *hNurApi, struct NUR_CMD_LOADSETUP_PARAMS *params);
NUR_API int NURAPICONV NurApiStoreCurrentSetup(struct NUR_API_HANDLE *hNurApi, uint8_t flags);

// --- Inventory ---

NUR_API int NURAPICONV NurApiClearTags(struct NUR_API_HANDLE *hNurApi);
NUR_API int NURAPICONV NurApiInventory(struct NUR_API_HANDLE *hNurApi,
							   struct NUR_CMD_INVENTORY_PARAMS *params);
NUR_API int NURAPICONV NurApiInventoryEx(struct NUR_API_HANDLE *hNurApi,
										struct NUR_CMD_INVENTORYEX_PARAMS *params);
NUR_API int NURAPICONV NurApiFetchTags(struct NUR_API_HANDLE *hNurApi, int32_t includeMeta, int32_t clearModuleTags, int *tagsReceived, pFetchTagsFunction tagFunc);
NUR_API int NURAPICONV NurApiFetchTagAt(struct NUR_API_HANDLE *hNurApi, int32_t includeMeta, int tagNum, pFetchTagsFunction tagFunc);
NUR_API int NURAPICONV NurApiParseTagXPC(struct NUR_IDBUFFER_ENTRY* entry, uint16_t* xpc_w1, uint16_t* xpc_w2);
NUR_API int NURAPICONV NurApiGetInventoryReadConfig(struct NUR_API_HANDLE *hNurApi);
NUR_API int NURAPICONV NurApiSetInventoryReadConfig(struct NUR_API_HANDLE *hNurApi,
													struct NUR_CMD_IRCONFIG_PARAMS *params);
int NURAPICONV NurApiScanSingle(struct NUR_API_HANDLE *hNurApi, uint16_t timeout);
int NURAPICONV NurApiTraceTag(struct NUR_API_HANDLE *hNurApi, struct NUR_CMD_TRACETAG_PARAMS *params);
NUR_API int NURAPICONV NurApiStopContinuous(struct NUR_API_HANDLE *hNurApi);

// --- Tag access ---

#ifdef CONFIG_GENERIC_READ
NUR_API int NURAPICONV NurApiReadTag(struct NUR_API_HANDLE *hNurApi, struct NUR_CMD_READ_PARAMS *params, uint8_t *rdBuffer, uint16_t rdBufferLen, uint16_t *rdWords);
#endif

#ifdef CONFIG_GENERIC_WRITE
NUR_API int NURAPICONV NurApiWriteTag(struct NUR_API_HANDLE *hNurApi, struct NUR_CMD_WRITE_PARAMS *params);
NUR_API int NURAPICONV NurApiWriteSingulatedTag32(struct NUR_API_HANDLE *hNurApi, uint32_t passwd, int32_t secured, uint8_t sBank, uint32_t sAddress, int sMaskBitLength, uint8_t *sMask, uint8_t wrBank, uint32_t wrAddress, int wrByteCount, uint8_t *wrBuffer);
NUR_API int NURAPICONV NurApiWriteTagByEPC(struct NUR_API_HANDLE *hNurApi, uint32_t passwd, int32_t secured, uint8_t *epcBuffer, uint32_t epcBufferLen, uint8_t wrBank, uint32_t wrAddress, int wrByteCount, uint8_t *wrBuffer);
NUR_API int NURAPICONV NurApiWriteEPC(struct NUR_API_HANDLE *hNurApi, uint32_t passwd, int32_t secured,uint8_t sBank, uint32_t sAddress, int sMaskBitLength, uint8_t *sMask, uint8_t *newEpcBuffer, uint32_t newEpcBufferLen);
NUR_API int NURAPICONV NurApiWriteEPCByEPC(struct NUR_API_HANDLE *hNurApi, uint32_t passwd, int32_t secured, uint8_t *epcBuffer, uint32_t epcBufferLen, uint8_t *newEpcBuffer, uint32_t newEpcBufferLen);
#endif

// --- Lock, kill and permalock ---

#ifdef CONFIG_GENERIC_WRITE
NUR_API int NURAPICONV NurApiSetLockRaw(struct NUR_API_HANDLE* hNurApi, struct NUR_CMD_LOCK_PARAMS* params);
NUR_API int NURAPICONV NurApiKillTag(struct NUR_API_HANDLE* hNurApi, struct NUR_CMD_KILL_PARAMS* params);
NUR_API int NURAPICONV NurApiPermalock(struct NUR_API_HANDLE* hNurApi, struct NUR_CMD_PERMALOCK_PARAM* params);
#endif

// --- Events ---

NUR_API int NURAPICONV NurApiWaitEvent(struct NUR_API_HANDLE *hNurApi, int timeout);

// --- RF and antenna ---

int NURAPICONV NurApiTuneAntenna(struct NUR_API_HANDLE *hNurApi, int antenna, int32_t wideTune, int32_t bSaveResults, int *dBmResults);

/** @fn int NurApiGetReflectedPowerEx(HANDLE hNurApi, uint32_t freq)
 *
 * Get reflected power  value (NUR_CMD_GETREFPOWEREX_RESP)
 * for given frequency or current region middle frequency.
 *
 * @param hNurApi		Handle to valid NurApi.
 * @param freq			Frequency to use for the measurement in kHz.
 *						Use 0 to measure current region middle frequency.
 *
 * @return	Zero when succeeded, on error non-zero error code is returned.
 */
NUR_API int NURAPICONV NurApiGetReflectedPowerEx(struct NUR_API_HANDLE *hNurApi, uint32_t freq);

/** @fn int NurApiSetCustomHoptableEx(struct NUR_API_HANDLE *hNurApi, struct NUR_CUSTOMHOP_PARAMS_EX *params)
 *
 * Set pre-built custom hop table.
 *
 * @param hNurApi		Handle to valid NurApi.
 * @param params		Pointer to the CustomHop -table.
 *
 * @return	Zero when succeeded, On error non-zero error code is returned.
 *
 * In the case of NUR_ERROR_INVALID_PARAMETER, the &hApi->resp->customhop.count shows reason behind where:
 *   1 = Invalid custom hoptable channel count
 *   2 = Invalid custom hoptable channel time
 *   8 = SetCustomHoptableEx: Invalid custom hoptable max LF
 *  16 = Invalid custom hoptable Tari
 *  32 = Custom hoptable size mismatch
 *  64 = Encountered invalid frequency in custom hoptable
 * 128 = Encountered either invalid LBT threshold or maximum TX level
 */
NUR_API int NURAPICONV NurApiSetCustomHoptableEx(struct NUR_API_HANDLE *hNurApi, struct NUR_CUSTOMHOP_PARAMS_EX *params);
NUR_API int NURAPICONV NurApiGetCustomHoptableEx(struct NUR_API_HANDLE *hNurApi);


/** @fn int NurApiSetExtCarrier(HANDLE hNurApi, int32_t on)
 *
 * Causes the module to leave carrier on after a command and not to jump to new frequency.
 * The carrier on time is limited by the maximum channel time.
 *
 * @param hNurApi	Handle to valid NurApi.
 * @param on		If TRUE, then the carrier is left on after next command.
 *					When set to FALSE the carrier is shut down immediately.
 *
 * @return	Zero when successful. A non-zero error code otherwise.
*/
NUR_API int NURAPICONV NurApiSetExtCarrier(struct NUR_API_HANDLE *hNurApi, int32_t on);

/** @fn int NurApiContCarrier(struct NUR_API_HANDLE *hNurApi, int channel)
 *
 * Causes the module to leave carrier on specified channel.
 *
 * @param hNurApi	Handle to valid NurApi.
 * @param channel	Set channel index to use.
 *
*/
NUR_API int NURAPICONV NurApiContCarrier(struct NUR_API_HANDLE *hNurApi, int channel);

/** @fn int NurApiStopContCarrier(struct NUR_API_HANDLE *hNurApi)
 *
 * Stop leaving carrier
 *
 * @param hNurApi	Handle to valid NurApi.
 *
*/
NUR_API int NURAPICONV NurApiStopContCarrier(struct NUR_API_HANDLE *hNurApi);

/** @fn int NurApiSetConstantChannelIndex(HANDLE hNurApi, uint8_t channelIdx)
 *
 * Set channel index to use in current hop table.
 * This prevents NUR from hopping in different channel.
 * Use with care: RF frequency is locked as long as this is set.
 * Restore normal channel hopping with parameter -1
 *
 * @param hNurApi		Handle to valid NurApi.
 * @param channelIdx	Channel index to use in current hop table.
 *						Set -1 to restore normal channel hopping.
 *
 * @return	Zero when successful. A non-zero error code otherwise.
*/
NUR_API int NURAPICONV NurApiSetConstantChannelIndex(struct NUR_API_HANDLE *hNurApi, uint8_t channelIdx);

// --- GPIO ---

int NURAPICONV NurApiSetGPIOConfig(struct NUR_API_HANDLE *hNurApi, struct NUR_CMD_CONFIGGPIO_PARAMS *gpioParams);
int NURAPICONV NurApiGetGPIOConfig(struct NUR_API_HANDLE *hNurApi);
int NURAPICONV NurApiSetGPIOStatus(struct NUR_API_HANDLE *hNurApi, int gpio, int32_t state);
int NURAPICONV NurApiGetGPIOStatus(struct NUR_API_HANDLE *hNurApi, int gpio);

// --- Gen2X ---

/** @fn int NurApiGetGen2XConfig(struct NUR_API_HANDLE *hNurApi, struct NUR_GEN2X_CONFIG* cfg)
 *
 * Get current gen2x config from NUR module.
 *
 * @sa NUR_GEN2X_CONFIG, NurApiSetGen2XConfig(), enum NUR_GEN2X_FLAGS
 *
 * @param	hNurApi		Handle to valid NurApi object instance.
 * @param	cfg				Pointer to a buffer that receives current gen2x config.
 *
 * @return	Zero when succeeded, On error non-zero error code is returned.
 */
int NURAPICONV NurApiGetGen2XConfig(struct NUR_API_HANDLE *hNurApi, struct NUR_GEN2X_CONFIG* cfg);

/** @fn int NurApiSetGen2XConfig(struct NUR_API_HANDLE *hNurApi, struct NUR_GEN2X_CONFIG* cfg)
 *
 * Set new gen2x config to NUR module. This will store new setup in volatile memory.
 * If you need persistent setup, you'll need to call NurApiStoreCurrentSetup()
 *
 * @sa NUR_GEN2X_CONFIG, NurApiGetGen2XConfig(), NurApiStoreCurrentSetup()
 *
 * @param	hNurApi		Handle to valid NurApi object instance.
 * @param	cfg				Pointer to a new gen2x config.
 *
 * @return	Zero when succeeded, On error non-zero error code is returned.
 */
int NURAPICONV NurApiSetGen2XConfig(struct NUR_API_HANDLE *hNurApi, struct NUR_GEN2X_CONFIG* cfg);

// --- Diagnostics ---

int NURAPICONV NurApiDiagGetReport(struct NUR_API_HANDLE *hNurApi, uint32_t flags, struct NUR_DIAG_REPORT *report, uint32_t reportSize);
int NURAPICONV NurApiDiagSetConfig(struct NUR_API_HANDLE *hNurApi, uint32_t flags, uint32_t interval);
int NURAPICONV NurApiDiagGetConfig(struct NUR_API_HANDLE *hNurApi, uint32_t *flags, uint32_t *interval);

// --- Firmware update ---

int NURAPICONV NurApiEnterBoot(struct NUR_API_HANDLE *hNurApi);

#define NUR_APP_FIRST_PAGE ((64L * 1024L) / NUR_FLASH_PAGE_SIZE)
#define NUR_BL_FIRST_PAGE (0)

struct NUR_PRGPROGRESS_DATA
{
	int error;			/**< Error code returned from page programming. */
	int curPage;		/**< Current page, this is -1 in first notification before programming started. */
	int totalPages;		/**< Total number of pages to program. */
};

/** Called while programming. Return 0 to continue, non-zero to stop programming */
typedef int (*pProgramProgressFunction)(struct NUR_API_HANDLE *hNurApi, struct NUR_PRGPROGRESS_DATA *prg);

int NURAPICONV NurApiProgramApp(struct NUR_API_HANDLE *hNurApi, pProgramProgressFunction prgFn, uint8_t *buffer, uint32_t bufferLen);
int NURAPICONV NurApiProgramBootloader(struct NUR_API_HANDLE *hNurApi, pProgramProgressFunction prgFn, uint8_t *buffer, uint32_t bufferLen);
int NURAPICONV NurApiProgramBuffer(struct NUR_API_HANDLE *hNurApi, pProgramProgressFunction prgFn, uint16_t startPage, uint8_t validateCmd, uint8_t *buffer, uint32_t bufferLen);

// --- Packets ---

NUR_API int NURAPICONV NurApiXchPacket(struct NUR_API_HANDLE *hNurApi, uint8_t cmd, uint16_t payloadLen, int timeout);
NUR_API int NURAPICONV NurApiSetupPacket(struct NUR_API_HANDLE *hNurApi, uint8_t cmd, uint16_t payloadLen, uint16_t flags, uint16_t *packetLen);

// --- Utilities ---

#ifdef HAVE_ERROR_MESSAGES
NUR_API const char * NURAPICONV NurApiGetErrorMessage(int error);
#endif

#ifndef IMPLEMENT_CRC16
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
extern }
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
#define SET_WORD(_wDst, _wSrc)		wDst = _wSrc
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
