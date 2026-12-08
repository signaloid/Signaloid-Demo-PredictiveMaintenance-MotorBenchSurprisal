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

#include <stddef.h>
#include "mb-reference.h"
#include "mb-stream.h"

/*
 *	The one output. A distribution in bits.
 *
 *	    0   surprisal   How unusual the latest reading is against the healthy reference.
 */
typedef enum
{
	kOutputVariableIndexSurprisal = 0,
	kOutputVariableIndexMax,
} OutputVariableIndex;

/**
 *	@brief	Inputs consumed by the kernels. The caller fixes the reference at
 *		the end of the first day and sets the reading before each
 *		evaluation, so the kernels do not depend on the demo's
 *		`CommandLineArguments` or on the stream file.
 */
typedef struct
{
	MbReference reference;                  /* The healthy reference, fixed at the end of the first day. */
	double      reading[kMbChannelCount];   /* The reading to evaluate. */
} KernelParameters;

/**
 *	@brief	UxHw calculation. The surprisal of one reading, as a distribution.
 *
 *	@param	parameters	: The kernel inputs.
 *	@param	outputVariables	: Array of kOutputVariableIndexMax to fill.
 */
void
calculateOutputUxHw(const KernelParameters * parameters, double *  outputVariables);

/**
 *	@brief	Monte Carlo calculation. Bootstrap replicates of the surprisal of one reading.
 *
 *	@param	parameters			: The kernel inputs.
 *	@param	numberOfMonteCarloIterations	: Number of iterations.
 *	@param	monteCarloOutputSamples		: Array of numberOfMonteCarloIterations to fill.
 */
void
calculateOutputMonteCarlo(
	const KernelParameters *    parameters,
	size_t                      numberOfMonteCarloIterations,
	double *                    monteCarloOutputSamples);
