/*************************************************************************
* Visual Audio Project
* Sylvain Stotzer
* Ecole d'Ingenieurs Fribourg 2005
* Function: Encapsulation of a least mean square fitting tool
*           the order of the fitting is defined in the constructor 
*           by the parameter orderOfLMS
**************************************************************************/
#ifndef LMSTOOL
#define LMSTOOL 

#include "VisualAudio.h"

#define DEFAULTSIZE 202

typedef double TAB[DEFAULTSIZE+1];

class LMSTool
{
public:
	LMSTool(int orderOfLMS);
	LMSTool(int orderOfLMS, int _maxGapSize, int _nbOfData);
	~LMSTool(void);

	void	LSFitting();
	void	setBaseIndex(int baseIndex);
	void	addNewPoint(int newX, edgePosition_t newY);
	int		initLMS(edgePosition_t* dataArray, int baseIndex, int _nbOfData, long arraySize);
	void	removeIndex(int i);
	int		removeAllIndexWithErrorBiggerThan(float e);

	double	getCoefficient(int i);
	double	getFittedValue(int i);
	double	getError(int i);
	double	getStd();
	double	computeValue(int xValue);
	double	getResidual();
	int		getMaxErrorIndex();

	int		getNbData(){return iNbData;};
	int		getMaxGapSize(){return iMaxGapSize;};

private:

	int		i,l,l2,n1,LMSOrder;
	double	vv;
	int		ibaseIndex, iStartIndex, iCurrentIndex, iNbData, iNbDataPlus1, iMaxGapSize;
	double	a1,a2,b1,b2,c1,d1,f1,f2,v1,v2,w, sqrtNbData;
	int		m;
	double	dResult,dPowValue;
	TAB		X,Y,v,a,b,c,d,c2,e,f,errors; 
};
 
#endif
