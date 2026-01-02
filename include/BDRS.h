/*-----------------------------------------------------------------------------
 BDRS.h

 Lionel Seydoux
 Version 1.0
 created: 2007 Fribourg
 last modified: 30.01.08

 Functions: contains the first step for the BDRS algorithm, which are
            the creation of the binary and indexed images, an the chunks
            detection.
            currently written in C. maybe change it using C++ classes.
------------------------------------------------------------------------------*/
#ifndef BDRS
#define BDRS

//#define DEBUG_MODE_12

#include "VisualAudio.h"
#include "fft.h"

// Uncomment the following to choose the new chunk detection algorithm
//#define HEINZER_CHUNKING

//Path where BDRS files are stored
#define vaBDRSPATH "RingProcessing/BDRS/"

//Name of the BDRS processed file
#define vaBDRS_FILENAME "cracks.raw"
#define vaBDRS_FILENAME2 "cracks2.raw"
#define vaBDRS_PARMSBACKUP_FILENAME "parmsBackup.txt"



//BDRS structures
typedef struct{
	unsigned short usPxlPerLine;	// Number of Pixels in a line
	unsigned short dummy;	        //
	unsigned int uiLinesPerRing;	// Number of Lines captured per Ring 
									// (Number of samples)
	unsigned char ucBitsPerPxl;		// Number of bits per Pixel grayscale=
									// 8 Bits, BlacknWhite = 1 bits
    unsigned char dummy2;	        //
    unsigned short dummy3;	        //
}vaDataHeader;  //Ring File Header

typedef struct{
	int id;
	bool isAChunk;
  	CvRect boundingBox;
  	CvSeq *contour;
  	double area;
}ChunkObject;         //Chunk definition

typedef struct{	
	//cracks detection
	CvMat *cracksDefinition;
	//chunks definition
	ChunkObject **chunk;
}BDRSAttributes;



//extern  global variables
extern BDRSAttributes bdrsAttr;



//cracks detection methods
int startBDRS(vaForwardInfo fwdShift, int nb_of_files);
void createBinaryImage(FILE **pDataFile, vaDataHeader *pHeader,
                       CvMat *cracksImage, CvMat *cracksImage2);
void detectChunks(CvMat *cracksImage);
void loadCracksDefinition();
void guessHeaderValues(vaDataHeader *header, char *pFileName);


#ifdef HEINZER_CHUNKING

void floatToByteTreshold(CvMat* floatImage, CvMat* byteImage, int nbCol, int nbRow, int treshold);
void noiseReductionFillBlack(CvMat* byteImage, int nbCol, int nbRow, int nbPasses);
void copyImageAndBinarize(int nbCol, int nbRow, uchar* ptr1, uchar* ptr2, int zeroVal);
void floatToByte(CvMat* floatImage, CvMat* byteImage, int nbCol, int nbRow);
void floodFill(CvMat *image);
void closeSmallSurfaces(CvMat *image, CvMat *image2);
void inverseBinaryImage(CvMat *image);
void postProcessing(CvMat *image, CvMat *image2);
CvMat* extractCracks(CvMat *prImageData);

#else // ifdef HEINZER_CHUNKING

void closeUnfinishedLines(CvMat *cracksImage, CvMat *cracksImage2);
CvMat* extractCracks(CvMat *prImageData, float mean);
//filters methods not used.
void createGaussFilter(float* filter, int x, int y, float sX, float sY);
void createGaborFilter(DCplx* pGabor, float *pGaborRe, int N);
DCplx* initGridForGaborFilter(int N, char d, char sx, char sy, float theta);

#endif // ifdef HEINZER_CHUNKING

#endif
