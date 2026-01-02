/*-----------------------------------------------------------------------------
 BDRSDoubleTraceCharacteristics.h

 Alain Benninger
 Version 1.0
 created: 2007 Fribourg
 last modified: 14.05.2012

 Functions: calculate the signal characteristics in the begginning and the 
            end of the traces (pieces of groove).
------------------------------------------------------------------------------*/

#ifndef BDRSDOUBLETRACECHARACTERISTICS_H_
#define BDRSDOUBLETRACECHARACTERISTICS_H_

#include "BDRStraceExtraction.h"
#include "VisualAudio.h"


class BDRStraceCharCalculator{

public:
// public functions
	int     loadDoubleTraceFile(pBDRStraceExtracted outerTrace,
			                  pBDRStraceExtracted innerTrace,
							  TraceSide topOrBottom);
	int     loadSingleTraceFile(pBDRStraceExtracted singleTrace,
							  TraceSide outerOrInner,
							  TraceSide topOrBottom);
	double	getCompensatedStdDev(void);
	double  getMaxMagnitude(void);
	static BDRStraceCharCalculator* getInstance();

// constants
	static const int	bdrsDEFAULT_SAMPLE_AVERAGING = 4;



private:
// private consturctor and destructor due to singleton
	BDRStraceCharCalculator(void);
	~BDRStraceCharCalculator(void);
    void        interp0thOrder(double *edgeBuffer, TraceSide outerOrInner);
    void		averageTraceSamples(double *edgeBuffer);
    void		loadTopSamples(pBDRStraceExtracted outerTrace,
            					pBDRStraceExtracted innerTrace,
            					long *outerOffset, long *innerOffset);
    void		loadBottomSamples(pBDRStraceExtracted outerTrace,
								pBDRStraceExtracted innerTrace,
								long *outerOffset, long *innerOffset);
    void 		loadSingleTraceSamples(pBDRStraceExtracted trace,
    							TraceSide topOrBottom, long *offset);
    int			averageTraces(void);
    void		calculateLinearRegression(void);
    void		setTraceInvalid(TraceSide outerOrInner);

// attributes
    double							slope;
    double							yintercept;
	int 							nbOfSamples;
	bool							invalidOuterTrace;
	bool							invalidInnerTrace;
	double 							*outerRaisingBuf;
	double							*outerFallingBuf;
	double							*innerRaisingBuf;
	double							*innerFallingBuf;
	double							*averageTraceBuf;

	static BDRStraceCharCalculator	*pInstance;
};

#endif /*BDRSDOUBLETRACECHARACTERISTICS_H_*/
