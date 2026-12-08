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
#include "kernel.h"
#include "mb-reference.h"

/*
 *	The Monte Carlo kernel. It runs numberOfMonteCarloIterations iterations and
 *	stores one bootstrap replicate per iteration in monteCarloOutputSamples.
 */

/**
 *	@brief	Bootstrap replicates of the surprisal of one reading.
 *
 *	@details Each iteration resamples the reference with replacement.
 *
 *	@param	weights				: The scaled kernel weights at the reading.
 *	@param	monteCarloOutputSamples		: Filled with one surprisal per iteration.
 *	@param	numberOfMonteCarloIterations	: Number of iterations.
 */
void
calculateSurprisalMonteCarlo(
	MbKernelWeights *   weights,
	double *            monteCarloOutputSamples,
	size_t              numberOfMonteCarloIterations);
