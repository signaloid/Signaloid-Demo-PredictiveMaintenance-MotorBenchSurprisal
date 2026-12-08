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
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <uxhw.h>
#include "utilities.h"
#include "kernel.h"
#include "mb-reference.h"
#include "mb-stream.h"

enum
{
	kMbMicrosecondsPerSecond = 1000000,
};

static void
printRowHeader(void)
{
	printf("The healthy reference is readings 1 to %d.\n\n", kMbReferenceLength);
	printf(
		"%7s  %-16s  %9s  %9s  %9s  %9s  %14s\n",
		"reading",
		"timestamp",
		"current",
		"winding",
		"vibration",
		"surprisal",
		"surprisal mean"
	);
	printf("%7s  %-16s  %9s  %9s  %9s  %9s  %14s\n", "", "", "A", "C", "mm/s", "bits", "bits");

	return;
}

/*
 *	The mean of the surprisal distribution. In Monte Carlo mode it is the mean
 *	of the bootstrap replicates.
 */
static double
meanOfOutput(
	const CommandLineArguments *    arguments,
	const double *                  outputValues,
	const double *                  monteCarloOutputSamples)
{
	if (arguments->common.isMonteCarloMode)
	{
		return calculateMeanAndVarianceOfDoubleSamples(
			monteCarloOutputSamples,
			arguments->common.numberOfMonteCarloIterations
		).mean;
	}

	return UxHwDoubleNthMoment(outputValues[kOutputVariableIndexSurprisal], 1);
}

/*
 *	One row per reading. The surprisal column is the conventional single
 *	number. The last column is the mean of its bootstrap distribution.
 */
static void
printReadingRow(
	const CommandLineArguments *    arguments,
	const MbStream *                stream,
	const double *                  outputValues,
	const double *                  monteCarloOutputSamples)
{
	printf(
		"%7zu  %-16s  %9.1" SignaloidParticleModifier "lf  %9.1" SignaloidParticleModifier "lf  %9.2"
		SignaloidParticleModifier "lf  %9.2" SignaloidParticleModifier "lf  %14.4" SignaloidParticleModifier "lf\n",
		stream->readingCount,
		stream->timestamp,
		stream->reading[kMbChannelCurrent],
		stream->reading[kMbChannelWindingTemperature],
		stream->reading[kMbChannelVibration],
		mbReferencePointSurprisal(&arguments->kernelParameters.reference, stream->reading),
		meanOfOutput(arguments, outputValues, monteCarloOutputSamples)
	);

	return;
}

