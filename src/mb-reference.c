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
#include "mb-reference.h"

/*
 *	Solve L y = x - mean for y, where L is the Cholesky factor of the
 *	reference covariance. In whitened coordinates the reference readings have
 *	zero mean and unit covariance.
 */
static void
whiten(const MbReference * reference, const double *  reading, double *  whitened)
{
	for (size_t row = 0; row < kMbChannelCount; row++)
	{
		double sum = reading[row] - reference->mean[row];

		for (size_t column = 0; column < row; column++)
		{
			sum -= reference->cholesky[row][column] * whitened[column];
		}

		whitened[row] = sum / reference->cholesky[row][row];
	}

	return;
}

static double
sumOfWeights(const MbKernelWeights * weights)
{
	double sum = 0.0;

	for (size_t row = 0; row < kMbReferenceLength; row++)
	{
		sum += weights->weight[row];
	}

	return sum;
}

/*
 *	The Cholesky factor of a symmetric matrix. Fails when the matrix is not
 *	positive definite.
 */
static CommonConstantReturnType
choleskyFactor(double covariance[kMbChannelCount][kMbChannelCount], double cholesky[kMbChannelCount][kMbChannelCount])
{
	for (size_t row = 0; row < kMbChannelCount; row++)
	{
		for (size_t column = 0; column <= row; column++)
		{
			double sum = covariance[row][column];

			for (size_t kk = 0; kk < column; kk++)
			{
				sum -= cholesky[row][kk] * cholesky[column][kk];
			}

			if (row == column)
			{
				if (!(sum > 0.0))
				{
					return kCommonConstantReturnTypeError;
				}

				cholesky[row][row] = sqrt(sum);
			}
			else
			{
				cholesky[row][column]   = sum / cholesky[column][column];
				cholesky[column][row]   = 0.0;
			}
		}
	}

	return kCommonConstantReturnTypeSuccess;
}

CommonConstantReturnType
mbReferenceFit(const MbStream * stream, MbReference *  reference)
{
	double covariance[kMbChannelCount][kMbChannelCount] = { { 0.0 } };

	for (size_t channel = 0; channel < kMbChannelCount; channel++)
	{
		double sum = 0.0;

		for (size_t row = 0; row < kMbReferenceLength; row++)
		{
			sum += stream->reference[row][channel];
		}

		reference->mean[channel] = sum / (double) kMbReferenceLength;
	}

	for (size_t row = 0; row < kMbReferenceLength; row++)
	{
		for (size_t first = 0; first < kMbChannelCount; first++)
		{
			for (size_t second = 0; second < kMbChannelCount; second++)
			{
				covariance[first][second] +=
					(stream->reference[row][first] - reference->mean[first])
					* (stream->reference[row][second] - reference->mean[second])
					/ (double) (kMbReferenceLength - 1);
			}
		}
	}

	if (choleskyFactor(covariance, reference->cholesky) != kCommonConstantReturnTypeSuccess)
	{
		fprintf(stderr, "Error: The reference readings do not vary in every direction, so they have no density.\n");

		return kCommonConstantReturnTypeError;
	}

	for (size_t row = 0; row < kMbReferenceLength; row++)
	{
		whiten(reference, stream->reference[row], reference->whitenedRows[row]);
	}

	/*
	 *	Scott's rule for whitened data. The normalizer makes each kernel a
	 *	density in the original units, so a surprisal is in bits relative to
	 *	A, degrees C and mm/s.
	 */
	reference->bandwidth        = pow((double) kMbReferenceLength, -1.0 / (double) (kMbChannelCount + 4));
	reference->logNormalizer    = -(double) kMbChannelCount * log(sqrt(2.0 * M_PI) * reference->bandwidth);

	for (size_t channel = 0; channel < kMbChannelCount; channel++)
	{
		reference->logNormalizer -= log(reference->cholesky[channel][channel]);
	}

	return kCommonConstantReturnTypeSuccess;
}

void
mbReferenceKernelWeights(const MbReference * reference, const double *  reading, MbKernelWeights *  weights)
{
	double  whitened[kMbChannelCount];
	double  logKernel[kMbReferenceLength];
	double  logScale = -INFINITY;

	whiten(reference, reading, whitened);

	for (size_t row = 0; row < kMbReferenceLength; row++)
	{
		double squaredDistance = 0.0;

		for (size_t channel = 0; channel < kMbChannelCount; channel++)
		{
			const double scaled = (whitened[channel] - reference->whitenedRows[row][channel]) / reference->bandwidth;

			squaredDistance += scaled * scaled;
		}

		logKernel[row] = reference->logNormalizer - (0.5 * squaredDistance);

		if (logKernel[row] > logScale)
		{
			logScale = logKernel[row];
		}
	}

	for (size_t row = 0; row < kMbReferenceLength; row++)
	{
		weights->weight[row] = exp(logKernel[row] - logScale);
	}

	weights->logScale = logScale;

	return;
}

double
mbSurprisalInBits(double logScale, double meanWeight)
{
	return -(logScale + log(meanWeight)) / M_LN2;
}

double
mbReferencePointSurprisal(const MbReference * reference, const double *  reading)
{
	MbKernelWeights weights;

	mbReferenceKernelWeights(reference, reading, &weights);

	return mbSurprisalInBits(weights.logScale, sumOfWeights(&weights) / (double) kMbReferenceLength);
}
