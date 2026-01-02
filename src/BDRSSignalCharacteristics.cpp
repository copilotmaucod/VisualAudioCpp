/*-----------------------------------------------------------------------------
 BDRSSignalCharacteristics.cpp

 Lionel Seydoux
 Version 1.0
 created: 2007 Fribourg
 last modified: 30.01.08

 Functions: calculate the signal characteristics in the begginning and the 
            end of the traces (pieces of groove).
------------------------------------------------------------------------------*/

#include "BDRSSignalCharacteristics.h"
#include "va_last_h.h"  //BAPST
#include <stdio.h>

//constants
static const double bdrsTWOPI = 6.283185307;         //2*PI
//static const double bdrsESTIMATED_TRACE_HALFSIZE = 20;

//global variable declaration
BDRSsigCharCalculator sfc;





 /////////////////////////////////////////////////////////////////////////
 //BDRSsigCharCalculator class
 /////////////////////////////////////////////////////////////////////////

/*************************************************************************
 * Constructor: 
 * **********************************************************************/
BDRSsigCharCalculator::BDRSsigCharCalculator(void){
	nbOfSamples = bdrsDEFAULT_NBOFSAMPLES;
	side = bdrsTop;
	isValid = false;
	meanRaising = dWrongPixelValue;
	meanFalling = dWrongPixelValue;
	raisingBuf = new double[bdrsDEFAULT_NBOFSAMPLES];
	fallingBuf = new double[bdrsDEFAULT_NBOFSAMPLES];
}
/*************************************************************************
 * Destructor: 
 * **********************************************************************/
BDRSsigCharCalculator::~BDRSsigCharCalculator(void){
	delete[] raisingBuf;
	delete[] fallingBuf;
}



/*************************************************************************
 * getMaxMagnitude: calculates the max magnitude of the signal over
 * 					nbOfSamples samples
 * 					the value is 2 times the magnitude
 *                  returns the number of samples used
 * **********************************************************************/
int BDRSsigCharCalculator::getMaxMagnitude(double *retVal){
	int i;
	double minRaising, maxRaising, minFalling, maxFalling;
    bool noValidSample = true;
	
	//init min and max values
	minRaising = DBL_MAX;
	maxRaising = dWrongPixelValue;
	minFalling = DBL_MAX;
	maxFalling = dWrongPixelValue;
	
	for(i=0; i<nbOfSamples; i++){
		//test if value not iWrongPixelValue (-1)
		if(raisingBuf[i] > 0){
            noValidSample = false;
			if(raisingBuf[i] < minRaising)
				minRaising = raisingBuf[i];
			if(raisingBuf[i] > maxRaising)
				maxRaising = raisingBuf[i];
		}
		//test if value not iWrongPixelValue (-1)
		if(fallingBuf[i] > 0){
            noValidSample = false;
			if(fallingBuf[i] < minFalling)
				minFalling = fallingBuf[i];
			if(fallingBuf[i] > maxFalling)
				maxFalling = fallingBuf[i];
		}		
	}
	if(noValidSample){
        (*retVal) = 0;
        return(0);
    }
	
    if(nbOfSamples > 0){
        (*retVal) = maxRaising + maxFalling - minRaising - minFalling;
        return (nbOfSamples);
    }
    else{
        return(0);
    }
}

/*************************************************************************
 * getF0:           the fondamental frequency over
 * 					nbOfSamples samples
 * **********************************************************************/
