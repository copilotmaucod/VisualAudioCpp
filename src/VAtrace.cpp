/*********************************************************************
* Visual Audio Project
* Author: Sylvain Stotzer
* filename: VATrace.cpp
*
* Function: encapsulates the trace object
**********************************************************************/

#include "VAtrace.h"
#include "corruptedPixelMap.h"
#include <math.h> //BAPST
#include "va_last_h.h"  //BAPST

// index
unsigned int	VA_trace::nextStaticTraceIndex=1; // used to number the traces with a unique index

// construction
edgePosition_t	VA_trace::epTotalEdgesDisplacement=0;
edgePosition_t	VA_trace::epOffAxis=0;
edgePosition_t	VA_trace::epMaxOffAxis=0;
edgePosition_t	VA_trace::epMinOffAxis=0;

// iTotalContinuousEdges: nb of edges which are locally not cut => can be used
// to determine an average disaplacement (low frequencies) caused by the spiral and off-axis
int				VA_trace::iTotalContinuousEdges=0;	 


edgePosition_t VA_trace::getMeanGrooveDisplacement()
{
	if (iTotalContinuousEdges==0)
		return 0;
	return epTotalEdgesDisplacement/iTotalContinuousEdges;
}

//lionel added this constructor for BDRS
VA_trace::VA_trace(VA_trace *oldTrace)
{
	epToleranceMultiplicator = oldTrace->epToleranceMultiplicator;
	epToleranceIncrement = oldTrace->epToleranceIncrement;
	initTrace();
	previousTracePos = oldTrace->previousTracePos;
	raisingBorder = oldTrace->raisingBorder;
	fallingBorder = oldTrace->fallingBorder;
	currentPosIndex = 0;
	lastValidSampleRaisingIndex = -1;
	lastValidSampleFallingIndex = -1;
	lStartTime = 0;
	lStopTime = vaParameters.getLinesPerRing();
	oldRangeWidth = oldTrace->oldRangeWidth;	
	epMeanWidth = oldTrace->epMeanWidth;
	linkedTrace = oldTrace->linkedTrace;
}

VA_trace::VA_trace(st_white_pixels range, large_index_t startTime)
{
	epToleranceMultiplicator=3;
	epToleranceIncrement =vaParameters.getDefaultBorderTolFor2ndPass()/5;

	initTrace();
	previousTracePos=range;

	raisingBorder.start=range.start-epToleranceMultiplicator*vaParameters.getDefaultBorderTol();
	raisingBorder.stop=range.start+epToleranceMultiplicator*vaParameters.getDefaultBorderTol();
	fallingBorder.start=range.stop-epToleranceMultiplicator*vaParameters.getDefaultBorderTol();
	fallingBorder.stop=range.stop+epToleranceMultiplicator*vaParameters.getDefaultBorderTol();
	if(raisingBorder.start<0)
		raisingBorder.start=0;
	oldRangeWidth=range.stop-range.start;
	lStartTime=startTime;

	epMeanWidth=fabs(range.stop -range.start);

	vaLog.Print(vaDebug, "new Trace %u, at %i, (%f, %f)\n", getTraceIndex(), startTime, previousTracePos.start, previousTracePos.stop);
}

VA_trace::~VA_trace(void)
{
	delete[]p_raisingEdges;
	delete[]p_fallingEdges;
}

void VA_trace::initStaticCounters()
{
	epOffAxis=0;
	epMaxOffAxis=0;
	epMinOffAxis=0;
	iTotalContinuousEdges=0;
}

const char* VA_trace::getStringTraceIndex()
{
	long totalTraceIndex=10000*vaParameters.getRingNumber()+uiTraceIndex;
	int indexlength=strlen(ltoa(totalTraceIndex,cTraceIndex,10));
	for (int i=0; i<DEFAULTINDEXLENGTH-indexlength-1;i++)
		cTraceIndex[i]='0';
	sprintf(cTraceIndex+DEFAULTINDEXLENGTH-indexlength-1, "%li", totalTraceIndex);
  return cTraceIndex;
}

void VA_trace::initDispatching()
{
	if (iTotalContinuousEdges!=0)
	{
		VA_trace::epOffAxis+=epTotalEdgesDisplacement/iTotalContinuousEdges;
		if(VA_trace::epMaxOffAxis<VA_trace::epOffAxis)
			VA_trace::epMaxOffAxis=VA_trace::epOffAxis;
		else if(VA_trace::epMinOffAxis>VA_trace::epOffAxis)
			VA_trace::epMinOffAxis=VA_trace::epOffAxis;
	}
	VA_trace::iTotalContinuousEdges=0;
	VA_trace::epTotalEdgesDisplacement=0;
}

