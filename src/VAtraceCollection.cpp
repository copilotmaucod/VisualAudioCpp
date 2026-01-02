#include "VAtraceCollection.h"
#include "VATraceInOut.h"
#include "VAring.h"
#include <math.h> //BAPST
#include "va_last_h.h"  //BAPST
#include <stdio.h>

//static const int BDRS_MINTRACELENGTH=150;
//static const int BDRS_LEFT_MARGIN=100;
//static const int BDRS_RIGHT_MARGIN=1948;

/*********************************************
* VA_traceCollection class
*********************************************/

VA_traceCollection::VA_traceCollection()
{
	initRing();
	if(vaParameters.getDiscMayBeCut())
		pLostPointsCollection = new VA_LostPointsCollection(this);
}

VA_traceCollection::~VA_traceCollection()
{
}

void VA_traceCollection::initRing()
{
	VA_trace::setNextTraceIndexToStart(); //static nextTraceIndex = 1
	VA_trace::initStaticCounters();
	sNbOfValidTraces = 0;
	sNbOfUnvalidTraces = 0;
	VA_LostPointsCollection::nbOfLostPoints=0;
}

// initRing but keep the traces
void VA_traceCollection::initRingForSecondPass()
{
	VA_trace::initStaticCounters();
	VA_LostPointsCollection::nbOfLostPoints=0;
	tlIteratorType traceIterator=validTraceList.begin();

	while(traceIterator != validTraceList.end())
	{	
	//	(*traceIterator)->printInfo();	//	DEBUG!!!
		(*traceIterator)->initTraceForSecondPass();
		traceIterator++;
	}
}

void VA_traceCollection::closeRing()
{
	tlIteratorType traceIterator=validTraceList.begin();

	while(traceIterator != validTraceList.end())
	{
	//	(*traceIterator)->printInfo();	//DEBUG!!!!

		if((*traceIterator)->lastValidSampleRaisingIndex>(*traceIterator)->lastValidSampleFallingIndex)
			(*traceIterator)->lStopTime=(*traceIterator)->lastValidSampleRaisingIndex+(*traceIterator)->lStartTime;
		else
			(*traceIterator)->lStopTime=(*traceIterator)->lastValidSampleFallingIndex+(*traceIterator)->lStartTime;
		traceIterator++;
	}
}

void VA_traceCollection::closeCollection()
{
	deleteTraces();
}

/*********************************************
* Valid traces list iteration
*********************************************/

void VA_traceCollection::itrStart()
{
	externalTraceItr=validTraceList.begin();
}

// PRE: after call to itrStart
bool VA_traceCollection::itrHasMoreElement()
{
	return externalTraceItr!=validTraceList.end();
}

// PRE: after call to itrStart
pVATrace VA_traceCollection::itrGetNextTrace()
{
	return(*externalTraceItr++);
}

// lionel added for BDRS
void VA_traceCollection::itrRemoveElement()
{
	externalTraceItr = validTraceList.erase(--externalTraceItr);
}

/*********************************************
* Unvalid traces list iteration
*********************************************/

void VA_traceCollection::itrStart_UnvalidTracesList()
{
	externalTraceItr_UnvalidTracesList=invalidTraceList.begin();
}

// PRE: after call to itrStart
bool VA_traceCollection::itrHasMoreElement_UnvalidTracesList()
{
	return externalTraceItr_UnvalidTracesList!=invalidTraceList.end();
}

// PRE: after call to itrStart
pVATrace VA_traceCollection::itrGetNextTrace_UnvalidTracesList()
{
	return(*externalTraceItr_UnvalidTracesList++);
}
/*******************************************************************
* deleteTraces: delete the traces from both lists (validTracesList and 
* invalidTraceList).
*******************************************************************/
void VA_traceCollection::deleteTraces()
{
	vaLog.Print(vaDebug,"Min off-axis: %f\n", VA_trace::getMinOffAxis());
	vaLog.Print(vaDebug,"Max off-axis: %f\n", VA_trace::getMaxOffAxis());
	vaLog.Print(vaDebug,"End off-axis: %f\n", VA_trace::getOffAxis());
	while(!validTraceList.empty())
	{
		delete (validTraceList.back());
		validTraceList.pop_back();
	}
	while(!invalidTraceList.empty())
	{
		delete (invalidTraceList.back());
		invalidTraceList.pop_back();
	}
}

