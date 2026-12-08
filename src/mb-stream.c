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

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb-stream.h"

static const char *const kMbStreamHeader = "timestamp,current_a,winding_temperature_c,vibration_mm_s";

/*
 *	Remove the line ending, including the carriage return of a CRLF file.
 */
static void
trimLineEnding(char * line)
{
	line[strcspn(line, "\r\n")] = '\0';

	return;
}

/*
 *	Parse the comma separated channels after the timestamp. strtod rather
 *	than parseDoubleChecked, which ignores trailing characters. A row with
 *	missing, extra or malformed columns is refused.
 */
static CommonConstantReturnType
parseChannels(const char * text, double *  values)
{
	const char * cursor = text;

	for (size_t channel = 0; channel < kMbChannelCount; channel++)
	{
		char *          end         = NULL;
		const double    value       = strtod(cursor, &end);
		const char      expectedEnd = (channel + 1 < kMbChannelCount) ? ',' : '\0';

		if ((end == cursor) || (*end != expectedEnd) || (!isfinite(value)))
		{
			return kCommonConstantReturnTypeError;
		}

		values[channel] = value;
		cursor          = end + 1;
	}

	return kCommonConstantReturnTypeSuccess;
}

CommonConstantReturnType
mbStreamOpen(MbStream * stream, const char *  path)
{
	char line[kMbMaxCharsPerLine];

	memset(stream, 0, sizeof(*stream));
	stream->file = fopen(path, "r");

	if (stream->file == NULL)
	{
		fprintf(stderr, "Error: Could not open the stream file '%s'.\n", path);

		return kCommonConstantReturnTypeError;
	}

	if (fgets(line, sizeof(line), stream->file) == NULL)
	{
		fprintf(stderr, "Error: The stream file '%s' is empty.\n", path);
		mbStreamClose(stream);

		return kCommonConstantReturnTypeError;
	}

	trimLineEnding(line);

	if (strcmp(line, kMbStreamHeader) != 0)
	{
		fprintf(stderr, "Error: The stream file '%s' must start with the header '%s'.\n", path, kMbStreamHeader);
		mbStreamClose(stream);

		return kCommonConstantReturnTypeError;
	}

	stream->lineCount = 1;

	return kCommonConstantReturnTypeSuccess;
}

MbStreamStatus
mbStreamNext(MbStream * stream)
{
	char line[kMbMaxCharsPerLine];

	/*
	 *	A blank line carries no reading, for example a newline at the end of
	 *	the file. Skip it.
	 */
	do
	{
		/*
		 *	fgets also returns NULL on a read error. That must fail the
		 *	replay rather than end it early.
		 */
		if (fgets(line, sizeof(line), stream->file) == NULL)
		{
			if (ferror(stream->file))
			{
				fprintf(stderr, "Error: Could not read line %zu of the stream.\n", stream->lineCount + 1);

				return kMbStreamStatusError;
			}

			return kMbStreamStatusEnd;
		}

		stream->lineCount++;

		if ((strchr(line, '\n') == NULL) && (!feof(stream->file)))
		{
			fprintf(
				stderr,
				"Error: Line %zu of the stream is longer than %d characters.\n",
				stream->lineCount,
				kMbMaxCharsPerLine - 2
			);

			return kMbStreamStatusError;
		}

		trimLineEnding(line);
	} while (line[0] == '\0');

	const char *    separator       = strchr(line, ',');
	const size_t    timestampLength = (separator == NULL) ? 0 : (size_t) (separator - line);
	double          values[kMbChannelCount];

	if ((timestampLength == 0) || (timestampLength >= kMbMaxCharsPerTimestamp))
	{
		fprintf(stderr, "Error: Line %zu of the stream does not start with a timestamp.\n", stream->lineCount);

		return kMbStreamStatusError;
	}

	if (parseChannels(separator + 1, values) != kCommonConstantReturnTypeSuccess)
	{
		fprintf(
			stderr,
			"Error: Line %zu of the stream does not hold a current, a winding temperature and a vibration.\n",
			stream->lineCount
		);

		return kMbStreamStatusError;
	}

	/*
	 *	A current and a vibration velocity are RMS values, so neither is
	 *	negative. A temperature may be.
	 */
	if ((values[kMbChannelCurrent] < 0.0) || (values[kMbChannelVibration] < 0.0))
	{
		fprintf(stderr, "Error: Line %zu of the stream holds a negative current or vibration.\n", stream->lineCount);

		return kMbStreamStatusError;
	}

	memcpy(stream->timestamp, line, timestampLength);
	stream->timestamp[timestampLength] = '\0';
	memcpy(stream->reading, values, sizeof(values));

	if (stream->readingCount < kMbReferenceLength)
	{
		memcpy(stream->reference[stream->readingCount], values, sizeof(values));
	}

	stream->readingCount++;

	return kMbStreamStatusReading;
}

void
mbStreamClose(MbStream * stream)
{
	if (stream->file != NULL)
	{
		fclose(stream->file);
		stream->file = NULL;
	}

	return;
}