void VA_trace::initTrace ()
{
	p_raisingEdges= new edgePosition_t[vaParameters.getLinesPerRing()];
	p_fallingEdges= new edgePosition_t[vaParameters.getLinesPerRing()];

	currentPosIndex=0;
	lastValidSampleRaisingIndex=-1;
	lastValidSampleFallingIndex=-1;
	
	nbOfLeftNeighbours = 0;
	nbOfRightNeighbours = 0;
    meanSize = 0;

	//	iWidthToleranceForBackTracking: 
    //      tolerance to find the correct width back (+/-)
	iWidthToleranceForBackTracking=10*vaParameters.getScaleFactor()/vaScale10x;
	//	iBackWidthOffset: max nb of samples to check back
	iBackWidthOffset=200;
	if(vaParameters.getTheoreticalLinesPerRing()==va130K)
		iBackWidthOffset=iBackWidthOffset*2;

	uiTraceIndex=VA_trace::getNextTraceIndex();
    
	traceState=vaContinuous;
	linkedTrace=vaUndetermined;

	epCurrentToleranceRaisingEdge=
                    epToleranceMultiplicator*vaParameters.getDefaultBorderTol();
	epCurrentToleranceFallingEdge=
                    epToleranceMultiplicator*vaParameters.getDefaultBorderTol();

	initStatisticsCounters();
	
	isValidTrace = true;
	//isInhibited = false;

	if (vaParameters.UseSecondPassBinarization() && !vaParameters.is2ndPass())
		bCheckCorruptedPixMap= false;
	else
		bCheckCorruptedPixMap= vaParameters.useCorruptedPixelMap();
}

void VA_trace::initStatisticsCounters()
{
	// init counters
	count_IWrong=0;
	count_Ambiguous=0;
	count_overlapping=0;
	count_selfOverlappingBorder=0;
	count_corruptedPixels=0;
	count_widthCorrection=0;
}

void VA_trace::initTraceForSecondPass()
{
	currentPosIndex=0;
	lastValidSampleRaisingIndex=-1;
	lastValidSampleFallingIndex=-1;

	traceState=vaContinuous;

	initStatisticsCounters();

	epToleranceMultiplicator=2;
	epToleranceIncrement =vaParameters.getDefaultBorderTolFor2ndPass()/5;

	epCurrentToleranceRaisingEdge=epToleranceMultiplicator*vaParameters.getDefaultBorderTolFor2ndPass();
	epCurrentToleranceFallingEdge=epToleranceMultiplicator*vaParameters.getDefaultBorderTolFor2ndPass();

	this->setCurrentBorders();

	bCheckCorruptedPixMap= vaParameters.useCorruptedPixelMap();
}
void VA_trace::printInfo()
{
	vaLog.Print(vaDebug, "\n* Trace %u, currentPosIndex: %i, start: (%i, %f) , stop: (%i, %f) \n", getTraceIndex(), currentPosIndex, lastValidSampleRaisingIndex, p_raisingEdges[lastValidSampleRaisingIndex], lastValidSampleFallingIndex, p_fallingEdges[lastValidSampleFallingIndex]);
    vaLog.Print(vaDebug, "            borders: start: (%f, %f) , stop: (%f, %f) \n", raisingBorder.start, raisingBorder.stop, fallingBorder.start, fallingBorder.stop);
	vaLog.Print(vaDebug, "            previousTracePos: (%f, %f) \n", previousTracePos.start, previousTracePos.stop);

	vaLog.Print(vaDebug, "    %u  count_IWrong: %i\n", getTraceIndex(), count_IWrong);
	/*
	vaLog.Print(vaDebug, "      count_Ambiguous: %i\n", count_Ambiguous);
	vaLog.Print(vaDebug, "      count_overlapping: %i\n", count_overlapping);
	vaLog.Print(vaDebug, "      count_selfOverlappingBorder: %i\n", count_selfOverlappingBorder);
	vaLog.Print(vaDebug, "      count_corruptedPixels: %i\n", count_corruptedPixels);
	vaLog.Print(vaDebug, "      count_widthCorrection: %i\n", count_widthCorrection);

	if(vaParameters.showDebugInfo() && vaParameters.showErrorsInConsole())
		printf("\n* Trace %u, currentPosIndex: %i, lastValidSampleRaisingIndex: %i, lastValidSampleFallingIndex: %i  \n", getTraceIndex(), currentPosIndex, lastValidSampleRaisingIndex, lastValidSampleFallingIndex); fflush(stdout);
*/
}

large_index_t VA_trace::getNumberOfSamples()
{
	if(lastValidSampleRaisingIndex>lastValidSampleFallingIndex)
		return lastValidSampleRaisingIndex;
	if(lastValidSampleFallingIndex>0 )
		return lastValidSampleFallingIndex;
	return 0;
}

void VA_trace::setLinkedTrace(vaLinkedTraceType _linkedTrace)
{
	linkedTrace=_linkedTrace;
}

/*******************************************
* Trace, state and neighbors accesses
********************************************/

bool VA_trace::hasOtherTrace(pVATrace* otherTrace)
{
	if(linkedTrace==vaOutter || linkedTrace==vaInner)
	{
		if(linkedTrace==vaOutter)
			*otherTrace=getOutterTrace();
		else
			*otherTrace=getInnerTrace();
		if(*otherTrace!=NULL)
			return true;
	}
	return false;
}

void VA_trace::setTraceState(vaTraceStateType newTraceState)
{
	// no change if the state is already cut. This shouldn't be usefull...
	if(traceState==newTraceState)
		return;
	traceState=newTraceState;
	
	if(traceState==vaIncomplete)
		lStopTime=lStartTime+currentPosIndex;
	if (traceState==vaCut)
	{
		vaLog.Print(vaDebug, "Trace %u,  cut at %i, previousTracePos: (%f, %f)\n", getTraceIndex(), lStopTime, previousTracePos.start, previousTracePos.stop);
	}

	if (traceState==vaIncomplete)
	{
		//vaLog.Print(vaDebug, "Trace %u,  incomplete at %i, position: (%f, %f)\n", getTraceIndex(), lStopTime, previousTracePos.start, previousTracePos.stop);
	}
}

