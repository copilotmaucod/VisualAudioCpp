/********************************************************
* vaCenter.cpp
* Author: Simon Gremaud, adapted by Sylvain Stotzer
*
* Description : Used for the film centering mode
*               This class computes the value and the 
*               position of the correction to be made 
*               to center the film.
* Written by  : Simon Gremaud, I3
* Date        : July 2003
*******************************************************/

#include "vacenter.h"
#include "VAScanner.h"
#include "va_last_h.h"  //BAPST

#define REAL 1			// Real part of a n by 2 array
#define IMAG 2			// Imaginary part of a n by 2 array

vaCenteringCorrection vaCenter::getCorrection(acquiredRing* _digitalizedImage){
	printf("\nCompute centering correction\n"); fflush(stdout);
	vaCenteringCorrection outputResult;

	digitalizedImage =_digitalizedImage;
	digitalizedImage->getNbOfLines();
	imageWidth=digitalizedImage->getNbOfColumns();

	nBlocks = vaParameters.getNbOfBlocksForCentering();
	blockSize=(int) ceil(digitalizedImage->getNbOfLines() / nBlocks);
	
	nextPow = nextPowOf2(nBlocks);
	interpolePpcm = ppcm(nBlocks, nextPow);
	interpoleFactor = (int) floor(interpolePpcm / nBlocks);
	invInterpoleFactor = (int) floor(interpolePpcm / nextPow);

	double *slopes = (double *) malloc(nBlocks*sizeof(double));
	double *interpolSlopes = (double *) malloc(interpolePpcm*sizeof(double));
	double *sampledSlopes = (double *) malloc(nextPow*sizeof(double));

	processBlocks(slopes, interpolSlopes);

	sample(interpolSlopes, sampledSlopes);
	
	sinBuild(sampledSlopes);
	
	outputResult=findMax();

	free(slopes);
	free(interpolSlopes);
	free(sampledSlopes);

	return outputResult;
}

///////////////////////////////////////////////////
// void sample(double *slopes, double *res)
///////////////////////////////////////////////////
// Routine resample the signal contained in slopes to res
// Inputs
//    *slopes    a pointer to a double array containing the signal
// Outputs
//    *res       a pointer to a double array that will contain results 

void vaCenter::sample(double* slopes, double * res){
	// sampling by taking the mean value of each segment
	for (int i = 0 ; i < nextPow ; i++){
		int index = (i * invInterpoleFactor) + (int)(invInterpoleFactor / 2);
		double val = slopes[index];
		res[i] = val;
	}
}

/////////////////////////////////////////////////////////////
// void processBlocks(double *slopes, double *interpolSlopes)
/////////////////////////////////////////////////////////////
// Routine to perform calculations on each block of image
// Outputs 
//      *slopes           the pointer to the double array 
//                        containing slopes measured
//      *interpolSlopes   the pointer to the double array 
//                        containing interpolated slopes

void vaCenter::processBlocks(double *slopes, double *interpolSlopes){
	vaCameraImageTyp *pBuffer;
	double crtSlope = 0;

	for (int k = 0 ; k < nBlocks ; k++) {
		//read one block information from file
		pBuffer=digitalizedImage->getPtrToLine(k*blockSize);

		vaLog.Print(vaDebug, "Bloc %d :\t", k + 1);
		
		crtSlope = slopeProcess(sobelFilteringH(pBuffer), sobelFilteringV(pBuffer));
		slopes[k] = crtSlope;
		int interpoleIndex = k * interpoleFactor;
		interpolSlopes[interpoleIndex] = crtSlope;

		// Interpolation of slopes
		// All excepted first and last
		if ((k > 0) && (k < (nBlocks - 1))){
			interpolation(interpolSlopes,(k - 1) * interpoleFactor, interpoleIndex);
		}
		// For the last
		if (k == (nBlocks - 1)){
			interpolSlopes[interpolePpcm - 1] = crtSlope;
			interpolation(interpolSlopes,(k - 1) * interpoleFactor, interpolePpcm - 1);
		}
		if(vaParameters.showDebugInfo())
			printf("--> Slope : %f \n", slopes[k]); fflush(stdout);
		freeSobelTmpBuffers();
	}
	if(vaParameters.showDebugInfo())
		printf("<<<< Slopes measure made >>>>\n\n"); fflush(stdout);
}

