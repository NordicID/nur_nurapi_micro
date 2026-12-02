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

/* HAVE_ERROR_MESSAGES is not defined: NurApiGetErrorMessage and its string table are left out.
   HAVE_NUR_MEMSET / HAVE_NUR_MEMCPY / HAVE_NUR_STRNCPY stay defined: the library uses its own
   small implementations instead of the C library's. Undefine them to use memset/memcpy/strncpy. */

/* Uncomment if the CPU cannot do unaligned 16/32-bit loads and the compiler does not handle the
   packed protocol structures for you (GCC/Clang do): fields are then read byte by byte. */
/* #define CONFIG_MEMBER_ACCESS */

#endif