int
main(int argc, char *  argv[])
{
	CommandLineArguments        arguments;
	MbStream                    stream;
	double                      outputVariables[kOutputVariableIndexMax] = { 0 };
	double *                    monteCarloOutputSamples = NULL;
	double                      cpuTimeInSeconds        = 0.0;
	size_t                      lowerBound              = 0;
	size_t                      upperBound              = 0;
	MbStreamStatus              status                  = kMbStreamStatusReading;
	const char *                applicationDescription  = "Surprisal of a motor's readings against its healthy first day";
	const char *                outputVariableNames[kOutputVariableIndexMax] = {
		[kOutputVariableIndexSurprisal] = "surprisal",
	};
	const char *                outputVariableDescriptions[kOutputVariableIndexMax] = {
		[kOutputVariableIndexSurprisal] = "Surprisal of the latest reading against the healthy first day, bits",
	};
	kOutputVariableTypeIndex    outputVariableTypes[kOutputVariableIndexMax] = {
		[kOutputVariableIndexSurprisal] = kOutputVariableTypeDistribution,
	};

	if (getCommandLineArguments(argc, argv, &arguments) != kCommonConstantReturnTypeSuccess)
	{
		return EXIT_FAILURE;
	}

	if (mbStreamOpen(&stream, arguments.common.inputFilePath) != kCommonConstantReturnTypeSuccess)
	{
		return EXIT_FAILURE;
	}

	if (arguments.common.isMonteCarloMode)
	{
		monteCarloOutputSamples = (double *) checkedMalloc(
			arguments.common.numberOfMonteCarloIterations * sizeof(double),
			__FILE__,
			__LINE__
		);

		/*
		 *	The compatibility layer sets up its random generator on the first
		 *	draw. Make that draw here, outside the timed region, so the first
		 *	evaluation is not charged for the setup.
		 */
		(void) UxHwDoubleDistFromSamples(stream.reading, kMbChannelCount);
	}

	determineIndexRangeOfSelectedOutputs(&arguments.common, kOutputVariableIndexMax, &lowerBound, &upperBound);

	/*
	 *	The JSON output must stay machine readable, so it carries no table.
	 */
	const bool isTablePrinted = !arguments.common.isOutputJSONMode;

	if (isTablePrinted)
	{
		printRowHeader();
	}

	/*
	 *	Replay the stream one reading at a time. Nothing past the current
	 *	reading is known. The reference is fixed once, at the end of the first
	 *	day. With -n the replay stops at that reading, which is the only one
	 *	evaluated. Only the evaluations are timed, not the file reading.
	 */
	while ((status = mbStreamNext(&stream)) == kMbStreamStatusReading)
	{
		if (stream.readingCount == kMbReferenceLength)
		{
			if (mbReferenceFit(&stream, &arguments.kernelParameters.reference) != kCommonConstantReturnTypeSuccess)
			{
				status = kMbStreamStatusError;
				break;
			}
		}

		if (stream.readingCount < kMbFirstMonitoredReading)
		{
			continue;
		}

		if ((arguments.isNowReadingSet) && (stream.readingCount != arguments.nowReading))
		{
			continue;
		}

		for (size_t channel = 0; channel < kMbChannelCount; channel++)
		{
			arguments.kernelParameters.reading[channel] = stream.reading[channel];
		}

		const clock_t start = clock();

		if (arguments.common.isMonteCarloMode)
		{
			calculateOutputMonteCarlo(
				&arguments.kernelParameters,
				arguments.common.numberOfMonteCarloIterations,
				monteCarloOutputSamples
			);
		}
		else
		{
			calculateOutputUxHw(&arguments.kernelParameters, outputVariables);
		}

		cpuTimeInSeconds += ((double) (clock() - start)) / CLOCKS_PER_SEC;

		if (isTablePrinted)
		{
			printReadingRow(&arguments, &stream, outputVariables, monteCarloOutputSamples);
		}

		if (arguments.isNowReadingSet)
		{
			break;
		}
	}

	mbStreamClose(&stream);

	if (status == kMbStreamStatusError)
	{
		free(monteCarloOutputSamples);

		return EXIT_FAILURE;
	}

	if ((stream.readingCount < kMbFirstMonitoredReading)
	    || ((arguments.isNowReadingSet) && (stream.readingCount != arguments.nowReading)))
	{
		fprintf(
			stderr,
			"Error: The stream ended after %zu readings, before reading %zu.\n",
			stream.readingCount,
			arguments.isNowReadingSet ? arguments.nowReading : (size_t) kMbFirstMonitoredReading
		);
		free(monteCarloOutputSamples);

		return EXIT_FAILURE;
	}

	if (arguments.common.isOutputJSONMode)
	{
		printJSONFormattedOutput(
			&arguments.common,
			monteCarloOutputSamples,
			outputVariables,
			outputVariableDescriptions,
			kOutputVariableIndexMax,
			applicationDescription,
			outputVariableTypes
		);
	}
	else
	{
		printf("\nAt reading %zu, %s:\n", stream.readingCount, stream.timestamp);
		printHumanConsumableOutput(
			&arguments.common,
			kOutputVariableIndexMax,
			outputVariables,
			outputVariableNames,
			outputVariableDescriptions,
			monteCarloOutputSamples,
			outputVariableTypes
		);
	}

	/*
	 *	In JSON mode stdout must stay valid JSON, so the timing line goes to
	 *	stderr.
	 */
	if (arguments.common.isTimingEnabled)
	{
		fprintf(
			arguments.common.isOutputJSONMode ? stderr : stdout,
			"\nCPU time used: %" SignaloidParticleModifier "lf seconds\n",
			cpuTimeInSeconds
		);
	}

	if (arguments.common.isWriteToFileEnabled)
	{
		if (writeOutputDoubleDistributionsToCSV(
				arguments.common.outputFilePath,
				&outputVariables[lowerBound],
				&outputVariableNames[lowerBound],
				upperBound - lowerBound
		    ) != kCommonConstantReturnTypeSuccess)
		{
			return EXIT_FAILURE;
		}
	}

	/*
	 *	The output is a distribution, so `data.out` gets every sample of the
	 *	last evaluated reading.
	 */
	if (arguments.common.isMonteCarloMode)
	{
		saveMonteCarloDoubleDataToDataDotOutFile(
			monteCarloOutputSamples,
			(uint64_t) (cpuTimeInSeconds * kMbMicrosecondsPerSecond),
			arguments.common.numberOfMonteCarloIterations
		);
		free(monteCarloOutputSamples);
	}

	return EXIT_SUCCESS;
}