/*******************************************************************
* saveTraces: save the traces from both lists (validTracesList and 
* invalidTraceList) using the VATraceInOut tool.
* Incomplete traces are not saved.
*******************************************************************/
int VA_traceCollection::saveTraces(VA_traceInOut traceSaver)
{
	int counter=0;
	tlIteratorType traceIterator=validTraceList.begin();
	// first update the number of trace in the description file traces.txt
	while(traceIterator != validTraceList.end())
	{
		traceSaver.saveTrace(*traceIterator);
		traceIterator++;
		counter++;
		traceSaver.updateNumberOfTraces(counter);
	}

	traceIterator=invalidTraceList.begin();
	while(traceIterator != invalidTraceList.end())
	{
		// save the cut traces, don't save the incomplete traces
		if((*traceIterator)->getTraceState()!=vaIncomplete)
		{	
			traceSaver.saveTrace(*traceIterator);
			counter++;
			traceSaver.updateNumberOfTraces(counter);
		}
		else
			printf("Trace %s is incomplete, not saved...\n", (*traceIterator)->getStringTraceIndex()); fflush(stdout);
		traceIterator++;
	}
	return counter;
}

bool VA_traceCollection::loadTraces()
{
	return true;	// missing implementation!!!
}

/*******************************************************************
* statistics access: collect stats from the valid traces
*******************************************************************/
long VA_traceCollection::getNbOfWrong()
{
	long counter=0;
	tlIteratorType traceIterator=validTraceList.begin();
	while(traceIterator != validTraceList.end())
	{
		counter+=(*traceIterator)->getNbOfWrong();
		traceIterator++;
	}
	return counter;
}

long VA_traceCollection::getNbOfAmbiguous()
{
	long counter=0;
	tlIteratorType traceIterator=validTraceList.begin();
	while(traceIterator != validTraceList.end())
	{
		counter+=(*traceIterator)->getNbOfAmbiguous();
		traceIterator++;
	}
	return counter;
}

long VA_traceCollection::getNbOfOverlapping()
{
	long counter=0;
	tlIteratorType traceIterator=validTraceList.begin();
	while(traceIterator != validTraceList.end())
	{
		counter+=(*traceIterator)->getNbOfOverlapping();
		traceIterator++;
	}
	return counter;
}

long VA_traceCollection::getNbOfSelfOverlappingBorder()
{
	long counter=0;
	tlIteratorType traceIterator=validTraceList.begin();
	while(traceIterator != validTraceList.end())
	{
		counter+=(*traceIterator)->getNbOfSelfOverlappingBorder();
		traceIterator++;
	}
	return counter;
}

long VA_traceCollection::getNbOfCorruptedPixels()
{
	long counter=0;
	tlIteratorType traceIterator=validTraceList.begin();
	while(traceIterator != validTraceList.end())
	{
		counter+=(*traceIterator)->getNbOfCorruptedPixels();
		traceIterator++;
	}
	return counter;
}

long VA_traceCollection::getNbOfWidthCorrection()
{
	long counter=0;
	tlIteratorType traceIterator=validTraceList.begin();
	while(traceIterator != validTraceList.end())
	{
		counter+=(*traceIterator)->getNbOfWidthCorrection();
		traceIterator++;
	}
	return counter;
}

/*******************************************************************
* removeUnusableTraces has to be called as post-processing 
* used to remove single and incomplete traces
* removeIfSingleTrace: to remove the first and last trace if singles
* removeShortCutTraces: remove the empty cut traces or too short cut traces
*******************************************************************/
void VA_traceCollection::removeUnusableTraces()
{
	// one pass is enough to remove incomplete traces
	// the "cut" traces have already been removed
	tlIteratorType traceIterator=validTraceList.begin();
	while(traceIterator != validTraceList.end())
	{
		if(!(*traceIterator)->traceIsComplete() ||
			(*traceIterator)->getNumberOfSamples()==0)
		{
			(*traceIterator)->setTraceState(vaIncomplete);
			traceIterator=unvalidateTrace(traceIterator);
		}
		else
			traceIterator++;
	}

	if(!vaParameters.isStartRing() && sNbOfValidTraces>0)
		checkJointBetweenRings();
	
	if(!vaParameters.hasOneTracePerGroove())
	{
		if(!validTraceList.empty())
			removeIfSingleTrace(--validTraceList.end());
		if(!validTraceList.empty())
			removeIfSingleTrace(validTraceList.begin());
		// to remove one trace in case of an an odd number of traces
		// this case should not happend... 
		if(!vaParameters.hasOneTracePerGroove() && getNumberOfUsableTraces()%2>0)
		{
			vaLog.PrintMsgWithID(Warning_OddNumberOfTracesID_9, getNumberOfUsableTraces());
			tlIteratorType traceIt=--validTraceList.end();
			pVATrace currentTrace=*(traceIt);
			currentTrace->setTraceState(vaIncomplete);
			unvalidateTrace(traceIt);
		}
	}
}

