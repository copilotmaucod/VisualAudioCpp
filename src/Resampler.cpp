/*
 * \brief Resampler.cpp VERSION 2.0 (first optimizations)
 *
 *
 * Class implementation used to process the resampling.
 * Multi-rate resampling function (including low-pass FIR filter)
 *
 * Optimisations:
 * The FIR filtering is now made without itpp library. So, it is
 * possible to calculate only one value on downFact.
 * The processing time is about 3.5 times faster (430sec to 126 sec).
 *
 * \author	Adrien Nicolet
 * \version	2.0
 * \date	16.05.2010
 * \file	Resampler.cpp
 */

#include "Resampler.h"

using namespace itpp;

/**
 *\brief	calculate the delay of the filter
 *
 *\param[in]	the filter order
 *\return		the filter delay
 */
static int calculateFilterDelay(int N) {
	//the delay of the FIR filter is the half of the filter order
	return (N - 1) / 2;
}

void Resampler::calculateFilterCoef(int N, double cutOff, Vec<double> & coeff) {
	//copy the filter coefficient into the output parameter
	coeff = fir1(N, cutOff);
}

double Resampler::calculateCutOffFrequency(int upFact, int downFact,
		double inputFrequency, double fcutFactor) {

	double f2 = upFact * inputFrequency;
	double f4 = inputFrequency * ((double) upFact / downFact);

	double fcutNum = (f4 / 2) * fcutFactor;

	double fcut = fcutNum / f2;

	return fcut;
}

/**
 *\brief	upsample a signal by inserting upFact - 1 zeros between every sample
 *
 *\param[in] upFact		the upsampling factor
 *\param[in] input		the input samples
 *\param[out] output	vector with the inserted zeros
 */
static void upSample(int upFact, const Vec<double> input, Vec<double> & output) {
	//set the size of the output vector
	output.set_size(input.size() * upFact, false);
	//copy the upsampled vector in the output vector
	output = upsample(input, upFact);
}
static void upSample1(int upFact, const Vec<double> input, Vec<double> & output) {
	//set the size of the output vector
	output.set_size(input.size() * upFact, false);
	//copy the upsampled vector in the output vector
	output = upsample(input, upFact);
}

/**
 *\brief	apply the fir filter that will adjust the inserted zeros
 *
 *\param[in] coeff			filter coefficients used by the FIR filter
 *\param[in] N				the filter order
 *\param[in] upFact			the upsampling factor
 *\param[in] downFact		the downsampling factor
 *\param[in] input			the input samples
 *\param[in] removeDelay	remove the delay?
 *\param[out] output		the ouptut vector with the filtered samples
 *
 */
static void applyFirFilter(const Vec<double> coeff, int N, int upFact, int downFact,
		const Vec<double> input, bool removeDelay, Vec<double> & output) {

	int inputSize = input.size();

	//set the output vector size
	output.set_size(inputSize, false);

	int delay = 0;
	//if the user need it, the delay of the FIR filter can be cut
	if (removeDelay) {
		delay = calculateFilterDelay(N);
	}

	int inputSizeDelay = inputSize + delay;
	int n;
	//calculate only the samples that we will need at the end (n+=downFact)
	for(n = delay; n < inputSizeDelay; n+= downFact){
		double yn = 0.0;
		int k;

		int goTo = N;
		if(N > n){
			goTo = n + 1;
		}
		/*for(k = 0; k < goTo; k++){
					int nmk = n - k;
					if(nmk < inputSize){
						yn += coeff[k] * input[nmk];
					}
				}
		*/  // BAPST additional optimization
		for(k = n%upFact; k < goTo; k+=upFact){
			int nmk = n - k;
			if(nmk < inputSize){
				yn += coeff[k] * input[nmk];
			}
		}
		output[n - delay] = yn;
	}
}

/**
 *\brief	 Eliminates the unnecessary samples
 *
 *\param[in] downFact	the downsampling factor
 *\param[in] input		the input samples
 *\param[out] output	the vector used to store the output samples
 *
 */
static void downSample(int downFact, const Vec<double> input, Vec<double> & output) {

	int outLength = input.size() / downFact;
	//set the size of the output vector
	output.set_size(outLength, false);

	int i, j;
	for (i = 0, j = 0; i < outLength; i++, j += downFact) {
		output[i] = input[j];
	}

}

void Resampler::performResampling(const double * input, int inLength,
		const Vec<double> coeff, int upFact, int downFact,
		int N, bool removeDelay, Vec<double> & output) {
	//set the size of the output vector
	output.set_size(inLength / downFact, false);

	Vec<double> xn(input, inLength);

	//upsample original input: add zeros between samples, to obtain more samples
	Vec<double>* upSamps = new Vec<double>();
	upSample(upFact, xn, *upSamps);

	Vec<double> upSamps1=Vec<double>();
	upSample1(upFact, xn, upSamps1);

	//apply a FIR filter. Avoid the signal to go down at every zero
	Vec<double> *filteredSamps = new Vec<double>();
	applyFirFilter(coeff, N, upFact, downFact, *upSamps, removeDelay, *filteredSamps);

	//downsample the filtered samples
	downSample(downFact, *filteredSamps, output);

	//free the memory
	delete upSamps;
	delete filteredSamps;

}