bool VA_trace::traceIsComplete()
{
	return (traceState==vaContinuous || traceState==vaTempCut);
}

// getOutterTrace: returns the right trace pointer if it exists, and NULL otherwise
pVATrace VA_trace::getOutterTrace()
{
	if (outterNeighborsList.empty())
		return NULL;
	pVATrace outterTrace = outterNeighborsList.front();
//	if (!isTraceCut(outterTrace))
		return outterTrace;
//	return NULL;
}

// getInnerTrace: returns the right trace pointer if it exists, and NULL otherwise
pVATrace VA_trace::getInnerTrace()
{
	if (innerNeighborsList.empty())
		return NULL;
	pVATrace innerTrace = innerNeighborsList.front();
	if (!isTraceCut(innerTrace))
		return innerTrace;
	return NULL;
}

// setInnerTrace: defines a new trace on the inner side
void VA_trace::setInnerTrace(pVATrace _innerTrace)
{
	innerNeighborsList.push_back(_innerTrace);
	nbOfRightNeighbours++;
}

// setOutterTrace: defines a new trace on the outter side
void VA_trace::setOutterTrace(pVATrace _outterTrace)
{
	outterNeighborsList.push_back(_outterTrace);
	nbOfLeftNeighbours++;
}

bool VA_trace::isTraceContinuous(pVATrace otherTrace)
{
	if(otherTrace==NULL)
		return false;
	if(otherTrace->getTraceState()==vaContinuous)
		return true;
	return false;
}

bool VA_trace::isTraceCut(pVATrace otherTrace)
{
	if(otherTrace==NULL)
		return true;
	if(otherTrace->getTraceState()==vaCut || otherTrace->getTraceState()==vaIncomplete)
		return true;
	return false;
}

/* 
getTimeOverlapping: returns the overlapping time length to decide whether 
					2 traces may be neighbors or not

           ----> time direction
         start time      stop time
  trace 1: |-----------------|
  trace 2:                |-------|
  overlapping= 2           XX
*/

large_index_t VA_trace::getTimeOverlapping(pVATrace otherTrace)
{
	large_index_t startValue;
	large_index_t stopValue;

	if(this->lStartTime > otherTrace->lStartTime)
		startValue=this->lStartTime;
	else
		startValue=otherTrace->lStartTime;
	
	if(this->lStopTime < otherTrace->lStopTime)
		stopValue=this->lStopTime;
	else
		stopValue=otherTrace->lStopTime;

	if (stopValue>startValue)
		return stopValue-startValue;
	else
		return 0;
}
/*********************************************
* Trace construction
********************************************/

/*********************************************
* bestFit: choose the start and stop points 
*	    that best it the trace at the currentPosIndex
*
* returns: the index of the chosen point
* if two positions have been used (one for start, one for stop)
*		 => returns the last index
********************************************/

