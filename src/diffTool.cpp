/********************************************************************
Visual Audio Project
Aujthor:  Sylvain Stotzer
Ecole d'Ingenieurs Fribourg 2004

Function: tool to compute the derivative approximation of a sample
		  This tool is used for the impulses detection and signal correction

Two subclasses: 
 - diffFirstOrder for the first derivative
 -diffSecondOrder for second order derivative
********************************************************************/
#include "diffTool.h"
#include "va_last_h.h"  //BAPST

vaDiffTool::~vaDiffTool(void)
{
	pValueArray=NULL;
}

/**********************************
diffFirstOrder
***********************************/
diffFirstOrder::diffFirstOrder(edgePosition_t* _pValueArray, large_index_t _size)
{
	pValueArray=_pValueArray;
	nb_samples=_size;
}

// getDiff: returns the derivative approximation
//          PRE: isDerivable() is true
edgePosition_t	diffFirstOrder::getDiff(large_index_t currentPos)
{
	return pValueArray[currentPos]-pValueArray[currentPos-1];
}

bool diffFirstOrder::isDerivable(large_index_t currentPos)
{
	return pValueArray[currentPos]!=iWrongPixelValue 
		&& pValueArray[currentPos-1]!=iWrongPixelValue;
}

/**********************************
diffSecondOrder
***********************************/
diffSecondOrder::diffSecondOrder(edgePosition_t* _pValueArray, large_index_t _size)
{
	pValueArray=_pValueArray;
	nb_samples=_size;
}

// getDiff: returns the derivative approximation
//          PRE: isDerivable() is true
edgePosition_t	diffSecondOrder::getDiff(large_index_t currentPos)
{
	return pValueArray[currentPos+1]-pValueArray[currentPos]
		+pValueArray[currentPos-1]-pValueArray[currentPos];
}

bool diffSecondOrder::isDerivable(large_index_t currentPos)
{
	return currentPos<nb_samples-1 && currentPos>0
		&& pValueArray[currentPos]!=iWrongPixelValue 
		&& pValueArray[currentPos-1]!=iWrongPixelValue
		&& pValueArray[currentPos+1]!=iWrongPixelValue;
}