void VA_traceCollection::removeIfSingleTrace(tlIteratorType traceIt)
{
	pVATrace otherTrace=NULL;
	pVATrace currentTrace=*(traceIt);
	if(currentTrace->hasOtherTrace(&otherTrace))
		if(otherTrace->traceIsComplete())
			return;

// if otherTrace incomplete or cut, or no otherTrace
	currentTrace->setTraceState(vaIncomplete);
	unvalidateTrace(traceIt);
}

void VA_traceCollection::removeShortCutTraces()
{
	tlIteratorType traceIterator=invalidTraceList.begin();
	while(traceIterator != invalidTraceList.end())
	{
		if((*traceIterator)->getNumberOfSamples()<vaParameters.getMinCutTraceLength())
		{
	//		pVATrace currentTrace=*(traceIterator);	//DEBUG!!!
			(*traceIterator)->setTraceState(vaIncomplete);
	//		traceIterator=invalidTraceList.erase(traceIterator);
	//		sNbOfUnvalidTraces--;
		}
		traceIterator++;
	}
}

/*******************************************************************
* checkJointBetweenRings checks the joints between the last groove of
* the previous ring and the first groove of the current ring
*******************************************************************/
void VA_traceCollection::checkJointBetweenRings()
{
	int iStart=0, iStop=0, iInitIndex=0, iIndexIncrement=1;
	unsigned int currentTraceIndex, deleteUntilID;
	tlIteratorType traceIterator = validTraceList.begin();
	tlIteratorType IteratorEnd = validTraceList.end();
	edgePosition_t distanceToLastRing=4*vaParameters.getPxlPerLine();
	edgePosition_t previousDistanceToLastRing=distanceToLastRing+1;

	if(vaParameters.readFromInnerToOuter())
	{
		iInitIndex=vaParameters.getLinesPerRing()-1;
		iIndexIncrement=-1;
	}
	deleteUntilID=(*traceIterator)->getTraceIndex();
	while(traceIterator != IteratorEnd && distanceToLastRing<previousDistanceToLastRing)
	{	// loop on traces to check the distance to the last trace of last ring
		iStart=iInitIndex;
		iStop=iInitIndex;
		previousDistanceToLastRing=distanceToLastRing;
		currentTraceIndex=(*traceIterator)->getTraceIndex();

		while((*traceIterator)->getRaisingEdges()[iStart]==iWrongPixelValue)
			iStart+=iIndexIncrement;
		while((*traceIterator)->getFallingEdges()[iStop]==iWrongPixelValue)
			iStop+=iIndexIncrement;

		if(vaParameters.hasOneTracePerGroove())
		{
			distanceToLastRing=fabs(VA_ring::getLastRingValue(topExternEdge)-
				(*traceIterator)->getRaisingEdges()[iStart])+
				fabs(VA_ring::getLastRingValue(topInternEdge)-
				(*traceIterator)->getFallingEdges()[iStop]);
			traceIterator++;
		}
		else
		{			
			distanceToLastRing=fabs(VA_ring::getLastRingValue(topExternEdge)-
				(*traceIterator)->getRaisingEdges()[iStart])+
				fabs(VA_ring::getLastRingValue(bottomExternEdge)-
				(*traceIterator)->getFallingEdges()[iStop]);

			traceIterator++;

			if(traceIterator != IteratorEnd)
			{
				iStart=iInitIndex;
				iStop=iInitIndex;
				while((*traceIterator)->getRaisingEdges()[iStart]==iWrongPixelValue)
					iStart+=iIndexIncrement;
				while((*traceIterator)->getFallingEdges()[iStop]==iWrongPixelValue)
					iStop+=iIndexIncrement;

				distanceToLastRing+=fabs(VA_ring::getLastRingValue(bottomInternEdge)-
					(*traceIterator)->getRaisingEdges()[iStart])+
					fabs(VA_ring::getLastRingValue(topInternEdge)-
					(*traceIterator)->getFallingEdges()[iStop]);
			}
		}
		
		if(distanceToLastRing<previousDistanceToLastRing)
			deleteUntilID=currentTraceIndex;
	}

	vaLog.Print(vaInfo, "Distance between rings %i and %i: %f\n", 
		vaParameters.getRingNumber()-1, vaParameters.getRingNumber(), previousDistanceToLastRing);
	vaLog.Print(vaDebug, "Estimated position for first groove: (%f, %f)\n", 
					VA_ring::getLastRingValue(topExternEdge), VA_ring::getLastRingValue(topInternEdge));

	traceIterator=validTraceList.begin();
	while(traceIterator != IteratorEnd && (*traceIterator)->getTraceIndex()!=deleteUntilID)
	{
		vaLog.Print(vaInfo, "Ring overlapping: removing trace %i: ", (*traceIterator)->getTraceIndex());
		(*traceIterator)->setTraceState(vaIncomplete);
		traceIterator=unvalidateTrace(traceIterator);
	}
}

