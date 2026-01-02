/*********************************************************************
* Visual Audio Project
* Author: Sylvain Stotzer
*
* Function: computes statistics on a set of data
*           uses a sliding window of "nbOfValues" elements to compute 
*           the statistics.
**********************************************************************/

#ifndef STATTOOL
#define STATTOOL

#include "VisualAudio.h"

class statTool
{

private:
	edgePosition_t*		pValueArray;		// array of values
	int					nbOfValues;			// nb of values in the set
	float				fInverseNbOfValue; //	inverse of nbOfValues, used for computation
	int					currentIndex;		// current index in the set of data
	double				meanValue;
	double				sumOfSquares;		//	used for computation

public:
	statTool(){};
	statTool(int size);
	~statTool(void);

	void			initStatTool(int _size);

/*
statTool is organized as a sliding window, with following access methods

addInitValue: add a new value to the set, used for initialization
addValue: add a new value to the set and removes the older value 
completeValues: used to complete the set of values if it contains less than "nbOfValues" values
*/
	void			addValue(edgePosition_t newValue);
	void			addInitValue(edgePosition_t newValue);
	void			completeValues();
	edgePosition_t	getStd();	  //PRE: set is full
	edgePosition_t	getMean();	//PRE: set is full
};

#endif
