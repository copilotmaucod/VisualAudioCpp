/***************************************************
*   Polynomial fitting subroutine encapsulation    *
* ------------------------------------------------ *
* Reference: BASIC Scientific Subroutines, Vol. II *
*   by F.R. Ruckdeschel, BYTE/McGRAWW-HILL, 1981.  *
*                                                  *
*               C++ version by J-P Moreau, Paris   *
*               adapted by Sylvain Stotzer, EIF    *
* ------------------------------------------------ *
*                                                  *
* LEAST SQUARES POLYNOMIAL FITTING                 *
*                                                  *
***************************************************/
#include <stdio.h>
#include <math.h>
#include "LMSTool.h"
#include "va_last_h.h"  //BAPST

LMSTool::LMSTool(int orderOfLMS)
{
	iStartIndex=1;
	iCurrentIndex=iStartIndex;

	LMSOrder=orderOfLMS;
	n1 = LMSOrder + 1;
}

LMSTool::LMSTool(int orderOfLMS, int _maxGapSize, int _nbOfData)
{
	iStartIndex=1;
	iCurrentIndex=iStartIndex;

	LMSOrder=orderOfLMS;
	n1 = LMSOrder + 1;

	iNbData=_nbOfData;
	iMaxGapSize=_maxGapSize;
}

LMSTool::~LMSTool()
{
/*	free(X);	free(Y);
	free(v);	free(a);
	free(b);	free(c);
	free(d);	free(c2);
	free(e);	free(f);
*/
}

/***********************
* Utility functions
***********************/
void LMSTool::setBaseIndex(int baseIndex)
{
	ibaseIndex=baseIndex;
}

void LMSTool::addNewPoint(int newX, edgePosition_t newY)
{
	X[iCurrentIndex]=newX-ibaseIndex;
	Y[iCurrentIndex]=newY;
	iCurrentIndex++;
	if (iCurrentIndex>iNbData)
		iCurrentIndex=iStartIndex;
}

int LMSTool::initLMS(edgePosition_t* dataArray, int baseIndex, int _nbOfData, long arraySize)
{
	int index=0;
	iCurrentIndex=iStartIndex;
	iNbData=_nbOfData;
	ibaseIndex=baseIndex;

	while (iCurrentIndex-iStartIndex<iNbData && index<arraySize)
	{
		if (dataArray[index]!=iWrongPixelValue)
		{
			X[iCurrentIndex]=index;
			Y[iCurrentIndex]=dataArray[index];
			iCurrentIndex++;
		}
		index++;
	}
	if(index>=arraySize)
		return 2*baseIndex;	// to stop the process
	return index;
}

// remove the data at index i
void LMSTool::removeIndex(int i)
{
	X[i]=X[iNbData];
	Y[i]=Y[iNbData];
	errors[i]=errors[iNbData];
	iNbData--;
}

// remove all data with an error bigger than e
// returns the number of removed points
int LMSTool::removeAllIndexWithErrorBiggerThan(float e)
{
	int		nbRemoved=0;
	int		i=1;

	while(i<=iNbData)
	{
		if(getError(i)>e)
		{
			removeIndex(i);
			nbRemoved++;
		}
		else
			i++;
	}
	return nbRemoved;
}
/******************
*  access methods
 ******************/

// returns the value of the computed coefficient between 1 and LMSOrder
double LMSTool::getCoefficient(int i)
{
	return c[i];
}

// returns the value of the fit at point i
double LMSTool::getFittedValue(int i)
{
	return v[i];
}

// returns the error at point i
double LMSTool::getError(int i)
{
	if(errors[i]>0)
		return errors[i];
	else
		return -errors[i];
}

// returns the error at point i
int LMSTool::getMaxErrorIndex()
{
	int		maxIndex=1;
	double	maxError=getError(maxIndex);

	for(int i=2; i<=iNbData; i++)
		if(getError(i)>maxError)
		{
			maxIndex=i;
			maxError=getError(i);
		}
	return maxIndex;
}

// returns the residual (difference between LMS and real points)
double LMSTool::getResidual()
{
	double	residual=0;

	for(int i=1; i<=iNbData; i++)
		residual+=getError(i);

	return residual;
}