/*********************************
* trace building methods
***********************************************************
* initTraces: creates new traces with the existing points
************************************************************/
void VA_traceCollection::initTraces(st_line_info* ranges, large_index_t current_line)
{
	sNbOfValidTraces=0;
	pVATrace lastTrace=NULL, currentTrace; //BAPST =NULL
	int i=0;
	int iMinGrooveSpacing=vaParameters.getMinimumGrooveSpacing();
	tlIteratorType traceIterator;
	
	// check for minimal groove spacing (between trace[i].start and trace[1+1].start)
	if(iMinGrooveSpacing>0 && ranges->nb_white_pixels>1)
	{
		// check the other traces
		while(i<ranges->nb_white_pixels-1)
		{
			if(ranges->p_white_pixels[i+1].start - ranges->p_white_pixels[i].start < iMinGrooveSpacing ||
				ranges->p_white_pixels[i+1].stop - ranges->p_white_pixels[i].stop < iMinGrooveSpacing)
			{  
				//groove spacing is smaller than minimum
				if(i+2<ranges->nb_white_pixels)
				{
					if (ranges->p_white_pixels[i+2].start+ranges->p_white_pixels[i+2].stop 
							- ranges->p_white_pixels[i+1].start - ranges->p_white_pixels[i+1].stop
						> ranges->p_white_pixels[i+1].start + ranges->p_white_pixels[i+1].stop
							- ranges->p_white_pixels[i].start - ranges->p_white_pixels[i].stop)
					{
						//merge traces i and i+1 because they belong to the same groove
						ranges->p_white_pixels[i].stop=ranges->p_white_pixels[i+1].stop;
						removeRangeAt(ranges, i+1);
					}
					else
					{	
						if(i==0)
								removeRangeAt(ranges, i);
						else
						{
							//merge traces i+1 and i+2 because they belong to the same groove
							ranges->p_white_pixels[i+1].stop=ranges->p_white_pixels[i+2].stop;
							removeRangeAt(ranges, i+2);
						}
					}
				}
				else
				{
						//merge  traces i and i+1
						ranges->p_white_pixels[i].stop=ranges->p_white_pixels[i+1].stop;
						removeRangeAt(ranges, i+1);
				}
			}
			i++;
		}
		if(vaParameters.getPxlPerLine()-vaParameters.getImageBorderLimit()
			-ranges->p_white_pixels[ranges->nb_white_pixels-1].start<iMinGrooveSpacing)
				ranges->nb_white_pixels--;	// decrement the number of traces
	}
	// link traces and insert them into the valid trace collection	
	for(i=0; i<ranges->nb_white_pixels;i++)
	{
		if((ranges->p_white_pixels[i].start>vaParameters.getImageBorderLimit())&& ranges->p_white_pixels[i].stop<vaParameters.getPxlPerLine()-vaParameters.getImageBorderLimit()){
			
			validTraceList.push_back(new VA_trace(ranges->p_white_pixels[i], current_line));
			sNbOfValidTraces++;
			if (sNbOfValidTraces>1)// && sNbOfValidTraces<ranges->nb_white_pixels)
			{
				// trace linkage
				currentTrace=(validTraceList.back());
				currentTrace->setOutterTrace(lastTrace);
				lastTrace->setInnerTrace(currentTrace);
				lastTrace=currentTrace;
			}
			else
				lastTrace=(validTraceList.back());
		}
	}
	
	//si forcé a 2 traces
	if(!vaParameters.hasOneTracePerGroove() && !vaParameters.automaticallyDetectNbOfTraces()){
		if(!vaParameters.getDiscIsShrunk())
			LinkageOf2TracesGroove();
	}
	
	traceIterator = validTraceList.begin();
	while(traceIterator != validTraceList.end())
	{
		(*traceIterator)->correctOverlappingBorders();
		traceIterator++;
	}
}

/**************************************************
* removeRangeAt removes the range at index by shifting 
* all the other ranges and decrementing the nb of ranges
***************************************************/
void VA_traceCollection::removeRangeAt(st_line_info* ranges, int index)
{
	for(int j=index; j<ranges->nb_white_pixels-1;j++)
		ranges->p_white_pixels[j]=ranges->p_white_pixels[j+1]; // shift traces
	ranges->nb_white_pixels--;	// decrement the number of traces
}

/**************************************************
* checking for traces begining randomly in the ring
* PRE: validTraceList is not empty
***************************************************/

