/********************************************************************************
Visual Audio Project
File Name: segment_adaptive.cpp	

Function: localize the edges by the extremum of the derivative approximation
*********************************************************************************/

#include "Segmentor.h"
#include "va_last_h.h"  //BAPST
#include <stdio.h>
#include <iostream>

segment_adaptive::segment_adaptive(acquiredRing* _digitalizedImage)
{
	bFixedLocalisatorValues=false;
	initSegmentor(_digitalizedImage);
	initLocalisator(nbOfColumns);
}

segment_adaptive::segment_adaptive(acquiredRing* _digitalizedImage,
								   int _derivSamplesNbr)
{
	initSegmentor(_digitalizedImage);
	initLocalisator(nbOfColumns, _derivSamplesNbr);
}

segment_adaptive::segment_adaptive(acquiredRing* _digitalizedImage,
								   float _localisatorTolerance)
{
	bFixedLocalisatorValues=false;
	initSegmentor(_digitalizedImage);
	initLocalisator(nbOfColumns, _localisatorTolerance);
}

void segment_adaptive::finalize()
{
	finalizeLocalisator();
}

short segment_adaptive::segmentInitialLine(st_line_info &line_val, 
									long startIndex, 
									long nbOfLines)
{
	// use only a one-line ring with mean data to initialise
	acquiredRing* tmpDigitalizedImage =digitalizedImage;

// the +1 is used to bypass the first line, which is sometimes completely white
	digitalizedImage=digitalizedImage->getInitialisationRing(startIndex+1, nbOfLines);

	// to init the localisator 
	computeLineDerivative(localisator, 0, getLocalisatorSize());
	if(!bFixedLocalisatorValues)
		initLocalisatorWithFirstLines(line_val, startIndex, nbOfLines);

	num_edge=-1;
	searchingEndOfTrace=false;

	// Call the specific part of the segmentation (which is different for each edge detection method)
	specificSegment(0);

	// store the candidates in the array
	num_edge++;
	memcpy(line_val.p_white_pixels,tab_edge_tmp,
			(num_edge)*sizeof(st_white_pixels));
	line_val.nb_white_pixels=(small_index_t)(num_edge);
		
	// set the complete image back
	delete(digitalizedImage);
	digitalizedImage=tmpDigitalizedImage;
	return num_edge;
}

/*******************************************************************
* function specificSegment: 
* localize the edges by the extremum of the derivative approximation
* the derivative is computed using the localisator tool
*********************************************************************/

void segment_adaptive::specificSegment(large_index_t currentLineIndex, bool optimized)
{
	small_index_t i=0;
 	int iNbOftraces=0;

	computeLineDerivative(localisator, currentLineIndex, getLocalisatorSize());
	iNbOftraces=localiseMinMax();

	for(i=1; i<iNbOftraces; i++)
	{
		if(maxTab[i]<minTab[i]){
			num_edge++;
			tab_edge_tmp[num_edge].start = subPixel2ndOrderInterpolate(
						localisator[maxTab[i]-1], maxTab[i], 
						localisator[maxTab[i]], localisator[maxTab[i]+1]);
			tab_edge_tmp[num_edge].stop = subPixel2ndOrderInterpolate(
						localisator[minTab[i]-1], minTab[i], 
						localisator[minTab[i]], localisator[minTab[i]+1]);
		}
		else
		{
			printf("%li: maxTab[%i]>minTab[%i]: %i, %i\n", currentLineIndex, i, i, maxTab[i], minTab[i]);	 fflush(stdout);//	DEBUG!!!!
			vaLog.Print(vaDebug, " segmentAdaptive ERROR %i: maxTab[%i]>minTab[%i]: %i, %i\n", currentLineIndex, i, i, maxTab[i], minTab[i]);	//	DEBUG!!!!
		}
	}
}
