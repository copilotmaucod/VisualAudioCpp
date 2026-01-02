/*******************************************************************
Visual Audio Project

File Name: localisator_tool.cpp
provides a smoothed derivative approximation of a given line
and the iterative methods to access the extremums
*******************************************************************/ 

#include "Segmentor.h"
#include "va_last_h.h"  //BAPST

localisator_tool::localisator_tool()
{
	//default values
	iLocalisatorTolerance=5;
	fLocalisatorFactor=0.5f;

	if(vaParameters.getMinimumGrooveSpacing()>0)
		iLocalisatorSize=(small_index_t)(
		       fLocalisatorFactor*vaParameters.getMinimumGrooveSpacing());	// will be adaptively defined in initLocalisatorWithFirstLines
	else
		iLocalisatorSize=40*vaParameters.getScaleFactor()/vaScale10x;	// will be adaptively defined in initLocalisatorWithFirstLines

	iLocalisatorTolerance=2*iLocalisatorSize;
}

localisator_tool::~localisator_tool(){}

void localisator_tool::finalizeLocalisator()
{
	delete[] localisator;
	delete[] minTab;
	delete[] maxTab;
}

/***************************************************************
* init methods
* with one param: nbOfColumns, 
*				automatic param definition
*				needs a call to initLocalisatorWithFirstLines 
* with two params: nbOfColumns, _iLocalisatorSize
*				fixed param definition
*				NO need to call initLocalisatorWithFirstLines 
* with two params: nbOfColumns, _fLocalisatorFactor
*				automatic param definition
*				needs a call to initLocalisatorWithFirstLines 
****************************************************************/
void localisator_tool::initLocalisator(small_index_t nbOfColumns)
{
	initTabs(nbOfColumns);
}

void localisator_tool::initLocalisator(small_index_t nbOfColumns, 
									   int _iLocalisatorSize)
{
	iLocalisatorSize=_iLocalisatorSize;
	iLocalisatorTolerance=5*iLocalisatorSize;
	bFixedLocalisatorValues=true;
	initTabs(nbOfColumns);
	vaParameters.setImageBorderLimit(iLocalisatorSize+5);
}

void localisator_tool::initLocalisator(small_index_t nbOfColumns, 
									   float _fLocalisatorFactor)
{
	fLocalisatorFactor = _fLocalisatorFactor;
	initTabs(nbOfColumns);
}
/***************************
initTabs: inits the arrays
*****************************/
void localisator_tool::initTabs(small_index_t nbOfColumns)
{
	//localisator=new edgePosition_t[nbOfColumns];
    localisator = new int[nbOfColumns];
	minTab=new short[nbOfColumns/4];
	maxTab=new short[nbOfColumns/4];
	iLocalisatorMaxIndex=nbOfColumns-iLocalisatorSize-1;
}

int localisator_tool::getLocalisatorNextMin(int currentIndex)
{
	while(localisator[currentIndex+1]>=localisator[currentIndex] && currentIndex<iLocalisatorMaxIndex)
		currentIndex++;

	while(currentIndex<iLocalisatorMaxIndex)
	{
		if(localisator[currentIndex+1]>localisator[currentIndex] && localisator[currentIndex]<-iLocalisatorTolerance)
		{
			return currentIndex;
		}
		currentIndex++;
	}
	return iLocalisatorMaxIndex;
}

int localisator_tool::getLocalisatorNextMax(int currentIndex)
{
	while(localisator[currentIndex+1]<=localisator[currentIndex] && currentIndex<iLocalisatorMaxIndex)
		currentIndex++;

	while(currentIndex<iLocalisatorMaxIndex)
	{
		if(localisator[currentIndex+1]<localisator[currentIndex] && localisator[currentIndex]>iLocalisatorTolerance)
		{
			return currentIndex;
		}
		currentIndex++;
	}
	return iLocalisatorMaxIndex;
}

void localisator_tool::initLocalisatorWithFirstLines(st_line_info &line_val, 
									long startIndex, 
									long nbOfLines)
{
	int			iNbOfTraces=-1;
	int			iSumOfsizes=0;
	int			lastMax=0, lastMin=0;
		
	while(lastMin<iLocalisatorMaxIndex)
	{
		iSumOfsizes+=lastMin-lastMax;
		iNbOfTraces++;
		lastMax=getLocalisatorNextMax(lastMin+1);
		lastMin=getLocalisatorNextMin(lastMax+1);
	}
	if(iNbOfTraces>0)
	{
        iLocalisatorSize=(small_index_t)(fLocalisatorFactor*iSumOfsizes/iNbOfTraces);
		iLocalisatorTolerance=5*iLocalisatorSize;
		vaLog.Print(vaDebug,"Estimated average size of trace: %i\n", iSumOfsizes/iNbOfTraces);
	}
	else
	{
		vaLog.Print(vaDebug,"Could not estimate the size of the traces\n");
		iLocalisatorTolerance*=iLocalisatorSize;
	}
	vaParameters.setImageBorderLimit(iLocalisatorSize+5);
}

/*%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
% function localiseMinMax
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%*/

int localisator_tool::localiseMinMax()
{
	//small_index_t	iCurrentPixelIndex=0;
	short			xMin=1, xMax=1;
	int				iNbOftraces=0;
	int				nextMax, nextMin;

	while(xMin<iLocalisatorMaxIndex)
	{
		maxTab[iNbOftraces]=xMax;
		minTab[iNbOftraces]=xMin;
		iNbOftraces++;
		xMax=getLocalisatorNextMax(xMin+1);
		xMin=getLocalisatorNextMin(xMax+1);
		
		if(iLocalisatorMaxIndex!=xMin)
		{
			if(localisator[xMin]+localisator[xMax]>iLocalisatorSize*100)	// => abs((localisator(min)) trop petite
			{
				nextMax=getLocalisatorNextMax(xMin+1);
				nextMin=getLocalisatorNextMin(xMin+1);
				if(nextMin<nextMax)
				{	
					xMin=nextMin;
				}
			}
					
			if(localisator[xMin]+localisator[xMax]<-iLocalisatorSize*100)	// => localisator(max) trop petit
			{
				nextMax=getLocalisatorNextMax(xMax+1);
				if(nextMax<xMin)
				{	
					xMax=nextMax;
				}
			}
		}
	}
	maxTab[iNbOftraces]=vaParameters.getPxlPerLine()-1;	// to compute the minimum between
	minTab[iNbOftraces]=vaParameters.getPxlPerLine()-1;	// the last trace and the end of line
	return iNbOftraces;
}