short VA_trace::bestFit(st_white_pixels* supposedPositions, short nbPositions)
{
	short returnValue=-1;
	edgePosition_t supposedRaisingEdge, supposedFallingEdge;
	bool bEdgeIsTempCut=true;
	bool bWidthRaisingEdgeCorrection=false;
	bool bWidthFallingEdgeCorrection=false;

	// No detected position
	if(nbPositions==0)
	{
		// no position => set default wrong pixel values
		p_raisingEdges[currentPosIndex]=iWrongPixelValue;
		p_fallingEdges[currentPosIndex]=iWrongPixelValue;
		setTraceState(vaTempCut);
		returnValue=-1;
	}
	else
	{
	// 1 detected position
		if(nbPositions==1)
		{
			// only 1 entry in the array => take entry 0 of the array
			supposedRaisingEdge=supposedPositions[0].start;
			supposedFallingEdge=supposedPositions[0].stop;

			/* MARIOTTI: solution to the bad groove reconstruction problem.
			 *
			 * Before: supposed positions out of borders were marked as iWrongPixelValue and later corrected during
			 * a backtracking process. Backtracking process that may introduce errors causing a wrong trace reconstruction.
			 *
			 * Now: supposed positions out of borders are straight corrected when possible: if the other trace position
			 * is acceptable the supposed position out of borders is defined as other position +/- trace mean width.
			 */
			if(!pointIsInsideRaisingBorders(supposedRaisingEdge) && pointIsInsideFallingBorders(supposedFallingEdge)) {
				supposedRaisingEdge=supposedFallingEdge-epMeanWidth;
			}
			else if(!pointIsInsideFallingBorders(supposedFallingEdge) && pointIsInsideRaisingBorders(supposedRaisingEdge)) {
				supposedFallingEdge=supposedRaisingEdge+epMeanWidth;
			}

			returnValue= 0;
		}
		else
		{
		// many detected position 
		// => use the pos with the smallest difference to the previous position
		// use also the width to check the correctness
			int i;
			edgePosition_t	diff,
							oldDiffRaising = epCurrentToleranceRaisingEdge,
							oldDiffFalling = epCurrentToleranceFallingEdge;
			supposedRaisingEdge=iWrongPixelValue;
			supposedFallingEdge=iWrongPixelValue;
			count_Ambiguous++;

			for(i=0; i<nbPositions; i++)
			{
				diff=fabs(this->previousTracePos.start-supposedPositions[i].start);
				if (diff<oldDiffRaising)
				{
					oldDiffRaising=diff;
					supposedRaisingEdge=supposedPositions[i].start;
					returnValue=i;
				}
				diff=fabs(this->previousTracePos.stop-supposedPositions[i].stop);
				if (diff<oldDiffFalling)
				{
					oldDiffFalling=diff;
					supposedFallingEdge=supposedPositions[i].stop;
					returnValue=i;
				}
			}

			// check if start and stop do not overlap
			if(supposedRaisingEdge>supposedFallingEdge && supposedFallingEdge != iWrongPixelValue)
			{
				if (oldDiffFalling>oldDiffRaising)
					supposedFallingEdge=iWrongPixelValue;
				else
					supposedRaisingEdge=iWrongPixelValue;
			}
			
			if(vaParameters.useTraceWidthCorrection())
			{
				// check if the width is correct
				// if not: take the closer value, using the mean width of the current Trace (defined at initialization)
				edgePosition_t epNewWidthStart, epNewWidthEnd, epDiffWidth;
				edgePosition_t epCurrentWidth=fabs(supposedFallingEdge-supposedRaisingEdge);
				edgePosition_t epOldDiffWidth=0.0; //BAPST =0.0
				edgePosition_t epWidthCorrectedSupposedStart=0.0,
                       epWidthCorrectedSupposedEnd=0.0; //BAPST =0.0

				if(supposedRaisingEdge!= iWrongPixelValue && supposedFallingEdge!= iWrongPixelValue)
				{
					epOldDiffWidth = fabs(epCurrentWidth - epMeanWidth);
				//	if(epCurrentWidth>2*epMeanWidth)
				//		vaLog.PrintMsgWithID(Warning_TooLargeTraceWidthID_17, uiTraceIndex, currentPosIndex, epCurrentWidth, epMeanWidth);
				}
				if(epOldDiffWidth > epMeanWidth) //(epCurrentToleranceRaisingEdge+epCurrentToleranceFallingEdge)/2)
				{	
					epOldDiffWidth = epMeanWidth; //(epCurrentToleranceRaisingEdge+epCurrentToleranceFallingEdge)/2;
					for(i=0; i<nbPositions; i++)
					{
						if(supposedRaisingEdge!= iWrongPixelValue)
						{
							// compare to the supposedRaisingEdge  => ev. change the suposedEnd
							epNewWidthStart = supposedPositions[i].stop-supposedRaisingEdge;
							epDiffWidth=fabs(epNewWidthStart - epMeanWidth);
							if(epDiffWidth<epOldDiffWidth && supposedPositions[i].stop>supposedRaisingEdge)
							{
								// printf("%i: mean: %f\n    from (%f, %f), width=%f  diff=%i\n", currentPosIndex, epMeanWidth, supposedRaisingEdge, supposedFallingEdge, epCurrentWidth, (int)epOldDiffWidth); fflush(stdout);
								// printf("      to (%f, %f), width=%f  diff=%i\n", supposedRaisingEdge, supposedPositions[i].stop, epNewWidthStart,(int)epDiffWidth); fflush(stdout);
								epOldDiffWidth=epDiffWidth;
								epWidthCorrectedSupposedEnd=supposedPositions[i].stop;
								count_widthCorrection++;
								bWidthFallingEdgeCorrection=true;
								bWidthRaisingEdgeCorrection=false;
							}
						}
						if(supposedFallingEdge!= iWrongPixelValue)
						{
							// compare to the supposedFallingEdge => ev. change the supposedRaisingEdge 
							epNewWidthEnd = supposedFallingEdge-supposedPositions[i].start;
							epDiffWidth=fabs(epNewWidthEnd - epMeanWidth);
							if(epDiffWidth<epOldDiffWidth && supposedPositions[i].start<supposedFallingEdge)
							{
								// printf("%i: mean:%f\n    from (%f, %f), width=%f  diff=%i\n", currentPosIndex, epMeanWidth, supposedRaisingEdge, supposedFallingEdge, epCurrentWidth, (int)epOldDiffWidth); fflush(stdout);
								// printf("      to (%f, %f), width=%f  diff=%i\n", supposedPositions[i].start, supposedFallingEdge, epNewWidthEnd, (int)epDiffWidth); fflush(stdout);
								epOldDiffWidth=epDiffWidth;
								epWidthCorrectedSupposedStart=supposedPositions[i].start;
								returnValue=i;
								count_widthCorrection++;
								bWidthRaisingEdgeCorrection=true;
								bWidthFallingEdgeCorrection=false;
							}
						}
					}
					if(bWidthRaisingEdgeCorrection && bWidthFallingEdgeCorrection && epWidthCorrectedSupposedStart>epWidthCorrectedSupposedEnd)
					{
						bWidthRaisingEdgeCorrection=false;
						bWidthFallingEdgeCorrection=false;
						count_widthCorrection-=2;
					}

					if(bWidthRaisingEdgeCorrection)
					{
						supposedRaisingEdge=epWidthCorrectedSupposedStart;
						useWidthToEraseBack(p_raisingEdges, p_fallingEdges,
								   currentPosIndex, supposedFallingEdge-supposedRaisingEdge);
					}
					if(bWidthFallingEdgeCorrection)
					{
						supposedFallingEdge=epWidthCorrectedSupposedEnd;
						useWidthToEraseBack(p_fallingEdges, p_raisingEdges,
								   currentPosIndex, supposedFallingEdge-supposedRaisingEdge);
					}
				}
			}
		}

		if(supposedRaisingEdge>supposedFallingEdge && supposedFallingEdge != iWrongPixelValue)
		//RaisingEdge plus loin que Falling Edge
		{
			vaLog.Print(vaDebug, "Trace %i, pos %i: supposedRaisingEdge > supposedFallingEdge : %f > %f \n", uiTraceIndex, currentPosIndex, supposedRaisingEdge,supposedFallingEdge);
			supposedFallingEdge=iWrongPixelValue;
			supposedRaisingEdge=iWrongPixelValue;
		}

		if(supposedRaisingEdge<-1 || supposedRaisingEdge> 2048 || supposedFallingEdge<-1 || supposedFallingEdge>2048)
		//valeurs completement fausses, hors ring
		{
			vaLog.PrintMsgWithID(Error_BadSupposeedPositionID_155,
				currentPosIndex, uiTraceIndex, supposedRaisingEdge, supposedFallingEdge); //	DEBUG!!!!
		}
		
		//lionel removed this part because: false, useless, unused, silly, ...
		/*if(supposedFallingEdge!= iWrongPixelValue && supposedRaisingEdge<1500 && supposedRaisingEdge > supposedFallingEdge)
		{
			vaLog.PrintMsgWithID(Error_AtTraceConstructionID_156, uiTraceIndex, currentPosIndex, 
						supposedRaisingEdge, supposedFallingEdge);
			// we do not consider this extracted area => No detected position 
			p_raisingEdges[currentPosIndex]=iWrongPixelValue;
			p_fallingEdges[currentPosIndex]=iWrongPixelValue;
			setTraceState(vaTempCut);
			returnValue=-1;
		}*/

		if(bCheckCorruptedPixMap && supposedRaisingEdge!= iWrongPixelValue 
					&& copima.isCorrupted((small_index_t)supposedRaisingEdge))
		{
			p_raisingEdges[currentPosIndex]=iWrongPixelValue;
			count_corruptedPixels++;
		}
		else
		{
			if (pointIsInsideRaisingBorders(supposedRaisingEdge) || bWidthRaisingEdgeCorrection)
			{
				p_raisingEdges[currentPosIndex]=supposedRaisingEdge;
				setTraceState(vaContinuous);
				lastValidSampleRaisingIndex=currentPosIndex;
				bEdgeIsTempCut=false;
			}
			else
				p_raisingEdges[currentPosIndex]=iWrongPixelValue;
		}

		if(bCheckCorruptedPixMap && supposedFallingEdge!= iWrongPixelValue
					&& copima.isCorrupted((small_index_t)supposedFallingEdge))
		{
			p_fallingEdges[currentPosIndex]=iWrongPixelValue;
			count_corruptedPixels++;
		}
		else
		{
			if (pointIsInsideFallingBorders(supposedFallingEdge) || bWidthFallingEdgeCorrection)
			{
				p_fallingEdges[currentPosIndex]=supposedFallingEdge;
				setTraceState(vaContinuous);
				lastValidSampleFallingIndex=currentPosIndex;
				bEdgeIsTempCut=false;
			}
			else
				p_fallingEdges[currentPosIndex]=iWrongPixelValue;
		}

		if(bEdgeIsTempCut)
		{
			setTraceState(vaTempCut);
			returnValue=-1;
		}

		if(!vaParameters.is2ndPass())
			setCurrentBorders();
	}
	if(p_raisingEdges[currentPosIndex]==iWrongPixelValue)
		count_IWrong++;
	if(p_fallingEdges[currentPosIndex]==iWrongPixelValue)
		count_IWrong++;

	return returnValue;
}

