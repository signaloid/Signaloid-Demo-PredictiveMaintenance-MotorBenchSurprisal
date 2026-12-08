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

#include <uxhw.h>
#include "kernel.h"
#include "kernel-uxhw.h"

/*
 *	The sum of kMbReferenceLength independent draws from the kernel weights,
 *	as a distribution. Adding two independent values convolves their
 *	distributions, so the sum is built by repeated doubling. `power` holds 1,
 *	2, 4, ... independent draws, and each set bit of the reference length adds
 *	an independent copy of the matching power. For 144 readings that is 8
 *	additions instead of 143.
 *
 *	UxHwDoubleGetIndependentCopy breaks correlations. That is what the
 *	bootstrap needs here, since every draw is independent of the others.
 */
static double
sumOfIndependentDraws(double * weights)
{
	double  power   = UxHwDoubleDistFromSamples(weights, kMbReferenceLength);
	double  sum     = 0.0;

	for (size_t remaining = kMbReferenceLength; remaining > 0; remaining /= 2)
	{
		if ((remaining % 2) == 1)
		{
			sum += UxHwDoubleGetIndependentCopy(power);
		}

		if (remaining > 1)
		{
			power += UxHwDoubleGetIndependentCopy(power);
		}
	}

	return sum;
}

double
calculateSurprisalUxHw(MbKernelWeights * weights)
{
	const double meanWeight = sumOfIndependentDraws(weights->weight) / (double) kMbReferenceLength;

	return mbSurprisalInBits(weights->logScale, meanWeight);
}