/*void BDRSsigCharCalculator::getF0(WindowType windowType,
 *                                  FFTChar *retValRaising,
                                    FFTChar *retValFalling){
	int i, m;
	double *window = new double[nbOfSamples];
	double *fftR, *fftI;
	
	
	//apply the wanted window with offset removal
	switch(windowType){
		case bdrsHamming:
			hamming(raisingBuf, window, (long)nbOfSamples,
                    meanRaising, 0.54, 0.46);
			hamming(fallingBuf, window, (long)nbOfSamples,
                    meanFalling, 0.54, 0.46);
			break;
		case bdrsHann:
			vonhann(raisingBuf, window, (long)nbOfSamples, meanRaising);
			vonhann(fallingBuf, window, (long)nbOfSamples, meanFalling);
			break;
		case bdrsBlackman:
			blackman(raisingBuf, window, (long)nbOfSamples, meanRaising);
			blackman(fallingBuf, window, (long)nbOfSamples, meanFalling);
			break;
		case bdrsFlatTop:
			flattop(raisingBuf, window, (long)nbOfSamples, meanRaising);
			flattop(fallingBuf, window, (long)nbOfSamples, meanFalling);
			break;
	}
	
	//add a lot of zeros after signal
	double temp, temp2;
	m = (int)(log(nbOfSamples*bdrsFFT_LENGTH_FACTOR)/log(2.0) + 0.5); // N = 2^M
	fftR = new double[bdrsFFT_LENGTH_FACTOR*nbOfSamples];
	fftI = new double[bdrsFFT_LENGTH_FACTOR*nbOfSamples];
	memcpy(fftR, raisingBuf, nbOfSamples*sizeof(double));
	FFT_d(fftR, fftI, m, bdrsFORWARD);
	//calculate the module^2 and store the 3 highest maximums
	temp = (fftR[0]*fftR[0])+(fftI[0]*fftI[0]); temp2 = temp;
	for(i=0; i<bdrsMAX_FFT_IDX; i++){
		fftR[i] = (fftR[i]*fftR[i])+(fftI[i]*fftI[i]);
		if(fftR[i]<temp && temp2<temp && retValRaising->min->amplitude<temp){
			retValRaising->min->frequency = ((i-1)*bdrsSAMPLING_FREQ) /
                                            bdrsDEFAULT_NBOFSAMPLES /
                                            bdrsFFT_LENGTH_FACTOR;
			retValRaising->min->amplitude =  temp;
			reinitMin(retValRaising);
		}
		temp2 = temp;
		temp = fftR[i];
	}
	delete[] fftR;delete[] fftI;
	fftR = new double[bdrsFFT_LENGTH_FACTOR*nbOfSamples];
	fftI = new double[bdrsFFT_LENGTH_FACTOR*nbOfSamples];
	memcpy(fftR, fallingBuf, nbOfSamples*sizeof(double));
	FFT_d(fftR, fftI, m, bdrsFORWARD);
	//calculate the module^2 and store the 3 highest maximums
	temp = (fftR[0]*fftR[0])+(fftI[0]*fftI[0]); temp2 = temp;
	for(i=0; i<(int)bdrsMAX_FFT_IDX; i++){
		fftR[i] = (fftR[i]*fftR[i])+(fftI[i]*fftI[i]);
		if(fftR[i]<temp && temp2<temp && retValFalling->min->amplitude<temp){
			retValFalling->min->frequency = ((i-1)*bdrsSAMPLING_FREQ) /
                                            bdrsDEFAULT_NBOFSAMPLES /
                                            bdrsFFT_LENGTH_FACTOR;
			retValFalling->min->amplitude =  temp;
			reinitMin(retValFalling);
		}
		temp2 = temp;
		temp = fftR[i];
	}
	
	
	
	delete[] fftR; delete[] fftI; delete[] window;
}*/




/*************************************************************************
 * getVariance:     calculates the variance of the signal over
 * 					nbOfSamples samples.
 * 					return the number of samples used
 * **********************************************************************/
