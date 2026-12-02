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
	NurMicroApi configuration for a small MCU.

	Compile the library AND the application with -DNUR_INCLUDE_CONFIG=nur_mcu_config.h (and this
	directory on the include path), so both sides see the same options. This header is included
	after the library's own NurApiConfig.h, so it can switch features off with #undef.
*/

#ifndef NUR_MCU_CONFIG_H
#define NUR_MCU_CONFIG_H

/* Leave out what this application does not use, to save flash:
   the generic tag read (NurApiReadTag) and write/lock/kill functions. */
#undef CONFIG_GENERIC_READ
#undef CONFIG_GENERIC_WRITE

/* Everything else keeps the defaults; see source/NurApiConfig.h for all options. Notably
   HAVE_ERROR_MESSAGES stays off (no message strings in flash), and the library uses its own
   nurMemset/nurMemcpy/nurStrncpy instead of the C library's. */

/* Uncomment if the CPU cannot do unaligned 16/32/64-bit loads and stores: the API's GET_ and SET_
   accessor macros then copy multi-byte fields byte by byte. Other field accesses stay direct, so this
   reduces but does not remove unaligned accesses.
   It does not pack the protocol structures, which must match the wire format byte for byte:
   source/NurProtocol.h packs them only for GCC-compatible compilers (GCC, Clang, Arm Compiler 6)
   and on _WIN32 (#pragma pack). With other compilers (e.g. IAR) add your compiler's packing
   there first. */
/* #define CONFIG_MEMBER_ACCESS */

#endif