bool VA_traceCollection::checkForNewTrace(VA_maybeTrace* lostPointsTrace, large_index_t current_line)
{
	pVATrace currentTrace;
	pVATrace newTrace;
	int traceNo;
	traceListType::iterator	traceIterator=validTraceList.begin();
	traceListType::iterator	oldIterator=(traceListType::iterator)NULL;
	
	currentTrace=(*traceIterator);
	traceNo=-1;
	while(traceNo==-1 && traceIterator != validTraceList.end() 
			&& currentTrace->getRaisingBorder().start<lostPointsTrace->previousPoint.start)
	{
		if(currentTrace->pointIsInsideRaisingBorders(lostPointsTrace->previousPoint.start) || 
			currentTrace->pointIsInsideFallingBorders(lostPointsTrace->previousPoint.stop))
			traceNo=currentTrace->getTraceIndex();
		else
		{	
			oldIterator=traceIterator;
			traceIterator++;
		}
		currentTrace=(*traceIterator);
	}
	if (traceNo==-1)
	{
		// create new trace only if this is not due to off-axis
		if(lostPointsTrace->previousPoint.start>VA_ring::minRelativeIndex()
					+vaParameters.getImageBorderLimit() &&
			lostPointsTrace->previousPoint.stop<VA_ring::maxRelativeIndex()
					-vaParameters.getImageBorderLimit())
		{
			newTrace=new VA_trace(lostPointsTrace->previousPoint, current_line);
			insertNewTraceIntoList(newTrace, oldIterator, traceIterator);
			traceIterator=validTraceList.begin();
			return true;
		}
	}		
	return false;
}

/**************************************************
* Insert a new trace in the validTraceList and
* re-link the traces accordingly
***************************************************/
void VA_traceCollection::insertNewTraceIntoList(pVATrace newTrace, 
									traceListType::iterator	traceIteratorBefore,
									traceListType::iterator	traceIteratorafter)
{
	pVATrace lastTrace, nextTrace;
	
	// insert into list
	validTraceList.insert(traceIteratorafter, newTrace);
	sNbOfValidTraces++;

	// setlinkage
	nextTrace=(*traceIteratorafter);
	if(traceIteratorBefore!= (traceListType::iterator)NULL)
	{
		lastTrace=(*traceIteratorBefore);
		newTrace->setOutterTrace(lastTrace);
		lastTrace->setInnerTrace(newTrace);
	}
	if(traceIteratorafter!=validTraceList.end())
	{
		newTrace->setInnerTrace(nextTrace);
		nextTrace->setOutterTrace(newTrace);
	}
}

/*************************************************************
* function LinkageOf2TracesGroove()
* Defines which trace is inner or outter
* Check the linkage validity when these links are already defined
* Linkage is based on the previoustracePos values
**************************************************************/

