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

#ifndef DIFFTOOL
#define DIFFTOOL

#include "VisualAudio.h"

class vaDiffTool
{

protected:
	edgePosition_t*		pValueArray;
	int					nb_samples;

public:
	virtual ~vaDiffTool(void);

	virtual edgePosition_t	getDiff(large_index_t currentPos)=0; // PRE: isDerivable() is true
	virtual	bool			isDerivable(large_index_t currentPos)=0; // check if it is derivable (no iWrongPixelValue)
};


class diffFirstOrder: public vaDiffTool
{
public:
	diffFirstOrder(edgePosition_t* _pValueArray, large_index_t _size);
	edgePosition_t	getDiff(large_index_t currentPos);
	bool			isDerivable(large_index_t currentPos);
};

class diffSecondOrder: public vaDiffTool
{
public:
	diffSecondOrder(edgePosition_t* _pValueArray, large_index_t _size);
	edgePosition_t	getDiff(large_index_t currentPos);
	bool			isDerivable(large_index_t currentPos);
};

#endif