/*********************************************
* useWidthToEraseBack:
* check back "timeOffset" pixels  to erase all 
* the ones where the trace has a too large width
********************************************/
void VA_trace::useWidthToEraseBack(edgePosition_t* p_edgesToCheck, edgePosition_t* p_otherEdges,
								   large_index_t currentIndex, edgePosition_t meanToReach)
{
	large_index_t minIndex=max((long)0, ((long)currentIndex)-iBackWidthOffset);
	if(currentIndex>0)
		currentIndex--;
	//BAPST fabs
	edgePosition_t epCurrentWidth=fabs(p_edgesToCheck[currentIndex]-p_otherEdges[currentIndex]);
	int nbSteps=0;
	edgePosition_t	minWidth=(meanToReach+epMeanWidth)/2-iWidthToleranceForBackTracking;
	edgePosition_t	maxWidth=(meanToReach+epMeanWidth)/2+iWidthToleranceForBackTracking;
	
	while (currentIndex>minIndex && (epCurrentWidth<minWidth || 
		epCurrentWidth>maxWidth))
	{
		// epMeanWidth;  //BAPST ???
		currentIndex--;
		nbSteps++;
		//BAPST fabs
		epCurrentWidth=fabs(p_edgesToCheck[currentIndex]-p_otherEdges[currentIndex]);
	}
	if(nbSteps<iBackWidthOffset)
	{	// area is small => we delete the edge points
		for (int i=0; i<=nbSteps; i++)
		{
			if(p_edgesToCheck[currentIndex+i]!=iWrongPixelValue)
			{	
				count_IWrong++;
				count_widthCorrection++;
				p_edgesToCheck[currentIndex+i]=iWrongPixelValue;
			}
		}
	}
	//	else: area is too big to be removed... do not modify
}
/*********************************************
* Trace construction
********************************************/

