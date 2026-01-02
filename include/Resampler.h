/*
 * \brief Resampler.h VERSION 2.0 (first optimizations)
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
 * \file	Resampler.h
 */

#ifndef RESAMPLER_H_
#define RESAMPLER_H_

#include <itpp/signal/filter.h>
#include <itpp/signal/resampling.h>
#include <itpp/base/vec.h>

class Resampler {
public:

	/**
	 *\brief	Compute the filter coefficients that the resampler will need
	 *
	 * When filtering a signal, the output will be processed with a delay.
	 * This method calculates it according to the filter order N.
	 *
	 *\param[in] N 			the filter order
	 *\param[in] cutOff		the cutoff frequency to use
	 *\param[out] coeff		the result will be copied into this vector
	 */
	static void calculateFilterCoef(int N, double cutOff,
			itpp::Vec<double>& coeff);

	/**
	 *\brief	Calculate the cutoff frequency used by the resampler
	 *
	 * Note: this function is not used in VisualAudio
	 *
	 *\param[in] upFact			the upsampling factor used in the first part
	 *							of the resampling process
	 *\param[in] downFact		the downsampling factor used in the third part
	 *							of the resampling process
	 *\param[in] inputFrequency	the input frequency of the signal to resample,
	 *							usually 1 in digital signal processing
	 *\param[in] fcutFactor		the cutoff frequency needs to be cut before
	 *							the half of the output frequency,
	 *    						which is usually around 0.8
	 *							example:
	 *							f_out=48kHz
	 *							f_in is usually 1 in digital signal processing
	 *							f_cut=(48/2 * FCUT_FACTOR)/f_in=20kHz
	 *
	 *
	 *\return	the computed cutoff frequency
	 */
	static double calculateCutOffFrequency(int upFact, int downFact,
			double inputFrequency, double fcutFactor = 0.8);

	/**
	 *\brief	Resample a signal, represented by input samples
	 *
	 *\param[in] input			the input samples to resample
	 *\param[in] inLength		the input samples length
	 *\param[in] coeff			filter coefficients that the resampler needs
	 *\param[in] upFact			the upsampling factor used in the first part of
	 *							the resampling process
	 *\param[in] downFact		the downsampling factor used in the third part
	 *			 				of the resampling process
	 *\param[in] N				the filter order
	 *\param[in] removeDelay	needs the delay of the FIR filtering to be
	 *							removed during the resampling
	 *\param[out] output		the resampled signal in an ITPP vector will
	 *							be copied into this vector
	 */
	static void performResampling(const double * input, int inLength,
			const itpp::Vec<double> coeff, int upFact, int downFact, int N,
			bool removeDelay, itpp::Vec<double>& output);
};

#endif /* RESAMPLER_H_ */
