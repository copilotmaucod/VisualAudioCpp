/*****************************************************************
 VALostPointsCollection.cpp

 Author Sylvain Stotzer
 created: 29.05.05 Fribourg

 Functions: encapsulate the collection of all points which
 couldn't be put into an existing trace
*****************************************************************/

#include "VALostPointsCollection.h"
#include "vaRing.h"
#include "va_last_h.h"  //BAPST

// static members initialisation
long VA_LostPointsCollection::nbOfLostPoints=0;

/*********************************************
* VA_LostPointsCollection class
*********************************************/

VA_maybeTrace::VA_maybeTrace(short _maxLength, 
							 int _increment, 
							 int _decrement,
							 float _traceThreshold,
							 st_white_pixels lostPoint)
{
	sMaxLength=_maxLength;
	iIncrement=_increment;
	iDecrement=_decrement;
	iTraceThreshold= (int)(_traceThreshold);

	p_raisingEdges= new edgePosition_t[sMaxLength];
	p_fallingEdges= new edgePosition_t[sMaxLength];
	sStartIndex=0;
	sCurrentIndex=0;
	iValidityIndice=0;
	addPoint(lostPoint);
}

VA_maybeTrace::~VA_maybeTrace()
{
	delete[] p_raisingEdges;
	delete[] p_fallingEdges;
}

void VA_maybeTrace::addPoint(st_white_pixels lostPoint)
{
	p_raisingEdges[sCurrentIndex]=lostPoint.start;
	p_fallingEdges[sCurrentIndex]=lostPoint.stop;
	if (lostPoint.start!=iWrongPixelValue)
		previousPoint.start=lostPoint.start;
	if (lostPoint.stop!=iWrongPixelValue)
		previousPoint.stop=lostPoint.stop;

	iValidityIndice+=iIncrement;
}

void VA_maybeTrace::updateIndex()
{
	sCurrentIndex=(sCurrentIndex+1)%sMaxLength;
	if(sCurrentIndex==sStartIndex)
		sStartIndex=(sStartIndex+1)%sMaxLength;
}
bool VA_maybeTrace::validate()
{
	iValidityIndice=iValidityIndice-iDecrement;
	return isStillValid();
}

bool VA_maybeTrace::isStillValid()
{
	if(iValidityIndice>0)
		return true;
	else 
		return false;
}

bool VA_maybeTrace::isTrace()
{
	if(iValidityIndice>iTraceThreshold)
		return true;
	else
		return false;
}

/*********************************************
* VA_LostPointsCollection class
*********************************************/

VA_LostPointsCollection::VA_LostPointsCollection(VA_traceCollection* _myTraceCollection)
{
	fTolerance=3;
	myTraceCollection=_myTraceCollection;
	lTotalLostPointsTraces=0;
	epMargin=100;
}

VA_LostPointsCollection::~VA_LostPointsCollection(){}

void VA_LostPointsCollection::insertAtEnd(st_white_pixels lostPoint)
{
	maybeTraceList.push_back(new VA_maybeTrace(10, 5, 3, 20, lostPoint));
	lTotalLostPointsTraces++;
}

void VA_LostPointsCollection::insertAfter(tmtIteratorType maybeTraceItr, st_white_pixels lostPoint)
{
//	globalItr=maybeTraceList.insert(maybeTraceItr, new VA_maybeTrace(10, 0.6f, 3, lostPoint));
	// globalItr= maybeTraceItr???
//	maybeTraceList.insert(maybeTraceItr, new VA_maybeTrace(10, 0.6f, 3, lostPoint));
	if(maybeTraceItr== (tmtIteratorType)NULL) // maybeTraceList.begin())
		maybeTraceList.push_front(new VA_maybeTrace(10, 5, 3, 20, lostPoint));
	else
		maybeTraceList.insert(maybeTraceItr, new VA_maybeTrace(10, 5, 3, 20, lostPoint));
	lTotalLostPointsTraces++;
}