//////////////////////////////////////////////////////////
// void freeSobelTmpBuffers()
//////////////////////////////////////////////////////////
// Free the memory allocated for the sobel mask computation 
void vaCenter::freeSobelTmpBuffers()
{
	if(PHSobel.picture!=NULL)	// free memory
		delete [] PHSobel.picture;
	if(PVSobel.picture!=NULL)	// free memory
		delete [] PVSobel.picture;
}

//////////////////////////////////////////////////////////
// PictureSigned * sobelFilteringH(vaCameraImageTyp * pBuffer)
//////////////////////////////////////////////////////////
// Routine to compute sobel filtering in the Horizontal 
// direction of an image contained in    pBuffer
// Inputs
//    pBuffer      char pBuffer pointer containing data
// Outputs
//    pointer to the filtered Picture struct

PictureSigned* vaCenter::sobelFilteringH(vaCameraImageTyp * pBuffer){
	POrig.x       = imageWidth;
	POrig.y       = blockSize;
	POrig.picture = pBuffer;
	
	vaLog.Print(vaDebug, "    Sobel Filtering in X axis\n");
	if (Filter(&POrig, &PHSobel, HSobel) == 1){
		vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "for horizontal Sobel filter");
	}
	return &PHSobel;
}

//////////////////////////////////////////////////////////
// PictureSigned * sobelFilteringV(vaCameraImageTyp * pBuffer)
//////////////////////////////////////////////////////////
// Routine to compute sobel filtering in the Vertical 
// direction of an image contained in    pBuffer
// Inputs
//    pBuffer      char pBuffer pointer containing data
// Outputs
//    pointer to the filtered PictureSigned struct

PictureSigned* vaCenter::sobelFilteringV(vaCameraImageTyp * pBuffer){
	POrig.x       = imageWidth;
	POrig.y       = blockSize;
	POrig.picture = pBuffer;

	vaLog.Print(vaDebug, "    Sobel Filtering in Y axis\n");
	if (Filter(&POrig, &PVSobel, VSobel) == 1){
		vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "for vertical Sobel filter");
	}
	return &PVSobel;
}

///////////////////////////////////////////////////
// double slopeProcess(PictureSigned * PHSobel, 
//                     PictureSigned * PVSobel)
///////////////////////////////////////////////////
// Routine to compute the mean slope inside a block
// Inputs
//    *PHSobel     pointer to the PictureSigned struct
//                 that contains the H-Sobel-filtered image
//    *PVSobel     pointer to the PictureSigned struct
//                 that contains the V-Sobel-filtered image
// Outputs
//    double       slope mesured in that block in degrees

double vaCenter::slopeProcess(PictureSigned *PHSobel, PictureSigned *PVSobel){
	// total x et y positifs et negatifs
	int a, totxp = 0, totxn = 0, totyp = 0, totyn = 0;
	double angle1;
	double angle2;

	for (int i = 1 ; i < imageWidth - 1 ; i++){
//		for (int j = 1 ; j < blockSize - 1 ; j += increment){//
		for (int j = 1 ; j < vaParameters.getNbOfSamplesByBlockForCentering(); j += vaParameters.getCenterIncrement()){//
			a = (int)PHSobel->picture[j*imageWidth + i];
			if (a > 0){
				totxp += a;
				totyp += (int)PVSobel->picture[j * imageWidth + i];
			}
			else if (a < 0){
				totxn += a;
				totyn += (int)PVSobel->picture[j * imageWidth + i];
			}
		}
	}
	
	if(totxp != 0){
		angle1 = rad2deg(atan((double)totyp / (double)totxp));
	}else{
		angle1 = 0;
	}
	if(totxn != 0){
		angle2 = rad2deg(atan((double)-totyn / (double)totxn));
	}else{
		angle2 = 0;
	}
	vaLog.Print(vaDebug, "angle1: %f \tangle2: %f slope: %f\n", angle1,angle2, (angle1 - angle2) / 2); //DEBUG!!!
//	printf("          totyp: %i, totyn: %i  totxn: %i totxn: %i\n", totyp, totyn, totxp ,totxn); fflush(stdout);	//DEBUG!!!
	return (angle1 - angle2) / 2;
}

