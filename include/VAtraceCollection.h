/******************************************************************************
* VAtraceCollection.h
* Author: Sylvain Stotzer
* created: 05.08.04 Fribourg
*
* Functions: encapsulate the collection of all the detected traces in a ring
*
* The collection is built of 2 lists:
*      validTraceList: for the valid traces (state= vaContinuous or vaTempCut)
*      invalidTraceList: for the invalid traces (state= vaCut or vaIncomplete)
*******************************************************************************/
#ifndef VATRACECOLLECTION
#define VATRACECOLLECTION 

#include "VisualAudio.h"
#include "VAtrace.h"
#include "VATraceInOut.h"
#include "VALostpointsCollection.h"

/* 
	class definition, used to define the VA_traceCollection class
*/

class		VA_LostPointsCollection;
class		VA_maybeTrace;      // used to define it the ptr type pVA_maybeTrace
typedef		VA_maybeTrace*	pVA_maybeTrace;

/* 
	VA_traceCollection class definition
*/
class VA_traceCollection
{
public:
	VA_traceCollection();
	~VA_traceCollection();

	void		initRing();
	void		initRingForSecondPass();
	void		closeRing();
	void		closeCollection();
	int			saveTraces(VA_traceInOut traceSaver);
	bool		loadTraces();

	// create new traces with the existing points
	void		initTraces(st_line_info* ranges, large_index_t current_line);
	bool		checkForNewTrace(VA_maybeTrace* lostPointsTrace,
                                 large_index_t current_line);

	// dipatches the points in the existing traces
	void		dispatchTraces(st_line_info* supposedPositions);
	void		setNoPointDetected();
	int			getNumberOfTraces(){return sNbOfValidTraces;};
	int			getNumberOfUsableTraces(){return sNbOfValidTraces;};
	int			getNumberOfBadTraces(){return sNbOfUnvalidTraces;};
	void		LinkageOf2TracesGroove();
	void		LinkageOf2TracesGroove_UseWholeFile();
	edgePosition_t distanceBetweenTraces(pVATrace trace1, pVATrace trace2, 
                                         long startTimeStamp);

	//post processing (after the traces dispatch)
	void		tracesPostProcessing(large_index_t current_line); 
	void		removeUnusableTraces();
	void		removeShortCutTraces();

	//statistics access
	long		getNbOfWrong();
	long		getNbOfAmbiguous();
	long		getNbOfOverlapping();
	long		getNbOfSelfOverlappingBorder();
	long		getNbOfCorruptedPixels();
	long		getNbOfWidthCorrection();
    

/*********************************************
* Valid traces list iteration
*********************************************/
	void		itrStart();
	bool		itrHasMoreElement();	// PRE: after call to itrStart
	pVATrace	itrGetNextTrace();	// PRE: after call to itrStart
	void 		itrRemoveElement();
/*********************************************
* Unvalid traces list iteration
*********************************************/
	void		itrStart_UnvalidTracesList();
	bool		itrHasMoreElement_UnvalidTracesList();//PRE: after call itrStart
	pVATrace	itrGetNextTrace_UnvalidTracesList();  //PRE: after call itrStart

private:

	short				sNbOfValidTraces;	// current valid traces number
	short				sNbOfUnvalidTraces;	// number of invalid or cut traces

// methods
	void				removeRangeAt(st_line_info* ranges, int index);
	void				checkJointBetweenRings();
	void				removeIfSingleTrace(tlIteratorType traceIt);
	tlIteratorType		unvalidateTrace(tlIteratorType traceIt);
	void				insertNewTraceIntoList(pVATrace newTrace, 
									traceListType::iterator	traceIteratorBefore,
									traceListType::iterator	traceIteratorafter);
	void				deleteTraces();

public:
/* 	validTraceList for not-cut traces	*/
 	traceListType		validTraceList;

private:
/* 	invalidTraceList for cut traces		*/
 	traceListType		invalidTraceList;

/* 	iterator (to be used outside the collection		*/
 	tlIteratorType		externalTraceItr;			// for the valid trace list
 	tlIteratorType		externalTraceItr_UnvalidTracesList;	

	/* lost points collection */
	VA_LostPointsCollection*		pLostPointsCollection;

};

#endif