void VA_trace::setNoPointDetected()
{
	// no position => set default wrong pixel values
	p_raisingEdges[currentPosIndex]=iWrongPixelValue;
	p_fallingEdges[currentPosIndex]=iWrongPixelValue;
	count_IWrong++;
	count_IWrong++;
	setTraceState(vaTempCut);
	setBorders(iWrongPixelValue, iWrongPixelValue);
}
/*********************************************
* Border handling methods
* set the limit borders to keep only the edges 
* from a small region
*********************************************/
void VA_trace::setCurrentBorders()
{
	setBorders(p_raisingEdges[currentPosIndex], p_fallingEdges[currentPosIndex]);
}

bool VA_trace::pointIsInsideRaisingBorders(edgePosition_t pointToCheck)
{
	return pointToCheck>raisingBorder.start && pointToCheck<raisingBorder.stop;
}

bool VA_trace::pointIsInsideFallingBorders(edgePosition_t pointToCheck)
{
	return pointToCheck>fallingBorder.start && pointToCheck<fallingBorder.stop;
}

void VA_trace::setBorders(st_white_pixels range)
{
	setBorders(range.start,range.stop);
}

void VA_trace::setBorders(edgePosition_t _raisingEdge, edgePosition_t _fallingEdge)
{
	oldRangeWidth=vaParameters.getTraceMemRatio()*oldRangeWidth+
					(1-vaParameters.getTraceMemRatio())*(previousTracePos.stop-previousTracePos.start);

	if((previousTracePos.start<vaParameters.getImageBorderLimit())
		|| previousTracePos.stop>vaParameters.getPxlPerLine()-vaParameters.getImageBorderLimit())
	{
		// trace touches the ring border => trace not complete!
		setTraceState(vaIncomplete);
		return;
	}

	if(_raisingEdge!=iWrongPixelValue)
	{
		setRaisingBorder(_raisingEdge);
		addDisplacement(previousTracePos.start, _raisingEdge);
		previousTracePos.start=_raisingEdge;
		if(_fallingEdge!=iWrongPixelValue)
		{
			// no wrong pixel
			setFallingBorder(_fallingEdge);
			addDisplacement(previousTracePos.stop, _fallingEdge);
			previousTracePos.stop=_fallingEdge;
		}
		else
		{	// stop pixel is wrong => stop border based on start pixel
			if(pointIsInsideFallingBorders(_raisingEdge+oldRangeWidth))
			{
				setFallingBorder(_raisingEdge+oldRangeWidth);
				previousTracePos.stop=previousTracePos.start+oldRangeWidth;
			}
			else
			{
				// recenter in the middle of the border
				setFallingBorder((fallingBorder.start+fallingBorder.stop)*.5);
			}
		}
	}
	else
	{
		if(_fallingEdge!=iWrongPixelValue)
		{
			// start pixel is wrong = start border based on stop pixel
			setFallingBorder(_fallingEdge);
//			if(currentPosIndex-lastValidSampleFallingIndex>0)
				addDisplacement(previousTracePos.stop, _fallingEdge);
			previousTracePos.stop=_fallingEdge;
			if(pointIsInsideRaisingBorders(_fallingEdge-oldRangeWidth))
			{
				setRaisingBorder(_fallingEdge-oldRangeWidth);
				previousTracePos.start=previousTracePos.stop-oldRangeWidth;
			}
			else
			{
				// recenter in the middle of the border
				setRaisingBorder((raisingBorder.start+raisingBorder.stop)*.5);
			}
		}
		else
		{
			// if both edges are undefined => set vaTempCut => postprocessing needed
			setTraceState(vaTempCut);
		}
	}
}

/* 
defineBordersForTempCutTrace: Must be called as post-processing (to have the average values)
- using the other trace if it exists and is continuous,
- with the average of the other traces otherwise
*/
void VA_trace::defineBordersForTempCutTrace()
{
	pVATrace otherTrace=NULL;

	if(p_raisingEdges[currentPosIndex-1]!=iWrongPixelValue) {

	}

	if(p_fallingEdges[currentPosIndex-1]!=iWrongPixelValue) {

	}

	if(hasOtherTrace(&otherTrace))
	{
		if(otherTrace->getTraceState()==vaContinuous)
		{
			defineBordersWithDisplacement(otherTrace->getGrooveDisplacement());
			return;
		}
	}
	// if no other trace or if other trace is cut => use the mean of all traces
	defineBordersWithDisplacement(VA_trace::getMeanGrooveDisplacement());
}