///////////////////////////////////////////////////////////
// void sinBuild(double *slopes)
///////////////////////////////////////////////////////////
// Routine to compute the sine signal from the slopes
// Inputs
//    *slopes    the pointer to the double array containing
//               the slopes measured.
void vaCenter::sinBuild(double *slopes){

	fftRealMat  = *new Matrix(nextPow);
	fftImagMat  = *new Matrix(nextPow); 
	ifftRealMat = *new Matrix(nextPow);  //all initialized to 0.0
	ifftImagMat = *new Matrix(nextPow);
	unaryMat    = *new Matrix(nextPow);
	ifftTotMat = *new Matrix(ifftRealMat.nRow(), 2); //Buffer to save fourier coeffs two-dims : im and real parts

	for (int i = 1 ; i < nextPow + 1 ; i++){
		fftRealMat(i) = slopes[i - 1];      //initialize to slopes values
	}
	if(vaParameters.showDebugInfo())
	{
		printf("Before smoothing\n"); fflush(stdout);
		drawSinWithChars(&fftRealMat);
	}
	fft(fftRealMat, fftImagMat);
	unaryMat(1) = 1; unaryMat(2) = 1; unaryMat(ifftRealMat.nRow()) = 1;   //1st, 2nd and last one values will be selected
	

	vaLog.Print(vaInfo, "FFT coefficients\n");
	vaLog.Print(vaInfo, "----------------\n");
	vaLog.Print(vaInfo, "DC         coeff : %f\n", fftRealMat(1));
	vaLog.Print(vaInfo, "Amplitude  coeff : %f %f\n", fftRealMat(2), fftImagMat(2));
	vaLog.Print(vaInfo, "Second     coeff : %f %f\n", fftRealMat(3), fftImagMat(3));
	vaLog.Print(vaInfo, "Third      coeff : %f %f\n\n", fftRealMat(4), fftImagMat(4));

	printf("FFT coefficients\n"); fflush(stdout);
	printf("----------------\n"); fflush(stdout);
	printf("DC         coeff : %f\n", fftRealMat(1)); fflush(stdout);
	printf("Amplitude  coeff : %f %f\n", fftRealMat(2), fftImagMat(2)); fflush(stdout);
	printf("Second     coeff : %f %f\n", fftRealMat(3), fftImagMat(3)); fflush(stdout);
	printf("Third      coeff : %f %f\n\n", fftRealMat(4), fftImagMat(4)); fflush(stdout);
	printf("Fourth     coeff : %f %f\n\n", fftRealMat(5), fftImagMat(5)); fflush(stdout);
	printf("Fifth      coeff : %f %f\n\n", fftRealMat(6), fftImagMat(6)); fflush(stdout);
	
	//Filtering the Fourier coeffs matrix
	for (int j = 1 ; j < ifftRealMat.nRow() + 1 ; j++){
		ifftRealMat(j) = fftRealMat(j) * unaryMat(j);
		ifftImagMat(j) = fftImagMat(j) * unaryMat(j);
		
		//Saving fourier coeffs in a Matrix
		ifftTotMat(j, REAL) = ifftRealMat(j);
		ifftTotMat(j, IMAG) = ifftImagMat(j);
	}

	ifft(ifftRealMat, ifftImagMat);  //Real part of the sine is in ifftRealMat Matrix
	if(vaParameters.showDebugInfo())
	{
		printf("After smoothing\n"); fflush(stdout);
		drawSinWithChars(&ifftRealMat);
	}
}
 
///////////////////////////////////////////////////
// void drawSinWithChars(Matrix *mat)
///////////////////////////////////////////////////
// Routine that draws on console the values contained
// in the Matrix pointed by mat
// Inputs
//     *mat     pointer to the matrix to be displayed

void vaCenter::drawSinWithChars(Matrix *mat){
	for (int i = 1 ; i < mat->nRow() + 1 ; i++){
		for (int j = 0 ; j < (int)(2*(*mat)(i)) + 40; j++ ){
			printf(" "); fflush(stdout);
		}
		printf("|\n"); fflush(stdout);
	}
}

///////////////////////////////////////////////////
// void findMax()
///////////////////////////////////////////////////
// Routine to compute the max values and the ideal 
// stop position.

