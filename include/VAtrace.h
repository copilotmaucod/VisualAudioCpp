/**************************************************************
* VAtrace.h
* Sylvain Stotzer
* created: 05.08.04 Fribourg

* Functions: encapsulates a trace
* A trace is built of (among other)
* - two arrays for raising and falling edges: p_raisingEdges and p_fallingEdges
* - a range defined to accept or reject the next edge  point [raisingBorder, fallingBorder]
****************************************************************/

#ifndef VATRACE
#define VATRACE 

#include "VisualAudio.h"

/* 
	type definitions
*/
typedef enum {vaContinuous, vaTempCut, vaCut, vaIncomplete} vaTraceStateType;
typedef enum {vaNone, vaOutter,vaInner, vaUndetermined} vaLinkedTraceType;
typedef enum {oddTrace, evenTrace}vaTraceOddEven;

class		VA_trace;			// used to define the pVATrace ptr type
typedef		VA_trace* pVATrace;	// define a pointer type on the trace class

typedef  	list <pVATrace>			traceListType;
typedef		traceListType::iterator	tlIteratorType;


#define		DEFAULTINDEXLENGTH 8
/* 
	VA_trace class definition
*/
class VA_trace
{
	friend class VA_traceInOut;	
	friend class VA_traceCollection;

public:
	VA_trace(st_white_pixels range, large_index_t startTime);
	VA_trace(VA_trace *oldTrace);
	~VA_trace();

	///////////////
	// methods
	///////////////

	void				initStatisticsCounters();
	void				initTraceForSecondPass();
	short				bestFit(st_white_pixels* supposedPositions, short nbPositions);
	void				setNoPointDetected();
	void				setCurrentBorders();
	void				setBorders(edgePosition_t _raisingEdge, edgePosition_t _fallingEdge);
	void				setBorders(st_white_pixels range);
	void				setFallingBorderStop(edgePosition_t stopBorderFalling, bool correctPreviousPos);	// used for the overlapping correction
	const char*	getStringTraceIndex();
	long				getLastValidSampleRaising(){return lastValidSampleRaisingIndex;};
	long				getLastValidSampleFalling(){return lastValidSampleFallingIndex;};
	unsigned int		getTraceIndex(){return uiTraceIndex;};
	st_white_pixels		getRaisingBorder(){return raisingBorder;};
	st_white_pixels		getFallingBorder(){return fallingBorder;};
	st_white_pixels		getPreviousPos(){return previousTracePos;};
	edgePosition_t*		getRaisingEdges(){return p_raisingEdges;};
	edgePosition_t*		getFallingEdges(){return p_fallingEdges;};
	vaTraceStateType	getTraceState(){return traceState;};
	vaLinkedTraceType	getLinkedTrace(){return linkedTrace;};
	large_index_t		getStartTime(){return lStartTime;};
	large_index_t		getStopTime(){return lStopTime;};
	void				setLinkedTrace(vaLinkedTraceType _linkedTrace);
	bool				pointIsInsideRaisingBorders(edgePosition_t pointToCheck);
	bool				pointIsInsideFallingBorders(edgePosition_t pointToCheck);
	bool				traceIsComplete();
	void				setTraceState(vaTraceStateType newTraceState);
	pVATrace			getOutterTrace();
	pVATrace			getInnerTrace();
	void				setOutterTrace(pVATrace _outterTrace);
	void				setInnerTrace(pVATrace _innerTrace);
	bool				hasOtherTrace(pVATrace* otherTrace);
	void				defineBordersForTempCutTrace();
	void				correctOverlappingBorders();
	bool				checkForCut();
	void				printInfo();
	large_index_t		getNumberOfSamples();
	void				incrementCurrentpos(){currentPosIndex++;};
	large_index_t		getTimeOverlapping(pVATrace otherTrace);
	
	//lionel added for BDRS
	void 	setFallingEdges(edgePosition_t* pFallingEdges);
	void 	setRaisingEdges(edgePosition_t* pRaisingEdges);
	void	setStartIndex(large_index_t idx);
	void	setTraceLength(large_index_t length);
    void    setLastValidRaisingIndex(long idx);
    void    setLastValidFallingIndex(long idx);
    void    setStartTime(large_index_t time){lStartTime = time;};
    void    setStopTime(large_index_t time){lStopTime = time;};
	large_index_t	getTraceLength(){return traceLength;};
	large_index_t	getStartIndex(){return startIndex;};
    double  getMeanSize()           {return meanSize;};
    void    setMeanSize(double size){meanSize = size;};
	//lionel added for BDRS
	bool	IsValid(){return isValidTrace;};
	void	traceNotValid(){isValidTrace = false;};
	void	traceValid(){isValidTrace = true;};
	//lionel added for BDRS
	int		getNbOfLeftNeighbours() {return nbOfLeftNeighbours;};
	int		getNbOfRightNeighbours(){return nbOfRightNeighbours;};
	void	setNbOfLeftNeighbours(int nb) {nbOfLeftNeighbours = nb;};
	void	setNbOfRightNeighbours(int nb) {nbOfRightNeighbours = nb;};
	traceListType 	getOutterTraceList(){return outterNeighborsList;};
	traceListType 	getInnerTraceList()	{return innerNeighborsList;};
	tlIteratorType 	getOutterTraceEnd()	{return outterNeighborsList.end();};
	tlIteratorType 	getInnerTraceEnd()	{return innerNeighborsList.end();};
	tlIteratorType	getOutterTraceItr()	{return outterNeighborsList.begin();};
	tlIteratorType	getInnerTraceItr()	{return innerNeighborsList.begin();};
	
	

