/********************************************************************************
Visual Audio Project
File Name: segment_grooveModelLSQ.cpp	

Function: localize the edges by thresholding on the LMS linear fitting of the transition area
The edge is then localized on the LSQ fitting, either at the minimum or at the middle


Parameters:
digitalizedImage: acquired ring image 
derivSamplesNbr: size of the box function used for the derivative approximation	
toleranceFactor: tolerance to accept or reject an extremum of the derivative as being an edge
derivePercentage: facteur multiplicatif par rapport au min/max de la derivee. 
				All the neighboring points having an absolute value > than
				derivePercentage*minmax(derivee) will be used for the LMS computation
			    => when derivePercentage is large, there will be less points 
			    used for the LMS computation
			
		=> it is adviced to used a low derivative smoothing (= low derivSamplesNbr) with a small percentage
		=> or a large derivative smoothing (= large derivSamplesNbr) with a large percentage

useMiddleOfSlope:	if true: use the middlie of the slope to detect the edge position
 					if false: use the minimum between two traces to detect the edge position

 Method: 
	1) localize the trace using the localisator tool
	2) definition of the min and max
	3) localize the transitions with a derivative approximation
	4) LMS fitting of the transition
	5) edge detection on the middle or minimum (minimum grey level between 2 traces) of the LMS fitting
*/ 

#include "Segmentor.h"
#include "va_last_h.h"  //BAPST

segment_grooveModelLSQ::segment_grooveModelLSQ(acquiredRing* _digitalizedImage, 
						 int _derivSamplesNbr, 
						 int toleranceFactor, 
						 float _derivePercentage, 
						 bool _useMiddleOfSlope)
{
	iniLSQ(_digitalizedImage, _derivSamplesNbr, toleranceFactor, 
			_derivePercentage, _useMiddleOfSlope);
	initLocalisator(nbOfColumns);
}

void segment_grooveModelLSQ::finalize()
{
	finalizeLocalisator();
	if (badLSQSlope>0)
		vaLog.PrintMsgWithID(Warning_BadLSQSlopesID_14, badLSQSlope);
	if(lWLSQcounter>0)
		vaLog.Print(vaInfo,"%i corrections by WLMS\n", lWLSQcounter);
	vaLog.Print(vaInfo,"%i good slopes LMS (%f%) \n %i bad slopes LMS (%f%)\n", goodLSQSlope, goodLSQSlope*100.0/(goodLSQSlope+badLSQSlope),badLSQSlope, badLSQSlope*100.0/(goodLSQSlope+badLSQSlope));	//	DEBUG!!!!
	vaLog.Print(vaInfo,"%i with R<.99 (%f%)\n", lWLSQcounter, lWLSQcounter*100.0/(goodLSQSlope+badLSQSlope),badLSQSlope, badLSQSlope*100.0/(goodLSQSlope+badLSQSlope));	//	DEBUG!!!!
}