void VA_traceCollection::LinkageOf2TracesGroove()
{	
	// the space between 2 tracks is larger than normal intergroove
	// it doesn't matter as the intergroove is already larger than 
	// the groove width
	edgePosition_t	sumLeft=0;	//	Sum of the black traces on the left of the odd traces
	edgePosition_t	sumRight=0;	//	Sum of the black traces on the right of the odd traces
	edgePosition_t	valLeft, valRight;
	pVATrace		currentTrace=NULL;
	double			sumOfSquaresSumLeft=0;
	double			sumOfSquaresSumRight=0;
	int				iNbOfValues=0;
	float			fInverseNbOfValues;	// inverse of iNbOfValues
	double			grooveBottomWidth, grooveBottomMean, interGrooveMean, grooveBottomStd, interGrooveStd;

	//tlIteratorType 
	traceListType::iterator	traceIterator=validTraceList.begin();
	if(traceIterator!= validTraceList.end())
		traceIterator++;	// not to work with the first trace
	else
	{
		if(sNbOfValidTraces>0)
			vaLog.PrintMsgWithID(Warning_NotEnoughTraceInfoID_10);
		return;
	}
	currentTrace=(*traceIterator);
	while(traceIterator != validTraceList.end() && currentTrace->getInnerTrace()!=NULL && currentTrace->getOutterTrace()!=NULL)
	{
		valLeft=currentTrace->previousTracePos.start - currentTrace->getOutterTrace()->previousTracePos.stop;
		valRight=currentTrace->getInnerTrace()->previousTracePos.start - currentTrace->previousTracePos.stop;
//		valLeft=currentTrace->previousTracePos.start - currentTrace->getOutterTrace()->previousTracePos.start;
//		valRight=currentTrace->getInnerTrace()->previousTracePos.start - currentTrace->previousTracePos.start;
		// vaLog.Print(vaDebug,"object widths: %f   %f\n",valLeft, valRight);	// DEBUG!!!
		
		sumLeft += valLeft;
		sumRight += valRight;
		// avance de 2 iterations
		traceIterator++;
		if (traceIterator != validTraceList.end() )
			traceIterator++;
		currentTrace=(*traceIterator);

		// stats
		iNbOfValues++;
		sumOfSquaresSumLeft+=valLeft*valLeft;
		sumOfSquaresSumRight+=valRight*valRight;
	}
	traceIterator=validTraceList.begin();
	traceIterator++;                      //pointe sur la 2eme trace

	fInverseNbOfValues=1.0/iNbOfValues;
	sumOfSquaresSumLeft*=fInverseNbOfValues;
	sumOfSquaresSumRight*=fInverseNbOfValues;

	if(sumRight<sumLeft) //current trace would be outter
	{
		traceIterator++;                 //pointe sur la 3eme trace
		grooveBottomMean=sumRight*fInverseNbOfValues;
		interGrooveMean=sumLeft*fInverseNbOfValues;
		grooveBottomStd=sqrt(sumOfSquaresSumRight-grooveBottomMean*grooveBottomMean);
		interGrooveStd=sqrt(sumOfSquaresSumLeft-interGrooveMean*interGrooveMean);
	}
	else                 //current trace would be inner
	{
		grooveBottomMean=sumLeft/iNbOfValues;
		interGrooveMean=sumRight/iNbOfValues;
		grooveBottomStd=sqrt(sumOfSquaresSumLeft-grooveBottomMean*grooveBottomMean);
		interGrooveStd=sqrt(sumOfSquaresSumRight-interGrooveMean*interGrooveMean);
	}
		
	currentTrace=(*traceIterator);      //2eme trace si inner, 3eme trace si outter
	while(traceIterator != validTraceList.end())
	{// check for groove width
		grooveBottomWidth=currentTrace->previousTracePos.start - currentTrace->getOutterTrace()->previousTracePos.stop;
		if(fabs(grooveBottomWidth-grooveBottomMean)>0.3*grooveBottomMean)
		{
			vaLog.PrintMsgWithID(Warning_AbnormalGrooveBottomWidthID_11,
					grooveBottomWidth, currentTrace->currentPosIndex,
					currentTrace->getOutterTrace()->getTraceIndex(),
					currentTrace->getOutterTrace()->previousTracePos.start, 
					currentTrace->getOutterTrace()->previousTracePos.stop,
					currentTrace->getTraceIndex(), 
					currentTrace->previousTracePos.start,
					currentTrace->previousTracePos.stop);
			vaLog.Print(vaDebug,"Groove bottom mean: %e , std: %e,   Intergroove mean: %e , std: %e\n", 
				grooveBottomMean, grooveBottomStd, interGrooveMean, interGrooveStd);	// DEBUG!!!
		}

		if(currentTrace->getLinkedTrace()==vaUndetermined && 
			currentTrace->getOutterTrace()->getLinkedTrace()==vaUndetermined)
		{	// define the linkage
			currentTrace->setLinkedTrace(vaOutter);
			currentTrace->getOutterTrace()->setLinkedTrace(vaInner);

			vaLog.Print(vaDebug,"Linking left trace %i ( %f/%f ) with right trace %i ( %f/%f )\n", currentTrace->getOutterTrace()->getTraceIndex(), 
				(currentTrace->getOutterTrace()->getRaisingBorder().start+currentTrace->getOutterTrace()->getRaisingBorder().stop)/2,
				(currentTrace->getOutterTrace()->getFallingBorder().start+currentTrace->getOutterTrace()->getFallingBorder().stop)/2,
				currentTrace->getTraceIndex(), 
				(currentTrace->getRaisingBorder().start+currentTrace->getRaisingBorder().stop)/2,
				(currentTrace->getFallingBorder().start+currentTrace->getFallingBorder().stop)/2);	// DEBUG!!		
		}
		else
		{	//	check the linkage
			if(currentTrace->getLinkedTrace()!=vaOutter && 
			currentTrace->getOutterTrace()->getLinkedTrace()!=vaInner)
			{
				vaLog.PrintMsgWithID(Error_Bad78RPMInnerOutterLinkageID_158,
					currentTrace->getOutterTrace()->getTraceIndex(), currentTrace->getTraceIndex());
				vaLog.Print(vaDebug,"Groove bottom mean: %e , std: %e,   Intergroove mean: %e , std: %e\n", 
					grooveBottomMean, grooveBottomStd, interGrooveMean, interGrooveStd);	// DEBUG!!!
			}
		}
		traceIterator++;
		if (traceIterator != validTraceList.end())
			traceIterator++;
		currentTrace=(*traceIterator);
	}
}

/*************************************************************
* function LinkageOf2TracesGroove_UseWholeFile()
* Defines which trace is inner or outter
* Linkage is based on the variability of the distance between traces
* this is made as a post-treatement on the complete traces
**************************************************************/