	//statistics access
	long	getNbOfWrong(){return count_IWrong;};
	long	getNbOfAmbiguous(){return count_Ambiguous;};
	long	getNbOfOverlapping(){return count_overlapping;};
	long	getNbOfSelfOverlappingBorder(){return count_selfOverlappingBorder;};
	long	getNbOfCorruptedPixels(){return count_corruptedPixels;};
	long	getNbOfWidthCorrection(){return count_widthCorrection;};

	// static methods
	static void			initDispatching();
	static void			setNextTraceIndexToStart(){nextStaticTraceIndex=1;};
	static void			initStaticCounters();
	static edgePosition_t	getOffAxis(){return epOffAxis;};	// off_axis is used to measure the film off-axis
	static edgePosition_t	getMaxOffAxis(){return epMaxOffAxis;};
	static edgePosition_t	getMinOffAxis(){return epMinOffAxis;};

private:
//static class members
	// construction static members
	static edgePosition_t	epOffAxis;// used to measure the film off-axis
	static edgePosition_t	epMaxOffAxis;
	static edgePosition_t	epMinOffAxis;
	static edgePosition_t	epTotalEdgesDisplacement;	// used to estimate the edge position using the mean of the other traces
	static int				iTotalContinuousEdges;	// used to estimate the edge position using the mean of the other traces

	// index static members
	static unsigned int		nextStaticTraceIndex;	// used to number the traces with a unique index

	///////////////
	// members
	///////////////
	// construction members
	edgePosition_t			epToleranceMultiplicator;
	edgePosition_t			epToleranceIncrement;

	// statistics counters members
	long	count_IWrong;
	long	count_Ambiguous;
	long 	count_overlapping;
	long	count_selfOverlappingBorder;
	long	count_corruptedPixels;
	long	count_widthCorrection;

// previousTracePos: coordinates from the last edge point (or supposed coordinates)
//                   previousTracePos is never iWrongPixel! 
//                   if the last point was iWrongPixel, then use an estimate based on the overall displacement
	st_white_pixels		previousTracePos;

	bool				bCheckCorruptedPixMap;	// local copy of vaParameters.useCorruptedPixelMap(), to have less accesses
	st_white_pixels		raisingBorder, fallingBorder; // range to accept or reject the next edge point
	large_index_t		currentPosIndex;    // 0<=currentPosIndex < (lStopTime-lStartTime)
	long				lastValidSampleRaisingIndex;//is initiliazed to -1 => signed 	
	long				lastValidSampleFallingIndex;//is initiliazed to -1 => signed 
	large_index_t		lStartTime;	// starting time of the trace, correxspond to the time of edges at index 0
	large_index_t		lStopTime; // end time of the trace, correspond to the nbr of lines for complete traces
	edgePosition_t		epCurrentToleranceRaisingEdge, epCurrentToleranceFallingEdge;
	edgePosition_t		oldRangeWidth;	// to check the trace width
	edgePosition_t		epMeanWidth;	// to check the trace width

	// back tracking in case of width error
	int iBackWidthOffset;
	int iWidthToleranceForBackTracking;

	// trace properties
	large_index_t		startIndex;     // index of p_raisingEdges[0] & p_fallingEdges[0]. lionel added for BDRS
	large_index_t		traceLength;	// lastValidSample-startindex. lionel added for BDRS
    double              meanSize;
	bool				isValidTrace;   // determine whether the trace will be saved on HDD
	//bool				isInhibited;	// Avoid trace of being processed by dispatchtraces. lionel added for BDRS
	
	edgePosition_t*		p_raisingEdges;	// array of the detected raising edges
	edgePosition_t*		p_fallingEdges;	// array of the detected falling edges
	unsigned int		uiTraceIndex;	// unique ID for the traces among all the rings
	vaTraceStateType	traceState;		// state: vaContinuous, vaTempCut, vaCut, vaIncomplete
	vaLinkedTraceType	linkedTrace;	// link to the other trace of the same groove if it exists
	traceListType		outterNeighborsList;// link to a list of the outer neighbors
	traceListType		innerNeighborsList;	// link to a list of the inner neighbors
	int					nbOfLeftNeighbours;
	int					nbOfRightNeighbours;
  	char        		cTraceIndex[DEFAULTINDEXLENGTH];

	///////////////
	// methods
	///////////////

	void				initTrace ();
	void				setRaisingBorder(edgePosition_t _raisingBorder);
	void				setFallingBorder(edgePosition_t _fallingBorder);
	void				setBordersUndefined();
	void				addDisplacement(edgePosition_t oldPos, edgePosition_t newPos);
	edgePosition_t		getGrooveDisplacement();
	void				defineBordersWithDisplacement(edgePosition_t displacement);
	bool				isTraceContinuous(pVATrace otherTrace);
	bool				isTraceCut(pVATrace otherTrace);
	void				useWidthToEraseBack(edgePosition_t* p_edgesToCheck, 
											edgePosition_t* p_otherEdges,
											large_index_t currentIndex, 
											edgePosition_t meanToReach);
	// static methods
	static edgePosition_t	getMeanGrooveDisplacement();

	// traceIndex contains the ring No and the trace ID inside the ring
	static unsigned int getNextTraceIndex()
		{return nextStaticTraceIndex++;};
		
public:	
	/*bool				traceIsInhibited(){return isInhibited;};
	void				inhibitTrace(){isInhibited = true;};
	void				desinhibitTrace(){isInhibited = false;};*/
};
typedef   tlIteratorType (VA_trace::*VA_traceMemberFcn)(void);
#define callMemberFunction(object,ptrToMember)  ((object)->*(ptrToMember))



#endif