short segment_grooveModelLSQ::segmentInitialLine(st_line_info &line_val, 
									long startIndex, 
									long nbOfLines)
{
	// use only a one-line ring with mean data to initialise
	acquiredRing* tmpDigitalizedImage =digitalizedImage;
// the +1 is used to bypass the first line, which is sometimes completely white
	digitalizedImage=digitalizedImage->getInitialisationRing(startIndex+1, nbOfLines);

	// to init the localisator 
	computeLineDerivative(localisator, 0, getLocalisatorSize());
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

/*%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
% function findMaxDerivative: find forward, take the first
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%*/
int segment_grooveModelLSQ::findMaxDerivative(int startIndex, int stopIndex)
{
	int currentIndex=startIndex;
	int localTolerance=tolerance;
	
	while(derivee[currentIndex+1]<=derivee[currentIndex] && currentIndex<stopIndex)
		currentIndex++;

	while(localTolerance>tolerance/10)
	{
		while(currentIndex<stopIndex)
		{
			if(derivee[currentIndex+1]<derivee[currentIndex] && derivee[currentIndex]>localTolerance)
				return currentIndex;
			currentIndex++;
		}
		currentIndex=startIndex;
		localTolerance=(int)(localTolerance*0.9);
	}
	return -1;
}

/*%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
% function findMinDerivative: find backward, take the first
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%*/
int segment_grooveModelLSQ::findMinDerivative(int stopIndex, int startIndex)
{
	int currentIndex=startIndex;
	int localTolerance=tolerance;

	while(derivee[currentIndex+1]>=derivee[currentIndex] && currentIndex>stopIndex)
		currentIndex--;

	while(localTolerance>tolerance/10)
	{
		while(currentIndex>stopIndex)
		{
			if(derivee[currentIndex-1]>derivee[currentIndex] && derivee[currentIndex]<-localTolerance)
				return currentIndex; //minIndex=currentIndex;
			currentIndex--;
		}
		currentIndex=startIndex;
		localTolerance=(int)(localTolerance*0.9); 
	}
	return -1;
}

/*%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
% function specificSegment: 
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%*/

void segment_grooveModelLSQ::specificSegment(large_index_t currentLineIndex, bool optimized)
{
	small_index_t i=0;
	short yMin, yMax;
  // bool LastMinExists=false; //BAPST unused
	edgePosition_t a, b;	// coefficients de la LSQ pour les pentes
	small_index_t startIndex, stopIndex;
	small_index_t xMin=getLocalisatorSize(), xMax=getLocalisatorSize();
	int iNbOftraces=0;
	//int middleOfTrace;

	computeLineDerivative(derivee, currentLineIndex, derivSamplesNbr);
	computeLineDerivative(localisator, currentLineIndex, getLocalisatorSize());
	iNbOftraces=localiseMinMax();

	for(i=1; i<iNbOftraces; i++)
	{
		// get next min/max y value (light intensity)
		yMin = findMin(currentLineIndex, minTab[i-1], maxTab[i]);
		yMax = findMax(currentLineIndex, maxTab[i], minTab[i]);

		//middleOfTrace=(int)((maxTab[i]+minTab[i])*0.5);

		// get next min/max from derivative to localise edge
		xMax = findMaxDerivative((maxTab[i]+minTab[i-1])/2, minTab[i]-1);// middleOfTrace-1);
//		xMin = findMinDerivative(middleOfTrace+1, (minTab[i]+maxTab[i+1])/2);
		xMin = findMinDerivative(maxTab[i]+1, (int)((minTab[i]+maxTab[i+1])*0.5));

		if(xMax>0 && xMin>0)
		{
/*			if(fabs(derivee[xMax]+derivee[xMin])>derivSamplesNbr*100)
			{
				//=> corriger avec nextMin ou nextMax!!
				printf("%i: xMax (%i, %f), xMin: (%i,%f)\n", currentLineIndex, xMax, derivee[xMax], xMin,derivee[xMin]); fflush(stdout);
			}
*/
			num_edge++;
			findstartStopIndex(derivee, xMax, &startIndex, &stopIndex);
			findLSQ(currentLineIndex, startIndex, stopIndex, &a, &b);
			if(bUseMiddleOfSlope)
				tab_edge_tmp[num_edge].start=getXvalueFromLSQ((yMax+yMin)*0.5, a, b, xMax);
			else
				tab_edge_tmp[num_edge].start=getXvalueFromLSQ(yMin, a, b, xMax)+10;

			yMin = findMin(currentLineIndex, minTab[i], maxTab[i+1]);
			findstartStopIndex(derivee, xMin, &startIndex, &stopIndex);
			findLSQ(currentLineIndex, startIndex, stopIndex, &a, &b);
			if(bUseMiddleOfSlope)
				tab_edge_tmp[num_edge].stop=getXvalueFromLSQ((yMax+yMin)*0.5, a, b, xMin);
			else
				tab_edge_tmp[num_edge].stop=getXvalueFromLSQ(yMin, a, b, xMin)-10;
		}
	}
}