void VA_traceCollection::LinkageOf2TracesGroove_UseWholeFile()
{
	edgePosition_t	sumLeft=0;	//	Sum of the black traces on the left of the odd traces
	edgePosition_t	sumRight=0;	//	Sum of the black traces on the right of the odd traces
	edgePosition_t	valLeft, valRight;
	pVATrace		currentTrace=NULL;
	double			sumOfSquaresSumLeft=0;
	double			sumOfSquaresSumRight=0;
	int				iNbOfValues=0;
	float			fInverseNbOfValues;	// inverse of iNbOfValues
	double			leftMean, rightMean, leftStd, rightStd;
	long			lTimeIndex;
	int				index;
	long			nbOfSamplesIncrement;
	int				maxMeasuredLines=10;
	
	//tlIteratorType 
	traceListType::iterator	traceIterator=validTraceList.begin();
	if(traceIterator!= validTraceList.end())
		traceIterator++;	// not to work with the first trace
	else
	{
		if(sNbOfValidTraces>0)
			vaLog.PrintMsgWithID(Warning_NotEnoughTraceInfoID_10);
		return;
	}

	nbOfSamplesIncrement=(long)(vaParameters.getLinesPerRing()/(maxMeasuredLines*1.3));
	for(index=1; index<maxMeasuredLines; index++)	// nb of lines to work on 
	{
		lTimeIndex=index*nbOfSamplesIncrement;
		traceIterator=validTraceList.begin();
		if (traceIterator != validTraceList.end() )
			traceIterator++;
		currentTrace=(*traceIterator);
		
		//while not the last and there are a Trace before and one after
		while(traceIterator != validTraceList.end() && currentTrace->getInnerTrace()!=NULL && currentTrace->getOutterTrace()!=NULL)
		{
			valLeft=distanceBetweenTraces(currentTrace->getOutterTrace(), currentTrace, lTimeIndex);
			valRight=distanceBetweenTraces(currentTrace, currentTrace->getInnerTrace(), lTimeIndex);
			
			sumLeft += valLeft;
			sumRight += valRight;

			// avance de 2 iterations
			traceIterator++;
			if (traceIterator != validTraceList.end() )
				traceIterator++;
			currentTrace=(*traceIterator);

			// stats
			iNbOfValues++;
			sumOfSquaresSumLeft+=valLeft*valLeft;
			sumOfSquaresSumRight+=valRight*valRight;
		}
	}

	traceIterator=validTraceList.begin();
	traceIterator++;

	fInverseNbOfValues=1.0/iNbOfValues;
	sumOfSquaresSumLeft*=fInverseNbOfValues;
	sumOfSquaresSumRight*=fInverseNbOfValues;

	leftMean=sumLeft/iNbOfValues;
	rightMean=sumRight/iNbOfValues;
	leftStd=sqrt(sumOfSquaresSumLeft-leftMean*leftMean);
	rightStd=sqrt(sumOfSquaresSumRight-rightMean*rightMean);

	if(rightStd<leftStd)
	{
		traceIterator++;
	}

	currentTrace=(*traceIterator);
	while(traceIterator != validTraceList.end())
	{
		if(currentTrace->getLinkedTrace()==vaUndetermined && 
			currentTrace->getOutterTrace()->getLinkedTrace()==vaUndetermined)
		{	// define the linkage
			currentTrace->setLinkedTrace(vaOutter);
			currentTrace->getOutterTrace()->setLinkedTrace(vaInner);

			vaLog.Print(vaDebug,"Linking left trace %i ( %f/%f ) with right trace %i ( %f/%f )\n", currentTrace->getOutterTrace()->getTraceIndex(), 
				(currentTrace->getOutterTrace()->getRaisingBorder().start+currentTrace->getOutterTrace()->getRaisingBorder().stop)/2,
				(currentTrace->getOutterTrace()->getFallingBorder().start+currentTrace->getOutterTrace()->getFallingBorder().stop)/2,
				currentTrace->getTraceIndex(), 
				(currentTrace->getRaisingBorder().start+currentTrace->getRaisingBorder().stop)/2,
				(currentTrace->getFallingBorder().start+currentTrace->getFallingBorder().stop)/2);	// DEBUG!!		
		}
		traceIterator++;
		if (traceIterator != validTraceList.end())
			traceIterator++;
		currentTrace=(*traceIterator);
	}
}

/*********************************
* distanceBetweenTraces:
* Computes the distance between two 
* traces at the same timestamp
**********************************/
edgePosition_t VA_traceCollection::distanceBetweenTraces(pVATrace trace1, pVATrace trace2, long startTimeStamp)
{
	long iStart=startTimeStamp;
	long maxSamples=trace1->getNumberOfSamples();

	// to avoid comparison with a "iWrongPixelValue" pixel
	while((trace2->getRaisingEdges()[iStart]==iWrongPixelValue ||
			trace1->getFallingEdges()[iStart]==iWrongPixelValue) &&
			iStart<maxSamples)
		iStart++;

	if(iStart>=maxSamples)
		return 0;

	return (fabs(trace2->getRaisingEdges()[iStart]-trace1->getFallingEdges()[iStart]));
}

