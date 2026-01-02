/*-------------------------------------------------------
 acquiredRing.h

 Sylvain Stotzer
 created: 18.11.03 Fribourg

Functions: encapsulate the digitalized ring image
Methods are provided to:
- get the ring data from the camera or from a file 
- apply preprocessing smoothing of the ring image
- access the ring data 

This header is implemented in three cpp files:
- acquiredRing.cpp: main file
- acquiredRing_savering.cpp: additionnal methods to save the rings with extracted edges superimposed
- calibratedAcquiredRing.cpp: calibratedAcquiredRing subclass
---------------------------------------------------------*/

#ifndef ACQUIREDRING
#define ACQUIREDRING 

#include "VACamera.h"
#include "VATraceCollection.h"

class acquiredRing
{
public:
	acquiredRing(void);
	acquiredRing(acquiredRing* originalRing, vaCameraImageTyp* line); // constructor used for the initialization ring
	acquiredRing(acquiredRing* originalRing); // constructor used for the second pass segmentation
	~acquiredRing();

protected:
	// tailles
	large_index_t	nbOfLines;		//	number of lines per ring
	small_index_t	nbOfCol;		//	number of columns per ring (=number of sensors)

	bool			is2ndPassRing;	//	to avoid mean on 2nd pass ring


	char pcImageFileExtension[4];	// extension for the ring image files

public:	
// pointer on the header information and file content
	vaRingDataTable  *prImageData;
	vaCameraImageTyp *pvaCache;

// member functions
public:

	// initialization method
	void init();

	
	//load methods
	int getImageFromFile();	
	void getImageFromCamera();


	// data copy methods for specific rings
	acquiredRing* getInitialisationRing(long startIndex, long nbOfLines);
	acquiredRing* get2ndPassRing();


	// data access methods
	void getLine(large_index_t lineIndex, vaImageDataTyp* lineVal);

    ////////////////////////////////////////////////////////////
	/// Get the value of one pixel in the digitalized image
	/// type change from vaCameraImageTyp to vaImageDataTyp
    ///
	/// \param lineIndex the line index
	/// \param columnIndex the column index
    /// \return the value of the pixel
    ////////////////////////////////////////////////////////////
	vaImageDataTyp getPixel(large_index_t lineIndex, small_index_t columnIndex)
	{
	    return pvaCache[lineIndex*nbOfCol+columnIndex];
	}
	
	vaCameraImageTyp* getPtrToLine(large_index_t lineIndex);

	// image smoothing methods
	void weightedMeanFilterFile(small_index_t nbOfLines, bool weightedMean);
	void partialMeanFilterFile(small_index_t filterSize, int iMaxTolerance, int iMaxIteration, int iFactorForNextStep);
	void partialMeanBeforeAfterFilterFile();

	// info access methods
	large_index_t getNbOfLines() { return nbOfLines; };
	small_index_t getNbOfColumns() { return nbOfCol; };

	// utility
	void freeMemory();

	// debugging tool: save rings with the extracted edges superimposed
	void saveRingWithEdges(long				nbSamples,
							edgePosition_t*		extract_val,
							edgePosition_t*		edge_topExtern,
							edgePosition_t*		edge_topIntern,
							edgePosition_t*		edge_bottomExtern=NULL,
							edgePosition_t*		edge_bottomIntern=NULL);

	void saveRingWithEdges(VA_traceCollection	traceCollection);

private:
	void invertColor();
	void checknCorrectFirstLine();

	// utility fct for save debug
	void drawEdgeInFile(vaCameraImageTyp* tmpRing, 
							  long nbSamples,
							  long lLineIndex, 
							  edgePosition_t* edge, 
							  const unsigned char* edgeColor, 
							  bool divideByTwo=false);
	void drawLimitOfTrace(vaCameraImageTyp* tmpRing,
							  long startLineIndex,
							  long stopLineIndex, 
							  edgePosition_t* startEdge, 
							  edgePosition_t* stopEdge, 
							  const unsigned char* edgeColor);
  void updateCache();
};

#endif
