/*************************************************************
* Visual Audio Project
* Author: Sylvain Stotzer 
* File Name: VAPolynomialCorrector.cpp
*
* Function(s) name(s): traceCorrection
* Function: corrections	of the extracted edges, based on polynomial fitting
*           using several order least means squares approximation
**************************************************************/

#include "VAtraceCorrection.h"
#include <math.h> //BAPST
#include "va_last_h.h"  //BAPST

/*************************************************************
* function checkForSmallGaps()
* check for all the  gaps smaller than iMaxGapSize
* Conditions for correction:
*    - a gap must be smaller or equal than iMaxGapSize
*    - there must be at least iMinimumCorrectPixels
*      pixels (!=iWrongPixelValue) on both sides
**************************************************************/
long VA_TraceCorrection::checkForLongerGaps()
{
	return checkForSmallGaps(longGapsLMSInterpolator);
}
/*************************************************************
* function checkForSmallGaps()
* check for all the  gaps smaller than iMaxGapSize
* Conditions for correction:
*    - a gap must be smaller or equal than iMaxGapSize
*    - there must be at least iMinimumCorrectPixels
*      pixels (!=iWrongPixelValue) on both sides
**************************************************************/
long VA_TraceCorrection::checkForSmallGaps(LMSTool* LMSInterpolator)
{
	long	lInterpolatedPixels=0;

	for(int i=0; i<iNbEdges; i++)
	{
		lInterpolatedPixels+=checkForSmallGaps(LMSInterpolator, edgesArray[i], errorMap[i]);
	}
	return lInterpolatedPixels;
}
long VA_TraceCorrection::checkForSmallGaps(LMSTool* LMSInterpolator, 
										   edgePosition_t*	inputArray, 
										   edgePosition_t* errorArray)
{
	large_index_t	index=0, iFirstCorrectIndex=0, iLastCorrectIndex=0, iNextCorrectIndex, nbOfCorrectPixels;
	int				iCounter, i;
	//large_index_t	lNbOInterpolations=0;
	long			lInterpolatedPixels=0;
	// iMinimumCorrectPixels:	Nb of correct pixels on each side of the gap
	int				iMinimumCorrectPixels=LMSInterpolator->getNbData()/2;
	// iMaxGapSize:		max size of the gap
	int				iMaxGapSize=LMSInterpolator->getMaxGapSize();

	while(index<nb_samples)
	{
		// search the correct area before the gap
		while(index<nb_samples && errorArray[index]!=iWrongPixelValue)
			index++;
		nbOfCorrectPixels=index-iFirstCorrectIndex;

		iLastCorrectIndex=index-1;

		// advance in the gap
		while(index<nb_samples && errorArray[index]==iWrongPixelValue)
			index++;
		iFirstCorrectIndex=index;	// end of the gap=start of correct area

		if(iFirstCorrectIndex-iLastCorrectIndex-1<=iMaxGapSize 
			&& nbOfCorrectPixels>iMinimumCorrectPixels)
		{	// search the correct area after the gap
			iCounter=iMinimumCorrectPixels;
			iNextCorrectIndex=index;
			while(index<nb_samples && errorArray[index]!=iWrongPixelValue && iCounter>0)
			{
				index++;
				iCounter--;
			}

			// interpolate if everything is ok
			if(iCounter==0)
			{
				if(iLastCorrectIndex- iMinimumCorrectPixels >=0 &&
						iNextCorrectIndex+iMinimumCorrectPixels<nb_samples)
					interpolateSmallGaps(LMSInterpolator, iMinimumCorrectPixels, inputArray, iLastCorrectIndex, iNextCorrectIndex);

				for(i=iLastCorrectIndex; i<iNextCorrectIndex; i++)
					errorArray[i]=inputArray[i];
				lInterpolatedPixels+=iNextCorrectIndex-iLastCorrectIndex-1;
			}
		}
	}
	return lInterpolatedPixels;
}