int BDRSsigCharCalculator::getStdDev(double *retVal){
	int i, j, k;
	double varRaising, varFalling;
    bool noValidSample = true;
	
	//calculate the mean values
	j=0; k=0;
	meanRaising = 0; meanFalling = 0;
	for(i=0; i<nbOfSamples; i++){
		//test if value not iWrongPixelValue (-1)
		if(raisingBuf[i] > 0){
            noValidSample = false;
			meanRaising += raisingBuf[i];
			j++;
		}
		//test if value not iWrongPixelValue (-1)
		if(fallingBuf[i] > 0){
            noValidSample = false;
			meanFalling += fallingBuf[i];
			k++;
		}
	}
    if(noValidSample){
        (*retVal) = 0;
        return(0);
    }
    
	meanRaising /= j; meanFalling /= k;  
	
	//calculate the variance
	varRaising = 0; varFalling = 0;
	for(i=0; i<nbOfSamples; i++){
		//test if value not iWrongPixelValue (-1)
		if(raisingBuf[i] > 0)
			varRaising += pow((raisingBuf[i]-meanRaising),2);
		//test if value not iWrongPixelValue (-1)
		if(fallingBuf[i] > 0)
			varFalling += pow((fallingBuf[i]-meanFalling),2);
	}
	
	(*retVal) = (sqrt(varRaising/j) + sqrt(varFalling/k))*0.5;
	
	if(nbOfSamples > 0){
        return (nbOfSamples);
    }
    else{
        return(0);
    }
}	




/***************************************************************
 * WINDOWING FUNCTIONS FROM SPUC LIBRARY
 * ************************************************************/
// hamming window
// w(n) = alpha + beta * cos( TWOPI*(n-1) / (nf-1) )
void BDRSsigCharCalculator::hamming(double *s, double *w, long nf,
                                    double meanVal, double alpha, double beta){
  	// nf = filter length in samples
  	// alpha = constant of window
  	// beta = constant of window--generally beta=1-alpha
  	int odd = nf%2;
  	double xi;
  	for (int i=0;i<nf;i++) {
		xi = i;
		if (odd) xi += 0.5;
		w[i] = alpha + beta*cos(bdrsTWOPI*xi/nf);
  	}
  	applyWindow(s, w, nf, meanVal);
}
// hanning window
void BDRSsigCharCalculator::vonhann(double *s, double *w, long nf,
                                    double meanVal){
  	// nf = filter length in samples
  	int odd = nf%2;
  	double xi;
  	for (int i=0;i<nf;i++) {
		xi = i;
		if (odd) xi += 0.5;
		w[i] = 0.5*(1 - cos(bdrsTWOPI*xi/nf));
  	}
  	applyWindow(s, w, nf, meanVal);
}
// Blackman Window
void BDRSsigCharCalculator::blackman(double *s, double *w, long nf,
                                     double meanVal){
  	// nf = filter length in samples
  	int odd = nf%2;
  	double xi;
  	for (int i=0;i<nf;i++) {
		xi = i;
		if (odd) xi += 0.5;
		w[i] = 0.42 - 0.5*cos(bdrsTWOPI*xi/nf) + 0.08*cos(2*bdrsTWOPI*xi/nf);
  	}
  	applyWindow(s, w, nf, meanVal);
}
// FlatTop Window
void BDRSsigCharCalculator::flattop(double *s, double *w, long nf,
                                    double meanVal){
  	// nf = filter length in samples
  	int odd = nf%2;
  	double xi;
  	for (int i=0;i<nf;i++) {
		xi = i;
		if (odd) xi += 0.5;
		w[i] = 0.28 - 0.52*cos(bdrsTWOPI*xi/nf) + 0.198*cos(2*bdrsTWOPI*xi/nf);
  	}
  	applyWindow(s, w, nf, meanVal);
}

void BDRSsigCharCalculator::applyWindow(double *s, double *w, long nf,
                                        double meanVal){
	for (int i=0;i<nf;i++){
		s[i] = (s[i]-meanVal) * w[i];
	}
}

/*************************************************************************
 * interp0thOrder:  replace the -1 values with oth order interpolation
 * **********************************************************************/
