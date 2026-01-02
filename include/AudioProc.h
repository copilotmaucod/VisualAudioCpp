/*-------------------------------------------------------
	AudioProc.h

	Sylvain Stotzer
	Version 1.0
	created: 2005, Fribourg
	last modified: 30.09.05

    the AudioProc class applies process the sound to:
	- filtering (low-pass and high pass)
	- equalization (RIAA and other de-emphasis)       (implmented in AudioFilters.cpp)
	- resampling to reach 44.1 kHz, 48 kHz or 96 kHz

  Input sound data are either loaded from a table (vaAudioProcessWithTable) 
  or from an intermediate file
---------------------------------------------------------*/
#ifndef AUDIOPROC
#define AUDIOPROC 

//A. Nicolet: ITPP includes
#include "Resampler.h"
#include <itpp/signal/resampling.h>
#include <itpp/signal/filter.h>
#include <itpp/base/vec.h>

#include "wavAccess.h"
#include <math.h>  //BAPST
#include "va_last_h.h"  //BAPST
#include "va_first_h.h"
#include <math.h> //BAPST
#include <stdio.h>
#include "filter.h"


class AudioProc
{
public:
	 /*AudioProc() { dlyl=new double[2]; pdInBuffer=NULL; pdOutBuffer=NULL;}
	~AudioProc() { delete[] dlyl;     }*/
    AudioProc() {pdInBuffer=NULL; pdOutBuffer=NULL; iSongNb=0;}
    ~AudioProc() {}

/* vaAudioProcessWithTable: load the sound data from the intermediate tmp files*/
	void vaAudioProcessWithTable(vaSoundTable		*prAudioData);
/*
	vaAudioProcessWithTmpFile: load the sound data from an intermediate tmp file, 
				then calls vaAudioProcessWithTable	
*/
		void vaAudioProcessWithTmpFile();
        //void resetAllFields();

private:
	unsigned int roundedNbOfSamples(unsigned int nbOfSamples);

	void vaFilterAndResample(vaSoundTable *prAudioData);
	void initResample(int stepNo);
	void resample(int stepNo,  unsigned int uiNbOfSamples, 
					unsigned int uiNextSampFreq, unsigned int uiNextNbOfSamples, 
					bool bAmplify, int iAmplifyFactor,
					int downFact, int upFact, const itpp::Vec<vaSoundDataTyp> coeff);

	void openCurrentTmpFiles(int stepNo, unsigned int uiNextSampFreq, 
									unsigned int uiNextNbOfSampes);
	void getNextSubTable();
	void writeNextSubTable();
	void closeCurrentTmpFiles();
	void getTempFileName(char* tmpFileName, int tmpNo);
	void writeTmpFile(vaSoundDataTyp* pdOutArray, unsigned int uiNewNbOfSamples, 
				char *tmpFileName, unsigned int uiSampFreq);
	void readOneChannelWav(double* outputArray, large_index_t nb_val, char *file_name);

	vaSoundDataTyp*	pdInBuffer;
	vaSoundDataTyp*	pdOutBuffer;
								  
	FILE*			inputTmpFile;
	FILE*			outputTmpFile;
	char			wav_path[vaPATHLENGTH];
	SF_INFO			currentInputSfinfo;
	unsigned int	uiPPMC;
	unsigned int	uiCommonDenom;
	int				iInputNbSamples, iOutputNbSamples;
    int             iSongNb;
    //double *dlyl;

	// In audioFilters.h
	// A. Nicolet: not used in VisualAudio
    //void initDelayComponents(double* dlyl, int iArrayLength,
	//					vaSoundDataTyp firstData,
	//					NSPIirTapState *tapStPtr,
	//					NSPIirDlyState *dlylStPtr);
	void InitHighPassFilter(itpp::ARMA_Filter<vaSoundDataTyp, vaSoundDataTyp, vaSoundDataTyp> & iirFilter);
	void getGauss(unsigned int maskSize, double*  mask, float sigma);
	void Convolution(vaSoundDataTyp*  mask, 
					 unsigned int maskSize, 
					 vaSoundDataTyp*  sound, 
					 unsigned int soundSize);
	void InitResampleFilter(float* tab_CutFreq, 
					int* tab_numerator,
					int* tab_denominator, 
					int *iNbOfSteps, 
					unsigned int *uiCommonDenom);
	void Equalize(vaSoundDataTyp* sound, 
					unsigned int uiNbOfSamples, 
					unsigned int uiSampFreq,
					float lowBassTurnover, 
					float bassTurnover, 
					float trebleTurnover);

public:
	void EqualizeToFlatVelocity(vaSoundDataTyp* sound, 
					unsigned int uiNbOfSamples);
};

extern AudioProc vaAudioProcessing;

#endif