void VA_LostPointsCollection::insertIntoTraceCollection(tmtIteratorType maybeTraceItr, large_index_t current_line)
{
	myTraceCollection->checkForNewTrace((*maybeTraceItr), current_line);
	deleteMaybeTrace(maybeTraceItr);
}

void VA_LostPointsCollection::deleteMaybeTrace(tmtIteratorType maybeTraceItr)
{
	delete (*maybeTraceItr);
	lTotalLostPointsTraces--;
	globalItr=maybeTraceList.erase(maybeTraceItr);
}

// check for the current point in the current maybeTrace
bool VA_LostPointsCollection::checkPoint(st_white_pixels lostPoint)
{
	pVA_maybeTrace currentMaybeTrace=(*globalItr);

	if((lostPoint.start> currentMaybeTrace->previousPoint.start-fTolerance &&
			lostPoint.start< currentMaybeTrace->previousPoint.start+fTolerance )||
			(lostPoint.stop> currentMaybeTrace->previousPoint.stop-fTolerance &&
			lostPoint.stop< currentMaybeTrace->previousPoint.stop+fTolerance ))
		{
			currentMaybeTrace->addPoint(lostPoint);
			return true;
		}
	return false;
}

// check for all the points in all the maybeTrace
// points and maybeTrace are sorted
void VA_LostPointsCollection::checkPoints(st_line_info* supposedPositions, bool* isUsed)
{
	// init: caselist is empty
	if(maybeTraceList.empty())
	{
		for (int i=0; i<supposedPositions->nb_white_pixels; i++)
			if(!isUsed[i]
				&& supposedPositions->p_white_pixels[i].stop<VA_ring::maxRelativeIndex()-epMargin
				&& supposedPositions->p_white_pixels[i].start>VA_ring::minRelativeIndex()+epMargin)
			{
				insertAtEnd(supposedPositions->p_white_pixels[i]);
				nbOfLostPoints++;
			}
		return;
	}
	
	// usual case: check each point
	tmtIteratorType previousItr = (tmtIteratorType) NULL;
	itrStart();
	pVA_maybeTrace currentMaybeTrace=(*globalItr);

	for (int i=0; i<supposedPositions->nb_white_pixels; i++)
	{
		if(!isUsed[i]
			&& supposedPositions->p_white_pixels[i].stop<VA_ring::maxRelativeIndex()-epMargin
			&& supposedPositions->p_white_pixels[i].start>VA_ring::minRelativeIndex()+epMargin)
		{
			while(itrHasMoreElement() &&
				currentMaybeTrace->previousPoint.start+fTolerance
						<supposedPositions->p_white_pixels[i].start && 
				currentMaybeTrace->previousPoint.stop+fTolerance
						<supposedPositions->p_white_pixels[i].stop)
			{
				previousItr=globalItr;
				globalItr++;
				currentMaybeTrace=(*globalItr);
			}
			if(itrHasMoreElement())
			{
				if(!checkPoint(supposedPositions->p_white_pixels[i]))
				{
					insertAfter(previousItr, supposedPositions->p_white_pixels[i]);
					nbOfLostPoints++;
				}
				else
				{
					previousItr=globalItr;
					globalItr++;
					currentMaybeTrace=(*globalItr);
				}
			}
			else
			{
				this->insertAtEnd(supposedPositions->p_white_pixels[i]);
				nbOfLostPoints++;
			}
			// no need to update previousItr, as it won't be used in this loop 
			// we're already at the end of the list
		}
	}
}

void VA_LostPointsCollection::postProcessing(large_index_t current_line)
{
	itrStart();
	pVA_maybeTrace currentMaybeTrace;

	while(itrHasMoreElement())
	{
		currentMaybeTrace=(*globalItr);
		currentMaybeTrace->updateIndex();

		if(currentMaybeTrace->validate())
		{	
			if(currentMaybeTrace->isTrace())
				insertIntoTraceCollection(globalItr, current_line);
			else
				globalItr++;
		}
		else
		{
			deleteMaybeTrace(globalItr);
		}
	}
}
