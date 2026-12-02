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
	NurMicroApi build configuration for the host samples and tools.

	Selected with NUR_INCLUDE_CONFIG=nur_sample_config.h, which the root CMakeLists.txt passes to the
	library *and* to every program linking it, so both sides agree on the enabled features.
	Everything not set here keeps the defaults from NurApiConfig.h / NurMicroApi.h.

	Hosts have memory to spare, so the samples enable the human-readable error messages
	(NurApiGetErrorMessage). On a small MCU you would normally leave this out to save flash.
*/

#ifndef NUR_SAMPLE_CONFIG_H
#define NUR_SAMPLE_CONFIG_H

#ifndef HAVE_ERROR_MESSAGES
#define HAVE_ERROR_MESSAGES
#endif

#endif
