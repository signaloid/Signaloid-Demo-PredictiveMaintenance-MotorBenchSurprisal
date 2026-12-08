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

#include "common.h"
#include "mb-stream.h"

/*
 *	The healthy reference, fixed once at the end of the first day.
 *
 *	The density of a reading is a kernel density over the reference readings,
 *	with a Gaussian kernel on all three channels jointly. The readings are
 *	whitened first with the reference's own mean and covariance, so one
 *	kernel width suits every direction, including the direction in which
 *	temperature follows current. The width follows Scott's rule. Whitening and
 *	width are both fixed here and do not change afterwards.
 */
typedef struct
{
	double  mean[kMbChannelCount];
	double  cholesky[kMbChannelCount][kMbChannelCount];
	double  whitenedRows[kMbReferenceLength][kMbChannelCount];
	double  bandwidth;
	double  logNormalizer;
} MbReference;

/*
 *	The kernel weight of each reference reading at one reading. They are
 *	scaled so the largest is one, and logScale is the natural log of that
 *	scale. The density at the reading is exp(logScale) times the mean weight.
 *	The scaling keeps a reading far from the reference from underflowing.
 */
typedef struct
{
	double  weight[kMbReferenceLength];
	double  logScale;
} MbKernelWeights;

/**
 *	@brief	Fix the healthy reference from the readings of the first day.
 *
 *	@param	stream		: The stream, after its first kMbReferenceLength readings.
 *	@param	reference	: The reference to fill.
 *	@return			: `kCommonConstantReturnTypeSuccess` if successful, else `kCommonConstantReturnTypeError`
 *				  when the readings do not vary in every direction.
 */
CommonConstantReturnType
mbReferenceFit(const MbStream * stream, MbReference *  reference);

/**
 *	@brief	The kernel weights of the reference readings at one reading.
 *
 *	@param	reference	: The reference.
 *	@param	reading		: The reading, kMbChannelCount channels.
 *	@param	weights		: Filled with the scaled weights and their scale.
 */
void
mbReferenceKernelWeights(const MbReference * reference, const double *  reading, MbKernelWeights *  weights);

/**
 *	@brief	The surprisal of a reading from the mean of its scaled kernel weights.
 *
 *	@details Plain arithmetic, so both arms use it. The UxHw arm passes a
 *	distribution as the mean weight.
 *
 *	@param	logScale	: The natural log of the weights' scale.
 *	@param	meanWeight	: The mean of the scaled weights.
 *	@return			: The surprisal in bits.
 */
double
mbSurprisalInBits(double logScale, double meanWeight);

/**
 *	@brief	The surprisal of a reading against the reference, as one number.
 *
 *	@param	reference	: The reference.
 *	@param	reading		: The reading, kMbChannelCount channels.
 *	@return			: The surprisal in bits.
 */
double
mbReferencePointSurprisal(const MbReference * reference, const double *  reading);