/*************************************************************
* distribue les frontieres detectees aux traces auxquelles elles correspondent le mieux
* conserve les points non-repartis (lost points) et determine si 
* il faut commencer une nouvelle trace avec ceci
* I: supposedPositions: les frontieres detectees lors de l'acquisition courante
**************************************************************/
void VA_traceCollection::dispatchTraces(st_line_info* supposedPositions)
{
	short fromPos=0,toPos=0, i, retValue;
	pVATrace currentTrace; tlIteratorType traceIterator;
	VA_trace::initDispatching();
	bool* isUsed=new bool[supposedPositions->nb_white_pixels];
	for (i=0; i<supposedPositions->nb_white_pixels; i++)
		isUsed[i]=false;
	for (traceIterator = validTraceList.begin(); traceIterator != validTraceList.end(); ++traceIterator)
	{
		currentTrace=(*traceIterator);
        while(fromPos+1<supposedPositions->nb_white_pixels &&
        supposedPositions->p_white_pixels[fromPos].stop<currentTrace->getRaisingBorder().start)
        {
            fromPos++;
            toPos=fromPos;
        }
        while(toPos+1<supposedPositions->nb_white_pixels && 
              supposedPositions->p_white_pixels[toPos+1].stop<currentTrace->getFallingBorder().stop)
            toPos++;
        retValue=currentTrace->bestFit(&supposedPositions->p_white_pixels[fromPos], 
                                       toPos-fromPos+1);
        if(retValue>=0)
        {
            // A revoir: on doit considerer les points car il peut y avoir 
            // plusieurs couples de valeurs prises en compte par bestFit
            isUsed[fromPos+retValue]=true;
            if(fromPos+1<supposedPositions->nb_white_pixels)
            {
                fromPos++;
                toPos=fromPos;
            }
        }
    }
	if(vaParameters.getDiscMayBeCut())
		pLostPointsCollection->checkPoints(supposedPositions, isUsed);
	delete[] isUsed;
}

/*************************************************************
* setNoPointDetected put a iWrongPixelValue for all traces
* at the current time
**************************************************************/
void VA_traceCollection::setNoPointDetected()
{
	VA_trace::initDispatching();
	for (tlIteratorType traceIterator = validTraceList.begin(); traceIterator != validTraceList.end(); ++traceIterator)
	{
		(*traceIterator)->setNoPointDetected();
	}
}
/*************************************************************
* unvalidateTrace sort la trace de la liste des traces valide
* insère la trace dans la liste des traces invalides
* I: supposedPositions: les frontieres detectees lors de l'acquisition courante
**************************************************************/
tlIteratorType VA_traceCollection::unvalidateTrace(tlIteratorType traceIt)
{
	//lionel added for compatibility with BDRS
	if(vaParameters.getDiscIsShrunk())
		return ++traceIt;
		
	pVATrace unvalidTrace=*traceIt;
	invalidTraceList.push_back(unvalidTrace);
	sNbOfUnvalidTraces++;
	sNbOfValidTraces--;
	return validTraceList.erase(traceIt);
}

/*************************************************************
* tracesPostProcessing:
* 1) calcul les borders si la trace est tempCut avec la 
*    moyenne des borders des autres traces
* 2) corrige les border qui se recoupent
* 3) invalide les traces coupees depuis trop longtemps
* 4) incremente le currentPos
**************************************************************/
void VA_traceCollection::tracesPostProcessing(large_index_t current_line)
{
	tlIteratorType traceIterator = validTraceList.begin();
	while(traceIterator != validTraceList.end())
	{
		//VA_trace* currentTrace=(*traceIterator);	//	DEBUG!!!
		(*traceIterator)->incrementCurrentpos();

		if(vaParameters.is2ndPass() && current_line<vaParameters.getLinesPerRing())
			(*traceIterator)->setCurrentBorders();	

		if((*traceIterator)->getTraceState()==vaTempCut)
			(*traceIterator)->defineBordersForTempCutTrace();

		(*traceIterator)->correctOverlappingBorders();

		if((*traceIterator)->checkForCut() || (*traceIterator)->getTraceState()==vaIncomplete)
		{
			traceIterator=unvalidateTrace(traceIterator);
		}
		else
			traceIterator++;
	}
	if(vaParameters.getDiscMayBeCut())
		pLostPointsCollection->postProcessing(current_line);
}

