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

#include <stdio.h>
#include <stdlib.h>
#include "utilities.h"
#include "mb-stream.h"

/*
 *	A bare file name, because the application runs from inside `inputs/`, on
 *	the Signaloid Cloud and with `make local-run`.
 */
static const char *const kMbDefaultStreamFile = "motor-stream.csv";

void
printUsage(void)
{
	fprintf(stderr, "Surprisal of a motor's readings against its healthy first day\n");
	fprintf(stderr, "\n");
	printCommonUsage();
	fprintf(
		stderr,
		"\t[-n, --now <reading : int>] (Replay the stream up to this reading and evaluate only there.\n"
		"\t                             Without it, every reading from %d on is evaluated.)\n"
		"\n"
		"The stream is read from %s unless -i names another file.\n"
		"Output 0 is the surprisal. It is the only output, so -S %d selects it too.\n",
		kMbFirstMonitoredReading,
		kMbDefaultStreamFile,
		kOutputVariableIndexMax
	);
	fprintf(stderr, "\n");

	return;
}

CommonConstantReturnType
getCommandLineArguments(int argc, char *  argv[], CommandLineArguments *  arguments)
{
	const char * nowReadingArg = NULL;

	if (arguments == NULL)
	{
		fprintf(stderr, "Error: The provided pointer to arguments is NULL.\n");

		return kCommonConstantReturnTypeError;
	}

	/*
	 *	Older GCC versions have a bug which gives a spurious warning for the C universal zero
	 *	initializer `{0}`. Any workaround makes the code less portable or prevents the common code
	 *	from adding new fields to the `CommonCommandLineArguments` struct. Therefore, we surpress
	 *	this warning.
	 *
	 *	See https://gcc.gnu.org/bugzilla/show_bug.cgi?id=53119.
	 */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-braces"
	*arguments = (CommandLineArguments) {
		.common             = (CommonCommandLineArguments) { 0 },
		.kernelParameters   = (KernelParameters) { 0 },
		.nowReading         = 0,
		.isNowReadingSet    = false,
	};
#pragma GCC diagnostic pop

	DemoOption options[] = {
		{ .opt = "n", .optAlternative = "now", .hasArg = true, .foundArg = &nowReadingArg, .foundOpt = NULL },
		{ 0 },
	};

	if (parseArgs(argc, argv, &arguments->common, options) != kCommonConstantReturnTypeSuccess)
	{
		fprintf(stderr, "Error: Parsing command line arguments failed.\n");
		printUsage();

		return kCommonConstantReturnTypeError;
	}

	if (arguments->common.isHelpEnabled)
	{
		printUsage();

		exit(EXIT_SUCCESS);
	}

	if (!arguments->common.isInputFromFileEnabled)
	{
		snprintf(arguments->common.inputFilePath, kCommonConstantMaxCharsPerFilepath, "%s", kMbDefaultStreamFile);
	}

	/*
	 *	There is one output, so selecting every output and selecting output 0
	 *	are the same, in Monte Carlo mode too.
	 */
	if (!arguments->common.isOutputSelected)
	{
		arguments->common.outputSelect = kOutputVariableIndexMax;
	}

	if (arguments->common.outputSelect > kOutputVariableIndexMax)
	{
		fprintf(stderr, "Error: Wrong output selection.\n");

		return kCommonConstantReturnTypeError;
	}

	if ((arguments->common.isWriteToFileEnabled) && (arguments->common.isMonteCarloMode))
	{
		fprintf(stderr, "Error: Writing to output file is not supported in Monte Carlo mode.\n");

		return kCommonConstantReturnTypeError;
	}

	if (arguments->common.isVerbose)
	{
		fprintf(stderr, "Warning: Verbose mode not supported. Continuing in non-verbose mode.\n");
	}

	if (nowReadingArg != NULL)
	{
		int nowReading = 0;

		if (parseIntChecked(nowReadingArg, &nowReading) != kCommonConstantReturnTypeSuccess)
		{
			fprintf(stderr, "Error: The reading to treat as now (-n, --now) must be an integer.\n");
			printUsage();

			return kCommonConstantReturnTypeError;
		}

		if (nowReading < kMbFirstMonitoredReading)
		{
			fprintf(
				stderr,
				"Error: The reading to treat as now (-n, --now) must be at least %d, where monitoring starts.\n",
				kMbFirstMonitoredReading
			);

			return kCommonConstantReturnTypeError;
		}

		arguments->nowReading       = (size_t) nowReading;
		arguments->isNowReadingSet  = true;
	}

	return kCommonConstantReturnTypeSuccess;
}
