/*-----------------------------------------------------------------------------
 BDRSSignalCharacteristics.h

 Lionel Seydoux
 Version 1.0
 created: 2007 Fribourg
 last modified: 30.01.08

 Functions: calculate the signal characteristics in the begginning and the 
            end of the traces (pieces of groove).
------------------------------------------------------------------------------*/

#ifndef BDRSSIGNALCHARACTERISTICS_H_
#define BDRSSIGNALCHARACTERISTICS_H_

#include "BDRStraceExtraction.h"
#include "fft.h"

static const int    bdrsDEFAULT_NBOFSAMPLES = 256;
static const double bdrsMAX_AUDIBLE_FREQ = 10000;    //Hz
static const double bdrsSAMPLING_FREQ = 85196.8;       //Hz
static const int    bdrsFFT_LENGTH_FACTOR = 4;
static const int    bdrsF0 = (int)(bdrsSAMPLING_FREQ /
                                   bdrsDEFAULT_NBOFSAMPLES /
                                   bdrsFFT_LENGTH_FACTOR) + 1;
static const double bdrsMAX_FFT_IDX = bdrsMAX_AUDIBLE_FREQ *
                                      bdrsDEFAULT_NBOFSAMPLES *
                                      bdrsFFT_LENGTH_FACTOR /
                                      bdrsSAMPLING_FREQ;


typedef enum {
	bdrsHamming,		//	= 0
	bdrsHann,  	        //	= 1
	bdrsBlackman,  		//  = 2
	bdrsFlatTop 		//  = 3
}WindowType;


class BDRSsigCharCalculator{

public:
	BDRSsigCharCalculator(void);
	~BDRSsigCharCalculator(void);

private:
	//parameters
	int 		nbOfSamples;
	TraceSide 	side;
	bool 		isValid;
	double 		*raisingBuf;
	double		*fallingBuf;
	double		meanRaising;
	double		meanFalling;
    //int         samplesToSkip;
	
	//buffers
  	char 		pcTraceFile[vaPATHLENGTH + vaNAMELENGTH];
  	char		pcTraceFilePath[vaPATHLENGTH + vaNAMELENGTH];
  	

//public functions	
public:
	int     getMaxMagnitude(double *retVal);
	//void    getF0(WindowType windowType, FFTChar *retValRais,
    //              FFTChar *retValFall);
	int     getStdDev(double *retVal);
	int     loadTraceFile(pBDRStraceExtracted trace, TraceSide traceSide,
                              int samplesToSkip);   
	
//internal functions	
private:
    const char* getFilePath(void);
    const char* getFileName(int traceID);
	
    void        hamming(double *s, double* w, long nf, double meanVal,
                        double alpha, double beta);
    void        vonhann(double *s, double* w, long nf, double meanVal);
    void        blackman(double *s, double* w, long nf, double meanVal);
    void        flattop(double *s, double* w, long nf, double meanVal);
    void        applyWindow(double *s, double *w, long nf, double meanVal);
    void        interp0thOrder();
    void        reinitMin(FFTChar *fftChar);
};

//global variable
extern BDRSsigCharCalculator sfc; //signal features calculator

#endif /*BDRSSIGNALCHARACTERISTICS_H_*/
