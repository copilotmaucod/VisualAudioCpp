/*********************************************************************
* Visual Audio Project
* Author: Sylvain Stotzer
*
* Function: computes statistics on a set of data
*           uses a sliding window of "nbOfValues" elements to compute 
*           the statistics.
**********************************************************************/

#include "statTool.h"
#include "va_last_h.h"  //BAPST
#include <math.h> //BAPST

statTool::statTool(int _size)
{
	initStatTool(_size);
}

void statTool::initStatTool(int _size)
{
	pValueArray=new edgePosition_t[_size];
	nbOfValues=_size;
	fInverseNbOfValue=1.0/nbOfValues;
	currentIndex=0;
	meanValue=0;
	sumOfSquares=0;
}

statTool::~statTool(void)
{
	delete[] pValueArray;
}

/*****************************************************************
addInitValue: add a new value to the set, used for initialization
******************************************************************/
void statTool::addInitValue(edgePosition_t newValue)
{
	pValueArray[currentIndex]=newValue;
	meanValue+=newValue*fInverseNbOfValue;
	sumOfSquares+=(newValue*newValue*fInverseNbOfValue);
	//increment with modulo on currentIndex, effcient implementation
	if(currentIndex==nbOfValues-1)
		currentIndex=0;
	else
		currentIndex++;
}

/*****************************************************************
addValue: add a new value to the set and removes the older value 
******************************************************************/
void statTool::addValue(edgePosition_t newValue)
{
	meanValue-=pValueArray[currentIndex]*fInverseNbOfValue;
	sumOfSquares-=(pValueArray[currentIndex]*pValueArray[currentIndex]*fInverseNbOfValue);
	addInitValue(newValue);
}

/*****************************************************************
completeValues: used to complete the set of values if it contains less than "nbOfValues" values
*****************************************************************/
void statTool::completeValues()
{

	int i=currentIndex;
	int myIndex=currentIndex;

	vaLog.PrintMsgWithID(Warning_StatToolNotEnoughValidLinesID_15);
	if(currentIndex==0)
	{
		vaLog.PrintMsgWithID(Error_EmptyStatToolID_108);
		exit(EXIT_FAILURE);
	}

	while(i<nbOfValues)
	{
		addInitValue(pValueArray[i-myIndex]);
		i++;
	}
}

/*****************************************************************
Access methods
*****************************************************************/
edgePosition_t statTool::getStd()
{
	if(sumOfSquares<meanValue*meanValue)
		return 0;

	return sqrt(sumOfSquares-meanValue*meanValue);
}

edgePosition_t statTool::getMean()
{
	return meanValue;
}
