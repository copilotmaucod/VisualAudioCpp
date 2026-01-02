/********************************************************
* vacenter.h
* Author: Simon Gremaud, adapted by Sylvain Stotzer
* used for the film centering mode
*******************************************************/
#ifndef VACENTER
#define VACENTER 

// CENTER.H
#include "matrix.h"
#include "fft.h"
#include "filter.h"
#include "acquiredRing.h"

/***************************
* Type definition
***************************/

typedef struct{
	int position;
	int amplitude;
}vaCenteringCorrection;

/***************************
* vaCenter class
***************************/

class vaCenter {

public:
	vaCenter()
		{dCenterScaleFactor = 5;};
	~vaCenter(){};
	vaCenteringCorrection getCorrection(acquiredRing*  _digitalizedImage);

private:
	FILE *stream;

	// Pictures used to contain the different manipulated buffers
	Picture  POrig;
	PictureSigned PHSobel, PVSobel;

	// Matices used to compute the fft and the ifft
	Matrix fftRealMat, fftImagMat, unaryMat, ifftRealMat, ifftImagMat, ifftTotMat;

	int	nBlocks;			// nb of blocks 
	int nextPow;			// next power of 2 -> used with fft
	int interpoleFactor;	// interpolation factor
	int invInterpoleFactor;	// inverse interpolation factor
	int interpolePpcm;		// ppcm of nextPow and nBlocks
	int blockSize;	// 
	int imageWidth;			// from digitalizedImage
	double dCenterScaleFactor;	// correction pour arriver en pixels => rajouter encore un facteur pour l'optique

	acquiredRing*  digitalizedImage;

private:
/////////////////////////////////////////////////////////////
// void processBlocks(double *slopes, double *interpolSlopes)
/////////////////////////////////////////////////////////////
// Routine to perform calculations on each block of image
// Outputs 
//      *slopes           the pointer to the double array 
//                        containing slopes measured
//      *interpolSlopes   the pointer to the double array 
//                        containing interpolated slopes
void processBlocks(double *slopes, double *interpolSlopes);

//////////////////////////////////////////////////////////
// void freeSobelTmpBuffers()
//////////////////////////////////////////////////////////
// Free the memory allocated for the sobel mask computation 
void freeSobelTmpBuffers();

//////////////////////////////////////////////////////////
// PictureSigned * sobelFilteringH(vaCameraImageTyp * pBuffer)
//////////////////////////////////////////////////////////
// Routine to compute sobel filtering in the Horizontal 
// direction of an image contained in    pBuffer
// Inputs
//    pBuffer      char pBuffer pointer containing data
// Outputs
//    pointer to the filtered Picture struct
PictureSigned* sobelFilteringH(vaCameraImageTyp * pBuffer);

//////////////////////////////////////////////////////////
// PictureSigned * sobelFilteringV(vaCameraImageTyp * pBuffer)
//////////////////////////////////////////////////////////
// Routine to compute sobel filtering in the Vertical 
// direction of an image contained in    pBuffer
// Inputs
//    pBuffer      char pBuffer pointer containing data
// Outputs
//    pointer to the filtered PictureSigned struct
struct PictureSigned* sobelFilteringV(vaCameraImageTyp * pBuffer);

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
double slopeProcess(PictureSigned* PH, PictureSigned* PV);

///////////////////////////////////////////////////////////
// void sinBuild(double *slopes)
///////////////////////////////////////////////////////////
// Routine to compute the sine signal from the slopes
// Inputs
//    *slopes    the pointer to the double array containing
//               the slopes measured.
void sinBuild(double *slopes);

///////////////////////////////////////////////////
// void findMax()
///////////////////////////////////////////////////
// Routine to compute the max values and the ideal 
// stop position.
vaCenteringCorrection findMax();

///////////////////////////////////////////////////////////////
// void correctRadialPosition(double correction)
///////////////////////////////////////////////////////////////
// moves radially to perform the centering correction
// Inputs
//    correction   double the amplitude of the correction (in um)
void correctRadialPosition(double correction);

///////////////////////////////////////////////////////////////
// double complexModulus(double realPart, double imagPart)
///////////////////////////////////////////////////////////////
// Routine to compute the complex modulus of a complex number
// Inputs
//    realPart   double real part value of the complex number
//    imagPart   double imaginary part value of the complex number
// Outputs
//    double     complex modulus of the complex number
double complexModulus(double realPart, double imagPart);

//////////////////////////////////////////////////////
// double rad2deg(double x)
//////////////////////////////////////////////////////
// Routine to compute a degree value from a radian one
// Inputs
//    x        radian value to be converted
// Outputs
//    double   degree value resulting of conversion
double rad2deg(double x);

///////////////////////////////////////////////////
// void drawSinWithChars(Matrix *mat)
///////////////////////////////////////////////////
// Routine that draws on console the values contained
// in the Matrix pointed by mat
// Inputs
//     *mat     pointer to the matrix to be displayed
void drawSinWithChars(Matrix *mat);

////////////////////////////////////////////////////////////////////
// void Interpolation(double * table, int startIndex, int stopIndex)
////////////////////////////////////////////////////////////////////
// Routine to compute the interpolation inside an array
// Inputs
//    table		  the array containing data
//	  startIndex  start index of interpolation
//    stopIndex   stop index of interpolation
void interpolation (double * table,	int start,int stop);

///////////////////////////////////////////////////
// void sample(double *slopes, double *res)
///////////////////////////////////////////////////
// Routine resample the signal contained in slopes to res
// Inputs
//    *slopes    a pointer to a double array containing the signal
// Outputs
//    *res       a pointer to a double array that will contain results 
void sample(double* slopes, double * res);

////////////////////////////////////////////////////////////////////
// int nextPowOf2(int start)
////////////////////////////////////////////////////////////////////
// Routine to compute the next power of two number
// after start value.
// Inputs
//    start		  the start value
int nextPowOf2(int start);

///////////////////////////////////////////////////
// int ppcm(int x, int y)
///////////////////////////////////////////////////
// Routine to compute the ppcm of two values
// Inputs
//    x		first value
//    y     second value
// Outputs
//    int   ppcm
int ppcm(int x,int y);
	
};
#endif
