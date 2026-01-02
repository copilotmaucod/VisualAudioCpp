/*********************************************************************
 VA_TraceCorrection.h

 Author: Sylvain Stotzer
 created: 11.12.02 Fribourg

 Functions: impuls and width variation corrections
 the implementation is split in two files : VA_TraceCorrection.cpp and VAPolynomialCorrector.cpp
 *********************************************************************/
#ifndef TRACECORRECTION
#define TRACECORRECTION 

#include "VATraceCollection.h"
#include "statTool.h"
#include "diffTool.h"
#include "LMSTool.h"

class VA_TraceCorrection
{
public:
	VA_TraceCorrection(void){};
	~VA_TraceCorrection(void){};

// member functions
	// for 4-edges grooves
	void traceCorrection(edgePosition_t*	edge_topExtern,
						edgePosition_t*		edge_topIntern,
						edgePosition_t*		edge_bottomExtern,
						edgePosition_t*		edge_bottomIntern,
						large_index_t		_nb_samples);
	// for 2-edges grooves
	void traceCorrection(edgePosition_t*	edge_topExtern,
						edgePosition_t*		edge_topIntern,
						large_index_t		_nb_samples);
	long getNbOfImpuls()
		{return lNbOfImpuls;};
	long getNbOfInterpolatedPixels()
		{return lNbOfInterpolatedPixels;};
	long getNbOfDuplicatedPixels()
		{return lNbOfDuplicatedPixels;};
	long getNbOfLargeImpulsCorrection()
		{return lNbOfLargeImpulsCorrection;};

private:

	long				lNbOfImpuls;
	long				lNbOfInsufficientLSQPoints;
	long				lNbOfDuplicatedPixels;
	long				lNbOfInterpolatedPixels;
	long				lNbOfLargeImpulsCorrection;
	int					iNbEdges;	// nb of edges to correct
	large_index_t		nb_samples;	// nb of samples per edge

	LMSTool*			singlePixelsLMSInterpolator;
	LMSTool*			smallGapsLMSInterpolator;
	LMSTool*			longGapsLMSInterpolator;
		
	edgePosition_t*		edgesArray[4];	// pointers to the edges
	edgePosition_t*		errorMap[4];	// pointers to the corresponding error maps

	large_index_t		oldBackIndex, oldFutureIndex, oldStd;

	void  initTraceCorrection();
	void  freeMemory();
	void  initErrorMap();
	void  correctionScenario();
	void  extendWrongArea(int iNbPix);
	void  extendWrongArea(edgePosition_t* inputArray, int iNbPix);
	long  checkImpuls(bool useFirstDerivative);
	long  checkImpuls(edgePosition_t* inputArray,bool useFirstDerivative);
	long  checkImpuls(edgePosition_t* inputArray, edgePosition_t* outputArray, bool useFirstDerivative);
	long  interpolateWrongPixels(edgePosition_t* inputArray, edgePosition_t* errorArray,
								edgePosition_t valueFromLastRing);
	long  duplicateEdges(edgePosition_t* edge1, edgePosition_t* errorMap1,
							edgePosition_t* edge2, edgePosition_t* errorMap2);

	large_index_t  removeRegionFromImpuls(edgePosition_t* inputArray, edgePosition_t* outputArray,
						vaDiffTool* diffTool, large_index_t currentIndex, edgePosition_t stdValue, 
						float factor, large_index_t nb_samples);
	void setWrongPixels(edgePosition_t* edgeArray, large_index_t backIndex, 
						large_index_t futureIndex);

	void correctWrongPixels(bool computeStatistics, bool correctWithDuplication);
										
	void interpolatePixels (edgePosition_t* inputArray, 
						long startIndex, 
						edgePosition_t startValue, 
						large_index_t nbOfSamplesToCorrect, 
						edgePosition_t slope);

	void duplicatePixels(edgePosition_t* correctEdgesArray, 
						edgePosition_t* wrongEdgesArray,
						large_index_t startIndex, 
						large_index_t stopIndex,
						edgePosition_t slope);
	bool initDiffStatTool(statTool *diffStats, 
						vaDiffTool* diffTool, 
						int nbOfValuesForSTD, 
						float initHighFactor,
						large_index_t nb_samples);

	long meanDerivativeCorrection(int derivSamplesNbr);

	void computeLineDerivative(edgePosition_t* inputArray,
						edgePosition_t* deriveeTab,
						int derivSamplesNbr);

	long checkForLongerGaps();
	long checkForSmallGaps(LMSTool* LMSInterpolator);
	long checkForSmallGaps(LMSTool* LMSInterpolator, 
						edgePosition_t*	inputArray, 
						edgePosition_t* errorArray);
	void interpolateSmallGaps(LMSTool* LMSInterpolator,
						int					iMinimumCorrectPixels,
						edgePosition_t*		inputArray,
						large_index_t		lLastIndex,
						large_index_t		lNextIndex);
	long checkFitting(int iFitOrder, int iFitSize,	float fPointsTolerance, float fReplacementTolerance);
	long checkFitting(edgePosition_t*	inputArray,
						edgePosition_t* errorArray,
						LMSTool *LMSApprox,
						int iFitSize, 
						float fPointsTolerance, float fReplacementTolerance);
};

#endif
