/*-------------------------------------------------------
 segmentor.h

 Sylvain Stotzer
 Version 1.0
 created: 18.11.03 Fribourg
 last modified: 

 Functions: encapsulate the segmentation process
            All the segmentation (or edge detection) methods
			are subclasses from the segmentor class and 
			must redefine the "specificSegment" virtual method.

 Contains: 
  - the virtual segmentor class
  - all the segmentor implemented subclass
  - the localisator tool
---------------------------------------------------------*/
#ifndef SEGMENTOR
#define SEGMENTOR 

#include "acquiredRing.h"

class segmentor
{
public:
	segmentor(acquiredRing*  _digitalizedImage);
	segmentor(void){};
	virtual ~segmentor(void);

// member attributes
protected:
	acquiredRing*		digitalizedImage;
	edgePosition_t		epSeuil;
	st_white_pixels*	tab_edge_tmp;
    short				num_edge;
	bool				searchingEndOfTrace;
	large_index_t		nbOfLines;
	small_index_t		nbOfColumns;
	short				nbLinesBeforeAfter;
	int*                derivee;

	
	small_index_t iPixIncrement; // used for optimization: to process only one pixel on iPixincrement

	//for BDRS only. lionel
	vaCameraImageTyp* tmpLine;

// member functions
public:
	short segment(large_index_t currentLineIndex, st_line_info& line_val, bool optimized = false);

	// This method must be implemented for each segmentation method. 
	// To finalize the specific segmentation needs: 
	//			objects deletion, final output,...
	virtual short segmentInitialLine(st_line_info &line_val, 
									long startIndex, 
									long nbOfLines);
	virtual void finalize(){};

protected:
	void initSegmentor(acquiredRing*  _digitalizedImage);
	edgePosition_t subPixelInterpolate(small_index_t x1, 
									  edgePosition_t y1,
									  small_index_t x2,
									  edgePosition_t y2,
									  edgePosition_t y3);
	edgePosition_t subPixel2ndOrderInterpolate(edgePosition_t y1,
									  small_index_t x2, 
									  edgePosition_t y2,
									  edgePosition_t y3);
	void computeLineDerivative(int* deriveeTab,
	                           large_index_t lineIndex,
	                           int derivSamplesNbr, bool optimized = false);
	short findMin(large_index_t currentLineIndex, short a, short b);
	short findMax(large_index_t currentLineIndex, short a, short b);

	// This method must be implemented for each segmentation method. 
	// it contains the specific algorithm 
	virtual void specificSegment(large_index_t /* currentLineIndex */, bool optimized = false){};
};

/*******************************************************************
Classe localisator_tool   

File Name: localisator_tool.cpp
provides a smoothed derivative approximation of a given line
and the iterative methods to access the extremums
 ******************************************************************/ 
class localisator_tool
{
public:
	localisator_tool();
	virtual ~localisator_tool();
	void finalizeLocalisator();
	void initLocalisator(small_index_t nbOfColumns);
	void initLocalisator(small_index_t nbOfColumns, 
						int _iLocalisatorSize);
	void initLocalisator(small_index_t nbOfColumns, 
									   float _fLocalisatorFactor);
	void initTabs(small_index_t nbOfColumns);
	void initLocalisatorWithFirstLines(st_line_info &line_val, 
									long startIndex, 
									long nbOfLines);
	int localiseMinMax();

	short		*minTab, *maxTab;
	int*		localisator;

	bool				bFixedLocalisatorValues;

	small_index_t       getLocalisatorSize() const
	{
	    return iLocalisatorSize;
	}

private:
	int					getLocalisatorNextMin(int currentIndex);
	int					getLocalisatorNextMax(int currentIndex);

	small_index_t       iLocalisatorSize;
	int					iLocalisatorTolerance;
	int					iLocalisatorMaxIndex;
	float				fLocalisatorFactor;
};

////////////////////////////////
//  Classe segment_adaptive    //
////////////////////////////////
class segment_adaptive: public segmentor, localisator_tool
{
public:
	segment_adaptive(acquiredRing*  _digitalizedImage);
	segment_adaptive(acquiredRing* _digitalizedImage,
								   float _localisatorTolerance);
	segment_adaptive(acquiredRing* _digitalizedImage,
								   int _derivSamplesNbr);

	virtual ~segment_adaptive() {};
	void finalize();
	void specificSegment(large_index_t currentLineIndex, bool optimized = false);
	short segmentInitialLine(st_line_info &line_val, 
									long startIndex, 
									long nbOfLines);
};