void VA_trace::addDisplacement(edgePosition_t oldPos, edgePosition_t newPos)
{
	VA_trace::epTotalEdgesDisplacement+=newPos-oldPos;
	VA_trace::iTotalContinuousEdges++;
}

// PRE: traceState == vaContinuous
edgePosition_t VA_trace::getGrooveDisplacement()
{
	// previousTracePos correspond to the last position
	// => [currentPosIndex-2] correspond to the position before the last
	edgePosition_t displacement=0;
	int nbOfPoints=0;
	if(currentPosIndex<2)
		return 0;
	if(p_raisingEdges[currentPosIndex-2]!=iWrongPixelValue)
	{
		displacement=previousTracePos.start-p_raisingEdges[currentPosIndex-2];
		nbOfPoints++;
	}
	if(p_fallingEdges[currentPosIndex-2]!=iWrongPixelValue)
	{
		displacement+=previousTracePos.stop-p_fallingEdges[currentPosIndex-2];
		nbOfPoints++;
	}

	if (nbOfPoints==0)
		return VA_trace::getMeanGrooveDisplacement();	// not defined => use the global displacement
	else
		return displacement/nbOfPoints;
}

// PRE: previousTracePos n'a pas encore ete mis a jour pour currentPosIndex
void VA_trace::setRaisingBorder(edgePosition_t _raisingEdge)
{
	if(currentPosIndex-lastValidSampleRaisingIndex>1)
		epCurrentToleranceRaisingEdge=min(epToleranceMultiplicator*vaParameters.getDefaultBorderTol(), 
							epCurrentToleranceRaisingEdge+epToleranceIncrement);
	else
		epCurrentToleranceRaisingEdge=max(vaParameters.getDefaultBorderTol(), 
							(float)(epCurrentToleranceRaisingEdge-epToleranceIncrement));
							//BAPST type casting

	raisingBorder.start=vaParameters.getTraceMemRatio()*previousTracePos.start+
					(1-vaParameters.getTraceMemRatio())*_raisingEdge-epCurrentToleranceRaisingEdge;
	raisingBorder.stop=vaParameters.getTraceMemRatio()*previousTracePos.start+
					(1-vaParameters.getTraceMemRatio())*_raisingEdge+epCurrentToleranceRaisingEdge;
}

// PRE: previousTracePos n'a pas encore ete mis a jour pour currentPosIndex
void VA_trace::setFallingBorder(edgePosition_t _fallingEdge)
{
	if(currentPosIndex-lastValidSampleFallingIndex>1)//this->lastValidSampleFallingIndex<currentPosIndex-1)
		epCurrentToleranceFallingEdge=min(epToleranceMultiplicator*vaParameters.getDefaultBorderTol(), 
							epCurrentToleranceFallingEdge+epToleranceIncrement);
	else
		epCurrentToleranceFallingEdge=max(vaParameters.getDefaultBorderTol(), 
							(float)(epCurrentToleranceFallingEdge-epToleranceIncrement));
							//BAPST type casting

	fallingBorder.start=vaParameters.getTraceMemRatio()*previousTracePos.stop+
					(1-vaParameters.getTraceMemRatio())*_fallingEdge-epCurrentToleranceFallingEdge;
	fallingBorder.stop=vaParameters.getTraceMemRatio()*previousTracePos.stop+
					(1-vaParameters.getTraceMemRatio())*_fallingEdge+epCurrentToleranceFallingEdge;

}

// used for the overlapping correction
void VA_trace::setFallingBorderStop(edgePosition_t stopBorderFalling, bool correctPreviousPos)
{
	fallingBorder.stop=stopBorderFalling;
//	if(correctPreviousPos &&traceState!=vaContinuous && previousTracePos.stop>fallingBorder.stop 
	if(traceState!=vaContinuous && previousTracePos.stop>fallingBorder.stop 
		&& (currentPosIndex-lastValidSampleRaisingIndex)>3)
	{
		previousTracePos.stop=fallingBorder.stop-2;
		if(previousTracePos.stop<previousTracePos.start)
		{
			previousTracePos.start=previousTracePos.stop-2;
			raisingBorder.stop=previousTracePos.start;
			count_overlapping++;
		}
	}
}

void VA_trace::defineBordersWithDisplacement(edgePosition_t displacement)
{
	setRaisingBorder(previousTracePos.start+displacement);
	setFallingBorder(previousTracePos.stop+displacement);
	previousTracePos.start+=displacement;
	previousTracePos.stop+=displacement;
}