// returns the standard deviation of the LMS fitting
double LMSTool::getStd()
{
	return vv;
}

// returns the computed value for the X given in parameter
double	LMSTool::computeValue(int xValue)
{
	xValue-=ibaseIndex;
	dResult=c[1]+xValue*c[2];
	dPowValue=xValue;
	for(int i=3; i< LMSOrder+1; i++)
	{
		dPowValue*=xValue;
		dResult+=dPowValue*c[i];
	}
	return dResult;
}

/****************************************************************
*         LEAST SQUARES POLYNOMIAL FITTING SUBROUTINE           *
* ------------------------------------------------------------- *
* This program least squares fits a polynomial to input data.   *
* forsythe orthogonal polynomials are used in the fitting.      *
* The number of data points is n.                               *
* The data is input to the subroutine in X[i], Y[i] pairs.      *
* The coefficients are returned in c[i],                        *
* the smoothed data is returned in v[i],                        *
* the order of the fit is specified by LMSOrder.                *
* The standard deviation of the fit is returned in d.           *
* There are two options available by use of the parameter e:    *
*  1. if e = 0, the fit is to order LMSOrder,                   *
*  2. if e > 0, the order of fit increases towards LMSOrder,    *
*     but will stop if the relative standard deviation does not *
*     decrease by more than e between successive fits.          *
* The order of the fit then obtained is l.                      *
****************************************************************/

void LMSTool::LSFitting()  {

// check if LMSOrder is still correct!!! ==n1-1 !!!
  iNbDataPlus1=iNbData+1;
  sqrtNbData = sqrt(iNbData);
  LMSOrder = n1-1;
  m=LMSOrder;

  v1 = 1e7;
  d1 = sqrtNbData; w = d1; f1 = d1; a1 = 0; c1 = 0; l = 0;
  // Initialize the arrays
  for (i = 1; i < n1+1; i++) {
    a[i] = 0; b[i] = 0; f[i] = 0;
  };
  for (i = 1; i < iNbDataPlus1; i++) {
    v[i] = 0; d[i] = 0;
    e[i] = 1 / w;
    a1 = a1 + X[i] * e[i] * e[i];
    c1 = c1 + Y[i] * e[i];
 }
  b[1] = 1 / f1; f[1] = b[1] * c1;
  for (i = 1; i < iNbDataPlus1; i++) {
    v[i] = v[i] + e[i] * c1;
  }
  LMSOrder = 1;
e0: // Save latest results
  for (i = 1; i < l+1; i++) c2[i] = c[i];
  l2 = l; v2 = v1; f2 = f1; a2 = a1; f1 = 0;
  for (i = 1; i < iNbDataPlus1; i++) {
    b1 = e[i];
    e[i] = (X[i] - a2) * e[i] - f2 * d[i];
    d[i] = b1;
    f1 = f1 + e[i] * e[i];
  }
  f1 = sqrt(f1);  a1 = 0;  c1 = 0;
  for (i = 1; i < iNbDataPlus1; i++)
  {
	  e[i] = e[i] / f1;
	  a1 = a1 + X[i] * e[i] * e[i];
	  c1 = c1 + e[i] * Y[i];
  }
  LMSOrder = LMSOrder + 1; i = 0;
e1: l = LMSOrder - i; b2 = b[l]; d1 = 0;
  if (l > 1)  d1 = b[l - 1];
  d1 = d1 - a2 * b[l] - f2 * a[l];
  b[l] = d1 / f1; a[l] = b2; i = i + 1;
  if (i != LMSOrder) goto e1;
  for (i = 1; i < iNbDataPlus1; i++)  v[i] = v[i] + e[i] * c1; 
  for (i = 1; i < n1+1; i++) {
    f[i] = f[i] + b[i] * c1;
    c[i] = f[i];
  }
  vv = 0;
  for (i = 1; i < iNbDataPlus1; i++)
  {
	  errors[i]=v[i] - Y[i];
	  vv = vv + errors[i] *errors[i];
  }
  //Note the division is by the number of degrees of freedom
  vv = sqrt(vv / (iNbData - l - 1)); l = LMSOrder;
  v1=vv;
 
 if (LMSOrder == n1) return;
  goto e0;
}
