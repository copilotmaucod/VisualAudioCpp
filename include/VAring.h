/*-----------------------------------------------------------------------------
 VAring.h

 Lionel Seydoux
 Version 1.0
 created: 2007 Fribourg
 last modified: 30.01.08

 Functions: main module to extract traces.
------------------------------------------------------------------------------*/

#ifndef VARING
#define VARING 

#include "segmentor.h"
#include "VATraceCollection.h"
#include "VAtraceCorrection.h"
#include "VATraceInOut.h"
#include "BDRStraceExtraction.h"
#include "BDRShistogram.h"


#define	vaBINBASENAME "Bin_"
#define vaCOLORMAP_NBOFELEMENTS 402653184


typedef struct{
	int nbOfValues;
	int	*values;
} tableType;


class VA_ring
{
public:
	VA_ring(void);
	VA_ring(acquiredRing *acquiredData);
	~VA_ring(void);

private:
	clock_t start;

// sizes
	large_index_t		nb_line;	//	number of lines per ring
	small_index_t		nb_Col;		//	number of columns per ring (sensors)

// arrays
                                            //  extracted values
	edgePosition_t*		extract_val;		//	combination 
	edgePosition_t*		edge_topExtern;		// for the top extern edge 
	edgePosition_t*		edge_topIntern;		// for the top intern edge 
	edgePosition_t*		edge_bottomExtern;	// for the bottom extern edge 
	edgePosition_t*		edge_bottomIntern;	// for the bottom intern edge 

	static edgePosition_t	endOfLastRing[4];	// only defined for ring>0

	// pointer on the header and file content
	st_line_info*		tab_segmented_line;	//	array used to store candidates

	large_index_t		f_echant;	// final audio sampling frequency 

	char				bin_im_path[vaPATHLENGTH];

	vaForwardInfo*		prForwInformation;

// tools
	segmentor*			segmentTool;	// edge detect with user chosen method
	segmentor*			segment2ndPass;	// 2nd pass edge detection

	// TODO Singy: implement a real OpenCL optimisation (not useable and clean yet)
	//acquiredRing*       imageRing;
	//GpuComputer         gpuComputer;

//lionel changed for BDRS
	VA_traceCollection	*traceCollection;  //all the extracted traces
    VA_traceCollection  *traceCollection2; //all the extracted traces
	VA_traceInOut		*traceSaver;	   // to save all the traces in files
	VA_TraceCorrection	traceCorrector;	   // impuls detection and correction
    BDRShistogram       *histogram;
    BDRStraceExtraction *traceExtraction;

// member functions
public:
	bool				extractSound(acquiredRing *acquiredData);
	void				defineEndOfRingValues(large_index_t nb_samples);
	vaForwardInfo		getFwdInformation()
							{return *prForwInformation;};
	void				setprForwInformation(vaForwardInfo*	newForwInformation);

// static method
	static edgePosition_t	getLastRingValue(vaTypeOfEdge indexValue);
	static edgePosition_t	minRelativeIndex()
			{return VA_trace::getOffAxis()-VA_trace::getMinOffAxis();}
					
	static edgePosition_t	maxRelativeIndex()
			{return vaParameters.getPxlPerLine()-1+VA_trace::getOffAxis()
				-VA_trace::getMaxOffAxis();};
				
                
    // lionel added for BDRS
    bool           extractSoundForBDRS(acquiredRing *acquiredData);

private:
    // lionel added for BDRS
    tableType*  findFirstLineToProcess(int currentChunkID, int *topChunkBorder,
                                       int *bottomChunkBorder);
    int         computeLineNumber(int *indicesLeft, int *indicesRight,
                                  int leftNb, int rightNb,
                                  int testX1, int testX2);
    void        segmentInitialLines(large_index_t *current_line, 
                                  st_line_info *initLine, large_index_t *lineNb, 
                                  small_index_t *maxEdgesFound, 
                                  int *nbOfInitLine);
    large_index_t findFirstLine(tableType *firstLines, int topChunkBorder,
                                int bottomChunkBorder);
    int         findMaxInitialLines(list <int> *nbOfTracesList, int maxTraces);

private:
    //MARIOTTI: added to eliminate the bad traces positions initialization
    large_index_t		computeBestInitLine();
	double 				getInitLineEvaluation(int initLine);
	void 				computeBackwardsSegmentedInitLine(	st_line_info &result,
															large_index_t startIndex,
															int nbOfLinesForTraceFinder);

private:
	void				initVars(acquiredRing *acquiredData);
	segmentor* 			initSegmentTool(acquiredRing *acquiredData,
										vaSegmentationModes localSegmentMode);
	void				parseImage();
	void				parseImageIn2passes();
	void 				freeMemory();
	void 				setFwdInfo(bool foundTraces);
	void 				writeWav();
	void 				writeStats(VA_TraceCorrection traceCorrector);
	edgePosition_t		vaGetMin();
	void 				PutTracesTogether(large_index_t nb_samples);
	bool 				CheckJointBetween(pVATrace firstTrace,
                                          pVATrace secondTrace);
	void				setWayOfReading();
	void				setNbOfTracesPerGroove();
	edgePosition_t		distanceBetweenTracesBeginAndEnd(pVATrace trace1,
                                                         pVATrace trace2);
	bool				readFromOutside(pVATrace currentTrace);
	void				displayBadJointInfo(pVATrace firstTrace,
                                            pVATrace secondTrace);
	void 				computeMeanTrace(large_index_t nb_samples);
	
	// lionel added for BDRS
	void				parseImageForBDRS(int currentChunkID);
	void 				saveRingWithTraces(acquiredRing *ring);
};

#endif