vaCenteringCorrection vaCenter::findMax(){
//	double maxVal = numeric_limits<double>::min();
//	double minVal = numeric_limits<double>::max();
	double maxVal=-6500000;
	double minVal=6500000;
	int minIndex=0;      //Block index of the min sine value
	int maxIndex=0;      //Block index of the max sine value
	int realMaxIndex;  //Block index of the real sine value (sin->cos)
	double sinAmplitude;
	vaCenteringCorrection outputResult;

	for (int i = 1; i < ifftRealMat.nRow() + 1 ; i++){
		double val = (double)ifftRealMat(i, REAL);
		if (val > maxVal){
			maxVal   = val;
			maxIndex = i;
		}
		if (val < minVal){
			minVal   = val;
			minIndex = i;
		}
	}
	
	vaLog.Print(vaDebug, "increment: %i , \tnbOfSamplesByBlock: %i\n", vaParameters.getCenterIncrement() , vaParameters.getNbOfSamplesByBlockForCentering());	//	DEBUG!!!
	vaLog.Print(vaDebug, "Max index : %d\n", maxIndex);

	realMaxIndex = (int)ceil((maxIndex + minIndex) / 2);
	vaLog.Print(vaDebug, "Real max index (sin -> cos correction): %d\n\n", realMaxIndex);

	sinAmplitude = complexModulus(ifftTotMat(2, REAL), ifftTotMat(2, IMAG));

	outputResult.amplitude = (int)(sinAmplitude * dCenterScaleFactor);
	outputResult.position = (realMaxIndex*360)/nBlocks;
	if(ifftTotMat(2, IMAG)>0)
	{
		vaLog.Print(vaInfo, "Centering amplitude: %f, changing direction\n", 
						ifftTotMat(2, IMAG));	//DEBUG!!!
		outputResult.position+=180;
		if(outputResult.position>=360)
			outputResult.position-=360;
	}

	return outputResult;
}

///////////////////////////////////////////////////////////////
// void correctRadialPosition(double correction)
///////////////////////////////////////////////////////////////
// moves radially to perform the centering correction
// Inputs
//    correction   double the amplitude of the correction (in um)

void correctRadialPosition(double correction)
{
	vaForwardInfo rForwardInformation;

	rForwardInformation.bTracesFound = true;	//by default
	rForwardInformation.uiPxlForward = (unsigned int)correction;
	rForwardInformation.uiRingNumber = vaParameters.getRingNumber();	// 0 by default

	if(!vaScanner.radialForward(rForwardInformation))
		vaLog.PrintMsgWithID(Error_ReachEndOfRadialDisplacementID_122);
}

////////////
// UTILS ///
////////////

///////////////////////////////////////////////////////////////
// double complexModulus(double realPart, double imagPart)
///////////////////////////////////////////////////////////////
// Routine to compute the complex modulus of a complex number
// Inputs
//    realPart   double real part value of the complex number
//    imagPart   double imaginary part value of the complex number
// Outputs
//    double     complex modulus of the complex number

double vaCenter::complexModulus(double realPart, double imagPart){
	return sqrt(realPart * realPart + imagPart * imagPart);
}

//////////////////////////////////////////////////////
// double rad2deg(double x)
//////////////////////////////////////////////////////
// Routine to compute a degree value from a radian one
// Inputs
//    x        radian value to be converted
// Outputs
//    double   degree value resulting of conversion

double vaCenter::rad2deg(double x){
	return (x * 180) / PI;
}

///////////////////////////////////////////////////
// int ppcm(int x, int y)
///////////////////////////////////////////////////
// Routine to compute the ppcm of two values
// Inputs
//    x		first value
//    y     second value
// Outputs
//    int   ppcm

int vaCenter::ppcm(int x,int y){
    int a = x;
    int b = y;
    while (a!=b){
		while (a>b) b=b+y;
		while (a<b) a=a+x;
    }
    return a;
}

////////////////////////////////////////////////////////////////////
// void Interpolation(double * table, int startIndex, int stopIndex)
////////////////////////////////////////////////////////////////////
// Routine to compute the interpolation inside an array
// Inputs
//    table		  the array containing data
//	  startIndex  start index of interpolation
//    stopIndex   stop index of interpolation
void vaCenter::interpolation (double * table, int start, int stop){

	double startVal = table[start];
	double stopVal  = table[stop];
	int diff     = stop - start;
	double slope = (stopVal - startVal) / diff;
	
	//Interpolation linéaire
	for (int i = 1 ; i < diff ; i++){
		table[i + start] = double(startVal + slope * i);
	}

}

////////////////////////////////////////////////////////////////////
// int nextPowOf2(int start)
////////////////////////////////////////////////////////////////////
// Routine to compute the next power of two number
// after start value.
// Inputs
//    start		  the start value
int vaCenter::nextPowOf2(int start){
	int N = start;  // Number of data points
	int M = (int)(log( (double)N )/log(2.0) + 0.5);  // N = 2^M
	return (int)(pow(2.0,(double)M) + 0.5);
}
