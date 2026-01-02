/*-------------------------------------------------------
 VisualAudio.h

---------------------------------------------------------*/
/*------------------------------------------------------
			Variable Name Notation

 Variable Names start with a letter indicating the type 
 of the varaiable is the first letter a 'p' the variable
 is a pointer

 u : unsigned
 (u)i : (unsigned) integer
 s : short
 c : char
 f : float
 d : double
 b : bool
 e : enumeration
 r : records (structs)
 va: Visual Audio DataTyp
--------------------------------------------------------*/

/*------------------------------------------------------
			Function description Notation

	Function Name:	Name of the Function
	FileName : File where the function is defined
	Block : Block where function belongs to
	Description: Short description of what function does
 
    I: Inputs, parameter passed by value

	O: Outputs, Parameter passed by reference
				saved Files
				
	Returns: Return value of the function
	
--------------------------------------------------------*/
#ifndef VISUALAUDIOHEADER
#define VISUALAUDIOHEADER

/*------------------------------------------------------
			All Include Files needed
--------------------------------------------------------*/

#include <time.h>

#include <stdlib.h>
#include <malloc.h>
#include <math.h>

#include "assert.h"
#include "logfile.h"
#include "vaparameters.h"

#include <opencv/cxcore.h>
#include <list>
#include <algorithm>
#include <vector>

using namespace std;    // used for the STL library

/*------------------------------------------------------
			Type definitions
--------------------------------------------------------*/

typedef unsigned char vaCameraImageTyp;

/*		Sound Data Type		*/
typedef double vaSoundDataTyp;

typedef unsigned short	small_index_t;
//typedef unsigned int	large_index_t;
typedef long			large_index_t;
typedef double			edgePosition_t;

typedef struct{
	edgePosition_t start;
	edgePosition_t stop;
} st_white_pixels;

typedef struct{
	small_index_t nb_white_pixels;
	st_white_pixels *p_white_pixels;
}st_line_info;

/*------------------------------------------------------
			Constants
--------------------------------------------------------*/
const double PI =3.14159265358979323846;

// Singy: moved these constants previously in vaParameters.cpp (and defined it as const)
const float fRIAALowBassTurnover = 1000000.0 / (2*PI*3180);   // as defined for the RIAA de-emphasis
const float fRIAABassTurnover    = 1000000.0 / (2*PI*318);    // as defined for the RIAA de-emphasis
const float fRIAATrebleTurnover  = 1000000.0 / (2*PI*75);     // as defined for the RIAA de-emphasis

//Path's and Filenames
//Where acquired Ringdata will be stored
#define vaRINGDATAPATH "RingAcquisition\\Data\\"
//Base Name of the RingData (Basenamex.bin; x=Sequence Number)
#define vaRINGFILENAME "ring"
#define vaRINGANDEDGESFILENAME "ringAndEdges"

//Where Processed intermediate Sound Data will be stored
#define vaINTERFILEPATH "RingProcessing\\Intermediate\\"
//Base Name of the IntermediateData (Basenamex.wav; x=Sequence Number)
#define vaINTERFILENAME "intermediate"

//Where Processed traces will be stored for puzzle
#define vaTRACESPATH "RingProcessing\\Traces\\"

//Name of Forward control structs saved
#define vaFORWCONTFILE "ForwardControl.bin"

//Path where Ouput wavs are saved
#define vaOUTFILEPATH "AudioProcessing\\FinalWav\\"

//BDRS files
#define bdrsGUIPATH "RingProcessing/GUI/"
#define bdrsGUIIMAGE "image"
#define bdrsSHIFTINGTABLE "shiftingTable.txt"
#define bdrsSHIFTINGDATA "shiftingData.txt"

// color definition for the vaRINGANDEDGESFILENAME
const	unsigned char colorTotalExtract[]={255, 0, 0};	// red
const	unsigned char colorTopExtern[]={0, 255, 0};		// green
const	unsigned char colorTopIntern[]={0, 0, 255};		// blue
const	unsigned char colorBottomExtern[]={255, 255, 0};	// yellow
const	unsigned char colorBottomIntern[]={255, 0, 255};	// violet