/*************************************************************
* function interpolateSmallGaps()
* interpolate the gaps smaller than iMaxGapSize
**************************************************************/
void VA_TraceCorrection::interpolateSmallGaps(LMSTool* LMSInterpolator, 
												int iMinimumCorrectPixels,
												edgePosition_t*	inputArray,
												large_index_t		lLastIndex,
												large_index_t		lNextIndex)
{
	// les splines seraient pas mal non plus!!!
	int i;
	LMSInterpolator->setBaseIndex(lLastIndex-iMinimumCorrectPixels+1);
	for(i=0; i<iMinimumCorrectPixels; i++)
	{
	    LMSInterpolator->addNewPoint(lLastIndex-i, inputArray[lLastIndex-i]);
		LMSInterpolator->addNewPoint(lNextIndex+i, inputArray[lNextIndex+i]);
	}
	LMSInterpolator->LSFitting();
	for(i=lLastIndex+1; i<lNextIndex; i++)
	{
		inputArray[i]=LMSInterpolator->computeValue(i);
	}
}

/**************************************************************
* function checkFitting ()
* first pass algo: comparison with a linear fitting 
* iFitOrder:			order of the LMS
* iFitSize:				half size of the LMS
* fPointsTolerance:		tolerance for the points to accept in the LMS
* fReplacementTolerance:tolerance to accept or replace the observed point
**************************************************************/

long VA_TraceCorrection::checkFitting(int iFitOrder, int iFitSize,	float fPointsTolerance, float fReplacementTolerance)
{
	long impulses=0;
	LMSTool *LMSApprox = new LMSTool(iFitOrder, 0, 2*iFitSize+1);

	for(int i=0; i<iNbEdges; i++)
	{
		impulses+=checkFitting(edgesArray[i], errorMap[i], LMSApprox, iFitSize, fPointsTolerance, fReplacementTolerance);
	}
	delete LMSApprox;

	vaLog.Print(vaInfo, "Nb of polynomial corrections (size: %i , tol: %f / %f): %i     insufficients points in LSQ: %i\n",
				iFitSize, fPointsTolerance, fReplacementTolerance, impulses, lNbOfInsufficientLSQPoints);	//	DEBUG!!!!
	lNbOfInsufficientLSQPoints=0;
	return impulses;
}

long VA_TraceCorrection::checkFitting(edgePosition_t*	inputArray,	
									  edgePosition_t* errorArray,
									  LMSTool *LMSApprox,
									  int iFitSize,	
									  float fPointsTolerance, 
									  float fReplacementTolerance)
{
	int		index=0, startIndex=0, currentIndex=iFitSize;
	int		iBadPointsCounter;
	int		iLMSSize=2*iFitSize+1;
	int		iBadPointsTolerance=1+iLMSSize/2;
	double	val;
	long	maxEIndex=0;
	long	impuls=0;
	
	while(startIndex<nb_samples)
	{      
		if(errorArray[currentIndex]!=iWrongPixelValue)
		{
			index=LMSApprox->initLMS(&inputArray[startIndex], startIndex, iLMSSize, nb_samples-startIndex);
			if(index>=nb_samples)
			{	
				return impuls;
			}
			if(index>startIndex+iBadPointsTolerance+iLMSSize)
			{	// too many IWrong pixels => go ahead
				// go back until last IWrong to start next LMS fitting
				startIndex=index;
				while(errorArray[startIndex]!=iWrongPixelValue)
					startIndex--;
				currentIndex=startIndex+iFitSize;
			}
			else
			{	
				LMSApprox->LSFitting();
				iBadPointsCounter=0;
				// remove some bad points => kind of weighted fitting
				iBadPointsCounter=LMSApprox->removeAllIndexWithErrorBiggerThan(3*fPointsTolerance);
				LMSApprox->LSFitting();
				maxEIndex=LMSApprox->getMaxErrorIndex();
				while(LMSApprox->getError(maxEIndex)>fPointsTolerance && iBadPointsCounter < iBadPointsTolerance)
				{
					LMSApprox->removeIndex(LMSApprox->getMaxErrorIndex());
					LMSApprox->LSFitting();
					iBadPointsCounter++;
					maxEIndex=LMSApprox->getMaxErrorIndex();
				}
				if(iBadPointsCounter < iBadPointsTolerance)
				{
					val=LMSApprox->computeValue(currentIndex);
					if(fabs(val-inputArray[currentIndex])>fReplacementTolerance)
					{
						inputArray[currentIndex]=val;	// Directly replace by LSQ approx
						//inputArray[currentIndex]=iWrongPixelValue;
						//errorArray[currentIndex]=iWrongPixelValue;
						impuls++;
					}
				}
				else
					lNbOfInsufficientLSQPoints++;
			}
		}
		currentIndex++;
		startIndex++;
	}
	return impuls;		// should'nt be used: the funstion stops when 'index>=nb_samples'
}