void BDRSsigCharCalculator::interp0thOrder(){
	int rS, fS, i;
	// 0th order interpolation for unknown samples 
	rS=0;
	while(rS < nbOfSamples && raisingBuf[rS] <= 0){rS++;}
	fS=0;
	while(fS < nbOfSamples && fallingBuf[fS] <= 0){fS++;}
	//interpolate the first wrong values
    if(rS < nbOfSamples){
        for(i=0; i<rS; i++){
            raisingBuf[i] = raisingBuf[rS];
        }
	}
    if(fS < nbOfSamples){
        for(i=0; i<fS; i++){
            fallingBuf[i] = fallingBuf[fS];
        }
	}
	//interpolate in the middle of the trace
	for(i=rS; i<nbOfSamples; i++){
   		if (raisingBuf[i] <= 0)
       		raisingBuf[i] = raisingBuf[i-1];
	}
	for(i=fS; i<nbOfSamples; i++){
   		if (fallingBuf[i] <= 0)
       		fallingBuf[i] = fallingBuf[i-1];
	}
}






/*
void BDRSsigCharCalculator::reinitMin(FFTChar *fftChar){
	if(fftChar->f1->amplitude <= fftChar->f2->amplitude &&
	   fftChar->f1->amplitude <= fftChar->f3->amplitude){
	   	fftChar->min = fftChar->f1;
	   }
	else if(fftChar->f2->amplitude <= fftChar->f1->amplitude &&
	        fftChar->f2->amplitude <= fftChar->f3->amplitude){
	    fftChar->min = fftChar->f2;
	   }
	else if(fftChar->f3->amplitude <= fftChar->f1->amplitude &&
	        fftChar->f3->amplitude <= fftChar->f2->amplitude){
	    fftChar->min = fftChar->f3;
	}
}*/



/*************************************************************************
 * openTraceFile:     returns the num
 * **********************************************************************/
int BDRSsigCharCalculator::loadTraceFile(pBDRStraceExtracted trace, 
                                         TraceSide traceSide, 
                                         int samplesToSkip){
	long offset;
	
    if(samplesToSkip >= bdrsDEFAULT_NBOFSAMPLES){return (0);}
    
	if(traceSide == bdrsTop){
        if(samplesToSkip+trace->getTraceLength() > bdrsDEFAULT_NBOFSAMPLES){
            nbOfSamples = bdrsDEFAULT_NBOFSAMPLES - samplesToSkip;
        }
        else{
            nbOfSamples = trace->getTraceLength();
        }
        offset = 0;
    }
	else if(traceSide == bdrsBottom){
		if(trace->getTraceLength() > bdrsDEFAULT_NBOFSAMPLES){
            nbOfSamples = bdrsDEFAULT_NBOFSAMPLES;
            offset = trace->getTraceLength() - nbOfSamples;
        }
        else{
            nbOfSamples = trace->getTraceLength();
            offset = 0;
        }
    }
	else{
		printf("ERROR: traceSide type unknown\n");
		vaLog.Print(vaError,"ERROR: traceSide type unknown\n");
		return (0);
	}
	
	//load the values
	memcpy(raisingBuf, &(trace->getRaisingEdge()[offset]), 
           nbOfSamples*sizeof(double));
	memcpy(fallingBuf, &(trace->getFallingEdge()[offset]), 
           nbOfSamples*sizeof(double));
	
	// 0th order interpolation for unknown samples 
	interp0thOrder();
	
	// return value OK
	return nbOfSamples;
}	


/*************************************************************************
 * getFilePath:     
 * **********************************************************************/
const char* BDRSsigCharCalculator::getFilePath(void){
	strcpy(pcTraceFilePath,vaParameters.projectPath());
	strcat(pcTraceFilePath,vaTRACESPATH);
	return pcTraceFilePath;
}

/*************************************************************************
 * getFileName:     
 * **********************************************************************/
const char* BDRSsigCharCalculator::getFileName(int traceID){
	size_t nameLength, totLength;
	
	getFilePath();
	strcat(pcTraceFilePath,"0000000");
	totLength = strlen(pcTraceFilePath);
	itoa(traceID, pcTraceFile, 10);
	nameLength = strlen(pcTraceFile);
	pcTraceFilePath[totLength-nameLength]=0;
	strcat(pcTraceFilePath,pcTraceFile);
	strcat(pcTraceFilePath,".bin");
	return pcTraceFilePath;
	
}

