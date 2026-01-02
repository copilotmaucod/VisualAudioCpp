/*****************************************************************
 VALostPointsCollection.h

 Sylvain Stotzer
 created: 29.05.05 Fribourg

 Functions: encapsulate the collection of all points which
 couldn't be put into an existing trace

 Init: there are no maybeTrace in the maybeTraceList
 For each line of the ring, after the trace reconstruction step:
 1) Collects all (losts) points which couldn't be put into an existing trace
 2) for each lost point:
		if it belongs to any existing maybeTrace
			add it to the maybeTrace
		else
			create a new maybeTrace
 3) creates traces with the maybeTrace which look lioke a trace: call isTrace()
 4) removes all the maybeTrace that are no more valid: check by calling isStillValid() 
*****************************************************************/

#ifndef VALOSTPOINTSCOLLECTION
#define VALOSTPOINTSCOLLECTION 

#include "VAtraceCollection.h"

#include <list>			// from the STL library

/*--------------------------
type definition
--------------------------*/

class		VA_LostPointsCollection;		// used to define it as a friend class
class		VA_maybeTrace;					// used to define it the ptr type pVA_maybeTrace
class		VA_traceCollection;
typedef		VA_maybeTrace*					pVA_maybeTrace;
typedef  	list <pVA_maybeTrace>			maybeTraceListType;
typedef		maybeTraceListType::iterator	tmtIteratorType;

/*------------------------------------------------------------
VA_maybeTrace class definition
Used to store the points into pseudo-traces prior to decide to create a new trace or not
-------------------------------------------------------------*/

class VA_maybeTrace
{
friend class VA_LostPointsCollection;
friend class VA_traceCollection;

public:
	VA_maybeTrace(short _maxLength, int _increment,  int _decrement,
				float _traceThreshold, st_white_pixels lostPoint);

	~VA_maybeTrace();

	void							addPoint(st_white_pixels lostPoint);
	bool							isStillValid();
	bool							isTrace();
	bool							validate();
	void							updateIndex();

private:

//Members
	edgePosition_t*					p_raisingEdges;// sliding array of raising edges
	edgePosition_t*					p_fallingEdges; // sliding array of falling edges
	short							sMaxLength;// length of the sliding arrays
	short							sStartIndex;
	short							sCurrentIndex;		// index in the sliding array of data
	st_white_pixels					previousPoint;

	int								iValidityIndice;
	int								iIncrement;
	int								iDecrement;
	int								iTraceThreshold;
};

/*--------------------------------------
VA_LostPointsCollection class definition
--------------------------------------*/

class VA_LostPointsCollection
{
	friend class VA_traceCollection;

public:
	VA_LostPointsCollection(VA_traceCollection* _myTraceCollection);
	~VA_LostPointsCollection();

	void					checkPoints(st_line_info* supposedPositions, bool* isUsed);
	// updates the indices, creates and deltes traces when necessary
	void					postProcessing(large_index_t current_line);	

	// static method (Statistics)
	static long				getNbOfLostPoints(){return nbOfLostPoints;};

private:
// members
	float					fTolerance;
	VA_traceCollection*		myTraceCollection;
	long					lTotalLostPointsTraces;
	edgePosition_t			epMargin;

// static members (Statistics)
	static long				nbOfLostPoints;

// methods
	bool					checkPoint(st_white_pixels lostPoint);
	void					eraseMayBeTrace(tmtIteratorType maybeTraceIt);
	void					insertIntoTraceCollection(tmtIteratorType maybeTraceItr,
													large_index_t currentPos);
	void					deleteMaybeTrace(tmtIteratorType maybeTraceItr);
	void					insertAtEnd(st_white_pixels lostPoint);
	void					insertAfter(tmtIteratorType maybeTraceItr, st_white_pixels lostPoint);

// maybeTraceList for possible traces
 	maybeTraceListType		maybeTraceList;
	tmtIteratorType			globalItr;

// iterator methods
	void itrStart()
		{globalItr=maybeTraceList.begin();}

	bool itrHasMoreElement()
		{return globalItr!=maybeTraceList.end();}
};

#endif