/*********************************************
* Post-processing checks 
* (once the bestFit is finished)
*********************************************/
/*
correctOverlappingBorders: check if borders do not overlap, and correct if necesary
*/
void VA_trace::correctOverlappingBorders()
{
	pVATrace neighborTrace=getOutterTrace();

	if(neighborTrace!=NULL && !isTraceCut(neighborTrace) 
		&& (raisingBorder.start==iWrongPixelValue || neighborTrace->getFallingBorder().stop == iWrongPixelValue))
		vaLog.PrintMsgWithID(Error_NonValidBordersID_157,
			uiTraceIndex, currentPosIndex, raisingBorder.start, raisingBorder.stop, 
			neighborTrace->getFallingBorder().start,
			neighborTrace->getFallingBorder().stop);

	if(neighborTrace!=NULL)
	{	
		if(raisingBorder.start<neighborTrace->getPreviousPos().stop && neighborTrace->traceState!=vaIncomplete)
		{
			raisingBorder.start=neighborTrace->getPreviousPos().stop+2;
			if(traceState!=vaContinuous && (currentPosIndex-lastValidSampleRaisingIndex)>3
					&& previousTracePos.start<raisingBorder.start)
			{
				previousTracePos.start=raisingBorder.start+2;
				if(previousTracePos.start>previousTracePos.stop)
				{
					previousTracePos.stop=previousTracePos.start+2;
					fallingBorder.start=previousTracePos.stop;
					count_overlapping++;
				}
			}
		}
		if(previousTracePos.start<neighborTrace->getFallingBorder().stop)
		{
			neighborTrace->setFallingBorderStop(previousTracePos.start-2, traceState!=vaIncomplete);
		}
	}

	//correct borders inside overlapping
	if(raisingBorder.stop>previousTracePos.stop)
	{
		raisingBorder.stop=previousTracePos.stop-1;
	}
	if(fallingBorder.start<previousTracePos.start)
	{
		fallingBorder.start=previousTracePos.start+1;
	}
	if(raisingBorder.stop<raisingBorder.start || fallingBorder.stop<fallingBorder.start)
	{
		if(raisingBorder.stop<raisingBorder.start)
		{
			raisingBorder.start=(raisingBorder.start+raisingBorder.stop)*0.5;
			raisingBorder.stop=raisingBorder.start;
		}
		else //fallingBorder.stop<fallingBorder.start
		{	
			fallingBorder.start=(fallingBorder.start+fallingBorder.stop)*0.5;
			fallingBorder.stop=fallingBorder.start;
		}
	}
	if(previousTracePos.stop<previousTracePos.start)
	{
		count_selfOverlappingBorder++;
		if(lastValidSampleRaisingIndex==lastValidSampleFallingIndex)
		{
			previousTracePos.start=(previousTracePos.stop+previousTracePos.start)/2;
			previousTracePos.stop=previousTracePos.start;
			raisingBorder.stop=previousTracePos.start;
			fallingBorder.start=previousTracePos.start;
		}
		else
		{
			if(lastValidSampleRaisingIndex>lastValidSampleFallingIndex)
			{
				previousTracePos.stop=previousTracePos.start+2;
				fallingBorder.start=previousTracePos.stop;
			}
			else
			{
				previousTracePos.start=previousTracePos.stop-2;
				raisingBorder.stop=previousTracePos.start;
			}
		}
	}
}

/*********************************************
* checkForCut: checks for vaTempCut traces and
* defines them as vaCut when necessary
* returns true if the trace is cut (so the trace
* can be removed from the validtracesList
*********************************************/

bool VA_trace::checkForCut()
{
	if(getTraceState()==vaTempCut) {
		if(!isTraceContinuous(getOutterTrace()) && (!isTraceContinuous(getInnerTrace())))
		{
			// trace is temp cut and both neighbors are cut or temp cut
			//	=> only short gaps allowed
			if((currentPosIndex - lastValidSampleRaisingIndex) > vaParameters.getCutLengthWhenAllIsCut() &&
				(currentPosIndex - lastValidSampleFallingIndex) > vaParameters.getCutLengthWhenAllIsCut())
			{
				if(vaParameters.getDiscMayBeCut())
				{
					lStopTime=lStartTime+this->currentPosIndex-vaParameters.getCutLengthWhenAllIsCut();
					setTraceState(vaCut);
					vaParameters.setDiscIsCut(true);
					return true;
				}
				else
					vaParameters.setErrorDiscShouldBeTreatedAsCut(true);
			}
		}
		else 
		{
		// trace is temp cut but at least one of the neighbors is not
		// => gap may be longer
			if((currentPosIndex - lastValidSampleRaisingIndex) > vaParameters.getCutLengthForSingleTraceCut() &&
				(currentPosIndex - lastValidSampleFallingIndex) > vaParameters.getCutLengthForSingleTraceCut())
			{
				if(vaParameters.getDiscMayBeCut())
				{
					lStopTime=lStartTime+this->currentPosIndex-vaParameters.getCutLengthForSingleTraceCut();
					setTraceState(vaCut);
					vaParameters.setDiscIsCut(true);
					return true;
				}
				else
					vaParameters.setErrorDiscShouldBeTreatedAsCut(true);
			}
		}
	}
	return false;
}

//lionel added for BDRS
void VA_trace::setFallingEdges(edgePosition_t* pFallingEdges){
	delete [] p_fallingEdges;
	p_fallingEdges = pFallingEdges;
		
}

void VA_trace::setRaisingEdges(edgePosition_t* pRaisingEdges){
	delete [] p_raisingEdges;
	p_raisingEdges = pRaisingEdges;
}

void VA_trace::setStartIndex(large_index_t idx){
	startIndex = idx;
}

void VA_trace::setTraceLength(large_index_t length){
	traceLength = length;
}

void VA_trace::setLastValidRaisingIndex(long idx){
    lastValidSampleRaisingIndex = idx;
}

void VA_trace::setLastValidFallingIndex(long idx){
    lastValidSampleFallingIndex = idx;
}