////////////////////////////////
//  Classe segment_seuilLocal //
////////////////////////////////
class segment_seuilLocal: public segmentor
{
public:
		segment_seuilLocal(acquiredRing*  _digitalizedImage, float _thresholdFactor);
		virtual ~segment_seuilLocal() {};
		void specificSegment(large_index_t currentLineIndex, bool optimized = false);
		void finalize();

private:
		edgePosition_t getLocalThreshold(large_index_t currentLineIndex,
									large_index_t val1, large_index_t val2);
		void getMinMaxFromTab(vaImageDataTyp* t,
							  unsigned int nelem, 
							  vaImageDataTyp* min, 
							  vaImageDataTyp* max);
		void Search_min_max(vaImageDataTyp* tabl,
								small_index_t  startIndex,
								small_index_t  stopIndex,
								small_index_t* p_tab_val,
								small_index_t* p_nb_val);
		bool isLocalMin(vaImageDataTyp* tabl,
								small_index_t currentIndex,
								small_index_t stopIndex);
		bool isLocalMax(vaImageDataTyp* tabl,
								small_index_t currentIndex,
								small_index_t endIndex);

		small_index_t*	tab_val;
		vaImageDataTyp*	line;
		edgePosition_t	epThresholdFactor;
		small_index_t	iMargin;
};
////////////////////////////////
//  Classe segment_LSQ    //
////////////////////////////////
class segment_LSQ: public segmentor
{
friend class segment_grooveModelLSQ;
friend class segment_seuilLocalLSQ;
public:
	segment_LSQ(acquiredRing*  _digitalizedImage, 
				int _derivSamplesNbr, 
				int toleranceFactor,
				float _derivePercentage,
				bool _useMiddleOfSlope);
	segment_LSQ(void){};
	virtual ~segment_LSQ(){};
	void specificSegment(large_index_t currentLineIndex, bool optimized = false);
	void finalize();

private:
	void iniLSQ(acquiredRing* _digitalizedImage, 
						 int _derivSamplesNbr, 
						 int toleranceFactor, 
						 float _derivePercentage, 
						 bool _useMiddleOfSlope);
	edgePosition_t Least_Square(edgePosition_t *a, edgePosition_t *b, int n);
	void Weighted_Least_Square(edgePosition_t *a, edgePosition_t *b,
								int n, float initialR); 
	void findLSQ(large_index_t currentLineIndex, small_index_t startIndex,
					small_index_t stopIndex, edgePosition_t *a, edgePosition_t *b);
	void findstartStopIndex(/*edgePosition_t*/ int* derivee,
						small_index_t minMaxPosition, 
						small_index_t *startIndex,
						small_index_t *stopIndex);
	edgePosition_t getXvalueFromLSQ(edgePosition_t y, edgePosition_t a, edgePosition_t b, short lastExtrema);

	int		derivSamplesNbr;	// nbr of points to compute the derivative
	int		tolerance;			// tolerance on the derivative to locate the edge
	float	derivePercentage;	// % of the derivative to define the region of interest of the transition 
	bool	bUseMiddleOfSlope;	// use the middle of the slope to detect the edge
	long	badLSQSlope;		// info and debugging
	long	goodLSQSlope;		// debugging
	long	lWLSQcounter;		// info and debugging

	// used for global memory allocation
	float*			residual;
	edgePosition_t*	W;
	short*			X;
	vaImageDataTyp*	Y;
	int				iDefaultTabSize;
};

///////////////////////////////////
//  Classe segment_grooveModelLSQ   //
///////////////////////////////////
class segment_grooveModelLSQ: public segment_LSQ, localisator_tool
{
public:
	segment_grooveModelLSQ(acquiredRing*  _digitalizedImage, 
				int _derivSamplesNbr, 
				int toleranceFactor,
				float _derivePercentage,
				bool _useMiddleOfSlope);
	virtual ~segment_grooveModelLSQ() {};
	void finalize();
	void specificSegment(large_index_t currentLineIndex, bool optimized = false);
	int findMinDerivative(int stopIndex, int startIndex);
	int findMaxDerivative(int startIndex, int stopIndex);
	short segmentInitialLine(st_line_info &line_val, 
									long startIndex, 
									long nbOfLines);
};

////////////////////////////////////////////////
//  Classe segment_grooveModelLocalThreshold  //
////////////////////////////////////////////////
class segment_grooveModelLocalThreshold: public segmentor, localisator_tool
{
public:
	segment_grooveModelLocalThreshold(acquiredRing*  _digitalizedImage, float _thresholdFactor);
	segment_grooveModelLocalThreshold(acquiredRing* _digitalizedImage, float _thresholdFactor, 
								int _localisatorSize);
	virtual ~segment_grooveModelLocalThreshold(){};

	void finalize();
	void specificSegment(large_index_t currentLineIndex, bool optimized = false);
	short segmentInitialLine(st_line_info &line_val, 
									long startIndex, 
									long nbOfLines);

    small_index_t getLocSize() const
    {
        return getLocalisatorSize();
    }

private:
	edgePosition_t		getLocalThreshold(edgePosition_t valMin, edgePosition_t valMax);

	float				fThresholdFactor;
};

#endif