/*------------------------------------------------------
		Structure Definition
--------------------------------------------------------*/
/*		Header of Acquired Data Structure		*/

typedef struct{
	unsigned short usPxlPerLine;	// Number of Pixels in a line
	unsigned short dummy;	// Number of Pixels in a line
	unsigned int uiLinesPerRing;	// Number of Lines captured per Ring 
									// (Number of samples)
	unsigned char ucBitsPerPxl;		// Number of bits per Pixel grayscale=
									// 8 Bits, BlacknWhite = 1 bits
}vaRingDataHeader;
/* the whole header is currently written on 9 bytes:
	usPxlPerLine: 2 bytes
	dummy: 2 bytes
	uiLinesPerRing: 4 bytes
	ucBitsPerPxl: 1 bytes
so the dummy field was added to read the header correctly, 
but it currently contains no information
Stotzer 10.20002
*/

/*	Acquired Data Structure	*/

typedef struct{
	vaRingDataHeader rHeader;	//Header information 
	vaCameraImageTyp *pvaValues;	//captured Data Table
}vaRingDataTable;



/*	SoundTable Header Structure		*/

typedef struct{
	unsigned int uiNbOfChannels;	//Number of Channels 1=mono, 2=stereo
	unsigned int uiNbOfSamples;		//Nuber of Samples Per Channel
	unsigned int uiSampFreq;		//Samplingfrequency
}vaSoundHeader;

/*	SoundTable Structure		*/

typedef struct{
	vaSoundHeader rHeader;		//Header Information
	vaSoundDataTyp *pvaDataCh1;	//AudioDataTable Audio Samples CH1
	vaSoundDataTyp *pvaDataCh2;	//AudioDataTable Audio Samples CH2
}vaSoundTable;

//  bdrsChar Structures
typedef struct{
	double frequency;
	double amplitude;
}FreqType;

typedef struct{
	bool isValid;
	bool mayBeNoise;
	FreqType *f1;
	FreqType *f2;
	FreqType *f3;
	FreqType *min; //pointer to the minimum amplitude between f1,f2,f3
}FFTChar;

typedef enum{
    bdrsTop,
    bdrsBottom,
    bdrsInner,
    bdrsOuter
}TraceSide;

/*
typedef enum {
	//raising
	bdrsF1_R,				//	= 0
	bdrsF2_R,		        //	= 1
	bdrsF3_R,		        //	= 2
	bdrsU1_R,		        //	= 3
	bdrsU2_R,		        //	= 4
	bdrsU3_R,		        //	= 5
	bdrsMayBeNoise_R,		//	= 6
	bdrsIsValid_R,	        //	= 7
	//falling
	bdrsF1_F,				//	= 0
	bdrsF2_F,		        //	= 1
	bdrsF3_F,		        //	= 2
	bdrsU1_F,		        //	= 3
	bdrsU2_F,		        //	= 4
	bdrsU3_F,		        //	= 5
	bdrsMayBeNoise_F,		//	= 6
	bdrsIsValid_F	        //	= 7
}FFTfield;
*/

/*------------------------------------------------------
		Public Function Declaration
--------------------------------------------------------*/
/***************************************************************
	Function Name:vaPutRingsTogether
	FileName : PutRingsTogetherBlock.cpp
	Block : PutRingsTogether
	Description: This function puts all the consecutive taken 
				 vaINTERFILENAME wavfiles together using the information
				 of vaForwardControl stored in vaFORWCONTFILE 
				 (ForwardControl.bin) at vaINTERPATH
				 !works only for 1 Channel Sound Data

	I:

	O: vaSoundTable *prSoundData
	
	returns : no returns
	*/

void vaPutRingsTogether(vaSoundTable *prSoundData, bool bChangeWayIfNecessary=true);

/***************************************************************
	Function Name:getTotalintermediateSize
	FileName : PutRingsTogetherBlock.cpp
	Description: This function returns the size of all the 
				intermediate files, in order to allocate the memory
				in the putRingsTogether method.

	returns : nb of samples
	*/

unsigned int getTotalintermediateSize();

size_t availableMemoryInMB();
st_line_info* allocateSt_line_info();
st_line_info* allocateSt_line_info(int size);

#endif
