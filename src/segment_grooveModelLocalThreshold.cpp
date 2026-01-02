/********************************************************************************
 Visual Audio Project
 june 2005	
 File Name: segment_grooveModelLocalThreshold.cpp

 Method: 
	1) localize the transitions with the localisator tool
	2) defines the min and max values used for rough localisation 
	          and for the threshold definition 
	3) fine localization of the edges using local thresholding
*********************************************************************************/ 

#include "Segmentor.h"
#include "va_last_h.h"  //BAPST

segment_grooveModelLocalThreshold::segment_grooveModelLocalThreshold(acquiredRing* _digitalizedImage, float _thresholdFactor)
{
	initSegmentor(_digitalizedImage);
	initLocalisator(nbOfColumns);
	fThresholdFactor=_thresholdFactor;	//	was 0.2f;
	bFixedLocalisatorValues=false;
}

segment_grooveModelLocalThreshold::segment_grooveModelLocalThreshold(acquiredRing* _digitalizedImage,  
														 float _thresholdFactor, 
														 int _localisatorSize)
{
	initSegmentor(_digitalizedImage);
	initLocalisator(nbOfColumns, _localisatorSize);
	fThresholdFactor=_thresholdFactor;	//	was 0.2f;
	bFixedLocalisatorValues=true;
}

void segment_grooveModelLocalThreshold::finalize()
{
	finalizeLocalisator();
}

short segment_grooveModelLocalThreshold::segmentInitialLine(st_line_info &line_val, 
									long startIndex, 
									long nbOfLines)
{
	// use only a one-line ring with mean data to initialise
	acquiredRing* tmpDigitalizedImage =digitalizedImage;
	
	//lionel added if for BDRS
	if(!vaParameters.getDiscIsShrunk()){
		// the +1 is used to bypass the first line, which is sometimes completely white
		digitalizedImage=digitalizedImage->getInitialisationRing(startIndex+1, nbOfLines);
		
		// to init the localisator
		computeLineDerivative(localisator, 0, getLocalisatorSize());
		if(!bFixedLocalisatorValues)
			initLocalisatorWithFirstLines(line_val, 0, nbOfLines);
	}
	else{
	// to init the localisator
		computeLineDerivative(localisator, startIndex, getLocalisatorSize());
		if(!bFixedLocalisatorValues)
			initLocalisatorWithFirstLines(line_val, startIndex, nbOfLines);
	}

	num_edge=-1;
	searchingEndOfTrace=false;

	//lionel added if for BDRS
	if(!vaParameters.getDiscIsShrunk()){
		// Call the specific part of the segmentation (which is different for each edge detection method)
		specificSegment(0);
	}
	else{
		// Call the specific part of the segmentation (which is different for each edge detection method)
		specificSegment(startIndex);
	}

	// store the candidates in the array
	num_edge++;
	memcpy(line_val.p_white_pixels,tab_edge_tmp,
			(num_edge)*sizeof(st_white_pixels));
	line_val.nb_white_pixels=(small_index_t)(num_edge);
	
	//lionel added if for BDRS
	if(!vaParameters.getDiscIsShrunk()){
		// set the complete image back
		delete(digitalizedImage);
		digitalizedImage=tmpDigitalizedImage;
	}
	return num_edge;
}

/*%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
% function getLocalThreshold
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%*/
edgePosition_t segment_grooveModelLocalThreshold::getLocalThreshold(edgePosition_t valMin, edgePosition_t valMax)
{
	return valMin+(valMax-valMin)*fThresholdFactor;
}

/*%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
% function specificSegment
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%*/

void segment_grooveModelLocalThreshold::specificSegment(large_index_t currentLineIndex, bool optimized)
{
	small_index_t	i,iCurrentPixelIndex=0, middleOfTrace, iTmpIndex;
	short			yMin, yMax;
	int				iNbOftraces=0;
	bool			bSearch2ndEnd=false, bFoundEdge=false;

	computeLineDerivative(localisator, currentLineIndex, getLocalisatorSize(), optimized);
	iNbOftraces=localiseMinMax();

	//minTab and maxTab contain all the min and max positions of the current line

	for(i=1; i<iNbOftraces; i++)
	{
		yMin = findMin(currentLineIndex, minTab[i-1], maxTab[i]);
		yMax = findMax(currentLineIndex, maxTab[i], minTab[i]);
		epSeuil=getLocalThreshold(yMin, yMax);
		bFoundEdge=false;

		middleOfTrace=(small_index_t)((maxTab[i]+minTab[i])*0.5);

		iTmpIndex=(small_index_t)((maxTab[i]+minTab[i-1])*0.5);
		if(iCurrentPixelIndex<iTmpIndex)
			iCurrentPixelIndex=iTmpIndex;
		while(iCurrentPixelIndex<middleOfTrace-1)
		{	// binarisation:start of trace
			if (digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex)>=epSeuil){
				num_edge++;
				tab_edge_tmp[num_edge].start=subPixelInterpolate(iCurrentPixelIndex-1,
							digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex-1),
							iCurrentPixelIndex, digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex),
							epSeuil);
				iCurrentPixelIndex=middleOfTrace;
				bFoundEdge=true;
			}
			iCurrentPixelIndex++;
		}
		if(!bFoundEdge)
		{	// if not found from middle of the trace, then look backward
			iCurrentPixelIndex=(small_index_t)((maxTab[i]+minTab[i-1])*0.5);
			while(iCurrentPixelIndex>minTab[i-1])
			{	// binarisation:start of trace
				if (digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex)>=epSeuil){
					num_edge++;
					tab_edge_tmp[num_edge].start=subPixelInterpolate(iCurrentPixelIndex-1,
								digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex-1),
								iCurrentPixelIndex, digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex),
								epSeuil);
					bFoundEdge=true;
					iCurrentPixelIndex=minTab[i-1];
				}
				iCurrentPixelIndex--;
			}
		}

		iCurrentPixelIndex=middleOfTrace;
		if(bFoundEdge)
		{	
			yMin = findMin(currentLineIndex, minTab[i], maxTab[i+1]);
			epSeuil=getLocalThreshold(yMin, yMax);
			bFoundEdge=false;
			while(iCurrentPixelIndex<(minTab[i]+maxTab[i+1])*0.5)
			{	// binarisation: end of trace
				if (digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex)<epSeuil)
				{	// if black => intergroove
					if(bSearch2ndEnd)
					{
						tab_edge_tmp[num_edge].stop=subPixelInterpolate(iCurrentPixelIndex-1,
								digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex-1),
								iCurrentPixelIndex, digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex),
								epSeuil);
						bSearch2ndEnd=false;
						bFoundEdge=true;
					}
				}
				else
					bSearch2ndEnd=true;
				iCurrentPixelIndex++;
			}
			if(!bFoundEdge)
			{	// if not found from middle of the trace, then look forward 
				// no 2nd end search this time
				while(iCurrentPixelIndex<=maxTab[i+1])
				{	// binarisation:start of trace
					if (digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex)<epSeuil){
						tab_edge_tmp[num_edge].stop=subPixelInterpolate(iCurrentPixelIndex-1,
									digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex-1),
									iCurrentPixelIndex, digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex),
									epSeuil);
						bFoundEdge=true;
						iCurrentPixelIndex=maxTab[i+1];
					}
					iCurrentPixelIndex++;
				}
			}
			if(!bFoundEdge)
			{
				num_edge--;
			}
		}
	}
}
