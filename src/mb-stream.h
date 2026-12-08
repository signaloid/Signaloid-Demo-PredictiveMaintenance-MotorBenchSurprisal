/*
 *	Copyright (c) 2026, Signaloid.
 *
 *	Permission is hereby granted, free of charge, to any person obtaining a copy
 *	of this software and associated documentation files (the "Software"), to deal
 *	in the Software without restriction, including without limitation the rights
 *	to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 *	copies of the Software, and to permit persons to whom the Software is
 *	furnished to do so, subject to the following conditions:
 *
 *	The above copyright notice and this permission notice shall be included in all
 *	copies or substantial portions of the Software.
 *
 *	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 *	SOFTWARE.
 */

#pragma once

#include <stdio.h>
#include <stddef.h>
#include "common.h"

/*
 *	The three channels of one reading, in the order of the stream's columns.
 */
typedef enum
{
	kMbChannelCurrent = 0,
	kMbChannelWindingTemperature,
	kMbChannelVibration,
	kMbChannelCount,
} MbChannel;

/*
 *	The monitor logs one reading every 10 minutes, so 144 readings are one
 *	day. The first day is the healthy reference. Monitoring starts with the
 *	first reading after it.
 */
typedef enum
{
	kMbReferenceLength          = 144,
	kMbFirstMonitoredReading    = kMbReferenceLength + 1,
	kMbMaxCharsPerTimestamp     = 32,
	kMbMaxCharsPerLine          = 256,
} MbStreamConstant;

/*
 *	What one call of mbStreamNext found.
 */
typedef enum
{
	kMbStreamStatusReading,
	kMbStreamStatusEnd,
	kMbStreamStatusError,
} MbStreamStatus;

/*
 *	The stream as received so far. The latest reading, and a copy of the
 *	readings of the first day.
 */
typedef struct
{
	FILE *  file;
	size_t  lineCount;
	size_t  readingCount;
	char    timestamp[kMbMaxCharsPerTimestamp];
	double  reading[kMbChannelCount];
	double  reference[kMbReferenceLength][kMbChannelCount];
} MbStream;

/**
 *	@brief	Open a stream file and check its header.
 *
 *	@param	stream	: The stream to initialize.
 *	@param	path	: CSV file with a `timestamp,current_a,winding_temperature_c,vibration_mm_s` header.
 *	@return		: `kCommonConstantReturnTypeSuccess` if successful, else `kCommonConstantReturnTypeError`.
 */
CommonConstantReturnType
mbStreamOpen(MbStream * stream, const char *  path);

/**
 *	@brief	Receive the next reading. A reading of the first day is also kept in the reference.
 *
 *	@param	stream	: The stream.
 *	@return		: `kMbStreamStatusReading` when a reading arrived, `kMbStreamStatusEnd` at the end of the file,
 *			  `kMbStreamStatusError` on a malformed row.
 */
MbStreamStatus
mbStreamNext(MbStream * stream);

/**
 *	@brief	Close the stream file.
 *
 *	@param	stream	: The stream.
 */
void
mbStreamClose(MbStream * stream);
