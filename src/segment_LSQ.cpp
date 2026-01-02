/********************************************************************************
Visual Audio Project
File Name: segment_LSQ.cpp	

Function: localize the edges by thresholding on the LMS linear fitting of the transition area
The edge is then localized on the LSQ fitting, either at the minimum or at the middle

Parameters:
digitalizedImage: acquired ring image 
derivSamplesNbr: size of the box function used for the derivative approximation	
toleranceFactor: tolerance to accept or reject an extremum of the derivative as being an edge
derivePercentage: facteur multiplicatif par rapport au min/max de la derivee. 
				All the neighboring points having an absolute value > than
				derivePercentage*minmax(derivee) will be used for the LMS computation
			    => when derivePercentage is large, there will be less points 
			    used for the LMS computation
			
		=> it is adviced to used a low derivative smoothing (= low derivSamplesNbr) with a small percentage
		=> or a large derivative smoothing (= large derivSamplesNbr) with a large percentage

useMiddleOfSlope:	if true: use the middlie of the slope to detect the edge position
 					if false: use the minimum between two traces to detect the edge position

Method: 
	1) localize the transitions with a derivative approximation
	2) LMS fitting of the transition
	3) edge detection on the middle or minimum (minimum grey level between 2 traces) of the LMS fitting
*********************************************************************************/

#include "Segmentor.h"
#include <math.h> //BAPST
#include "va_last_h.h"  //BAPST

segment_LSQ::segment_LSQ(acquiredRing* _digitalizedImage, 
						 int _derivSamplesNbr, 
						 int toleranceFactor, 
						 float _derivePercentage, 
						 bool _useMiddleOfSlope)
{
	iniLSQ(_digitalizedImage, _derivSamplesNbr, toleranceFactor, 
			_derivePercentage, _useMiddleOfSlope);
}

void segment_LSQ::iniLSQ(acquiredRing* _digitalizedImage, 
						 int _derivSamplesNbr, 
						 int toleranceFactor, 
						 float _derivePercentage, 
						 bool _useMiddleOfSlope)
{
	initSegmentor(_digitalizedImage);
	iDefaultTabSize=256;
	//derivee =new edgePosition_t[nbOfColumns];
	derivee = new int[nbOfColumns];
	derivSamplesNbr = _derivSamplesNbr;
	tolerance=toleranceFactor * derivSamplesNbr;//*2;
	derivePercentage = _derivePercentage;
	bUseMiddleOfSlope=_useMiddleOfSlope;
	badLSQSlope=0;	// pour info et debuggage
	goodLSQSlope=0;		//	DEBUG!!!
	vaParameters.setImageBorderLimit(2*derivSamplesNbr+5);
	lWLSQcounter=0;
	residual= new float[iDefaultTabSize];
	W = new edgePosition_t[iDefaultTabSize];
	X = new short[iDefaultTabSize];
	Y= new vaImageDataTyp[iDefaultTabSize];

}
void segment_LSQ::finalize()
{
	if (badLSQSlope>0)
		vaLog.PrintMsgWithID(Warning_BadLSQSlopesID_14, badLSQSlope);
	if(lWLSQcounter>0)
		vaLog.Print(vaInfo,"%i corrections by WLSQ\n", lWLSQcounter);

	delete[] derivee;
	delete[] X;
	delete[] Y;
	free(residual);
	free(W);
}

/*
3e version de segmentation avec les LSQ (moindres carrés)
*/

/**************************************************
*        Linear least squares subroutine          *
* ----------------------------------------------- *
* The input data set is X(m), Y(m). The number of *
* data points is n (n must be > 2). The returned  *
* parameters are: a,b, coefficients of equation   *
* Y = a + b X, and d, standard deviation of fit.  *
*                                                 *
* Returns the fiability estimate R [0, 1]         *
*
* with least squares solution:
*
* |n      sum(x)    | * |a|  = |sum(y)   |
* |sum(x) sum(x^2)  |   |b|  = |sum(y^2) |
* 
*        =
*  |n      a1|     *   |a|  = |b0|
*  |a1     a2|         |b|  = |b1|
*
**************************************************/
edgePosition_t segment_LSQ::Least_Square(edgePosition_t *a, edgePosition_t *b, int n)  
/*{
  edgePosition_t a1,a2,b0,b1,d,d1,d2,R,meanDiffs;
  int m;
  a1 = 0; a2 = 0; b0 = 0; b1 = 0; d2=0;
  for (m = 0; m < n; m++) {
    a1 = a1 + Y[m];
    a2 = a2 + Y[m] * Y[m];
    b0 = b0 + X[m];
    b1 = b1 + Y[m] * X[m];
  }
  a1 = a1 / n; a2 = a2 / n; b0 = b0 / n; b1 = b1 / n;
  d = a1 * a1 - a2;
  *b = a1 * b0 - b1; *b = d / (*b);
  *a = a1 * b1 - a2 * b0; *a = *a / (d / (*b));

  //  Evaluation of standard deviation d (unbiased estimate) 
  d = 0;meanDiffs=0;
  for (m = 0; m < n; m++) {
    d1 = Y[m] - *a - *b * X[m];
    d += d1 * d1;
	d2=Y[m]-b0;
	meanDiffs+=d2*d2;
  }
  d=sqrt(d);
  d2=sqrt(meanDiffs);
  R=1-(d/d2)*(d/d2);
  return R;
}
*/
{
  edgePosition_t a1,a2,b0,b1,d,d1,d2,R,meanDiffs;
  int m;
  a1 = 0; a2 = 0; b0 = 0; b1 = 0; d2=0;
  for (m = 0; m < n; m++) {
    a1 = a1 + X[m];
    a2 = a2 + X[m] * X[m];
    b0 = b0 + Y[m];
    b1 = b1 + Y[m] * X[m];
  }
  a1 = a1 / n; a2 = a2 / n; b0 = b0 / n; b1 = b1 / n;
  d = a1 * a1 - a2;
  *a = a1 * b1 - a2 * b0; *a = *a / d;
  *b = a1 * b0 - b1; *b = *b / d;
  //  Evaluation of standard deviation d (unbiased estimate) 
  d = 0;meanDiffs=0;
  for (m = 0; m < n; m++) {
    d1 = Y[m] - *a - *b * X[m];
    d += d1 * d1;
	d2=Y[m]-b0;
	meanDiffs+=d2*d2;
  }
  d=sqrt(d);
  d2=sqrt(meanDiffs);

  // d2 is the mean, d is the sum of the errors
  // SST= SSR + SSE
  // sum of squares = sum of squares due to regression - sum of squares due to (other) errors
  R=1-(d/d2)*(d/d2);
  return R;
}

/**************************************************
*    Weighted Linear least squares subroutine     *
* ----------------------------------------------- *
* The input data set is X(m), Y(m) 
* and the weights W(m). The number of    *
* data points is n (n must be > 2). The returned  *
* parameters are: a,b, coefficients of equation   *
* Y = a + b X, and d, standard deviation of fit.  *
**************************************************/
void segment_LSQ::Weighted_Least_Square(edgePosition_t *a, edgePosition_t *b, 
										int n, float initialR)  
{
  edgePosition_t a1,a2,b0,b1,d,d2,R, meanDiffs, sumW, maxValue;
  int m, maxIndex=0;
  int iterationCounter=0;
  R=0;
  int maxIteration=2;	// en plus de la taille du vecteur utilise pour le LSQ
  lWLSQcounter++;

  // weights initialisation
  for(m=0; m<n; m++)
	  W[m]=1;

  //bool miniR=false; //BAPST unused
  do
  {
	sumW=0;
	iterationCounter++;
	a1 = 0; a2 = 0; b0 = 0; b1 = 0; d2=0;
	for (m = 0; m < n; m++) {
		a1 = a1 + X[m] * W[m];
		a2 = a2 + X[m] * X[m] * W[m];
		b0 = b0 + Y[m] * W[m];
		b1 = b1 + Y[m] * X[m] * W[m];
		sumW+=W[m];
	}
	a1 = a1 / sumW; a2 = a2 / sumW; b0 = b0 / sumW; b1 = b1 / sumW;
	d = a1 * a1 - a2;
	*a = a1 * b1 - a2 * b0; *a = *a / d;
	*b = a1 * b0 - b1; *b = *b / d;
	d = 0;meanDiffs=0;
	for (m = 0; m < n; m++) {
		residual[m] = (Y[m] - *a - *b * X[m])* W[m];
		d += residual[m] * residual[m];
		meanDiffs+=(Y[m]-b0)*(Y[m]-b0)*W[m] * W[m];
	}
	d=sqrt(d);
	d2=sqrt(meanDiffs);
	if(d>0)
	{
		R=1-(d/d2)*(d/d2);
		maxValue=0;
		for(m=0; m<n; m++)
		{
			if(maxValue<fabs(residual[m]))
			{
				maxValue=fabs(residual[m]);
				maxIndex=m;
			}
		}
		W[maxIndex]*=1/(2+fabs(residual[maxIndex])/d);
	}
	else
		R=1.0;
//  printf("  R: %f\n", R);	 fflush(stdout);//DEBUG!!!
  }
  while(R<0.99 && iterationCounter<n+maxIteration);

//printf("Iterations: %i\n", iterationCounter); fflush(stdout);	//DEBUG!!!
  
  if(iterationCounter==n+maxIteration || R<initialR)
  {
	*a=0;
	*b=0;
	//Least_Square(a, b, n); // not stable => call Least_Square method
	lWLSQcounter--;
  }
}

/*%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
% function findLSQ
% defini les parametres a et b de l'approximation ax+b LSQ 
% entre startIndex et stopIndex
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%*/
void segment_LSQ::findLSQ(large_index_t currentLineIndex,
						  small_index_t startIndex,
						  small_index_t stopIndex,
						  edgePosition_t *a,
						  edgePosition_t *b)
{
	small_index_t SIZE = stopIndex - startIndex+1;
	float R;

	for(short i=0; i< SIZE; i++)
	{
		X[i]=startIndex+i;	// devrait etre inutile en fait....
		Y[i]=digitalizedImage->getPixel(currentLineIndex,startIndex+i);
	}

	if(SIZE>2)
	{
	  
	  R=Least_Square(a, b, SIZE);
	  if(R<0.99)
	  {
		  if(R>0.97 || (SIZE>4 && R>0.95))
		  {
			  Weighted_Least_Square(a,b,SIZE,R);
		  }
		  else
		  {
			  
			// if R<0.97, the LMS is undefined
			// the LMS value will be set as iWrongPixelValue and the counter 
			// badLSQSlope wil be incremented in method getXvalueFromLSQ
		  		*a=0;
				*b=0;
		  }
	  }

/*	  if (abs(*b)<3)
		  printf("%i:  a: %f, b: %f\n", currentLineIndex, *a, *b); fflush(stdout);
*/		
	//Least_Square(a, b, SIZE);
	}
	else
	{
		if(SIZE==1)	
		{
		// if SIZE == 1, LMS is undefined
		// the LMS value will be set as iWrongPixelValue and the counter 
		// badLSQSlope wil be incremented in method getXvalueFromLSQ
			*a=0;
			*b=0;
		}
		else		// si taille == 2, il y a une autre erreur
		{
		//	*b=(Y[1]-Y[0])/(X[1]-X[0]);
		//	*a=Y[1]-*b*X[1];

		// the LMS value will be set as iWrongPixelValue and the counter 
		// badLSQSlope wil be incremented in method getXvalueFromLSQ
			*a=0;
			*b=0;
		}
	}
}

/*%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
% function findstartStopIndex
% defini les points a utiliser pour l'approximation LSQ autour du minMaxPosition
% valeurs retournees: les bornes startIndex et stopIndex
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%*/

void segment_LSQ::findstartStopIndex(/*edgePosition_t*/ int*	derivee,
						  small_index_t minMaxPosition,
						  small_index_t *startIndex,
						  small_index_t *stopIndex)
{
	small_index_t j = minMaxPosition - 1;
    edgePosition_t tolerance = fabs(derivee[minMaxPosition] * derivePercentage);
    // while (j >=0 && fabs(derivee[j])>tolerance)
    // BAPST : the unsigned j is always >=0  !!!!!!
    while (j >0 && fabs(derivee[j])>tolerance)
        j=j-1;
  
	*startIndex=j+1;
	j=minMaxPosition+1;
    while (j < nbOfColumns && fabs(derivee[j])>tolerance)
	{
        j=j+1;
	}
	*stopIndex =j-1;
	if((*stopIndex)-(*startIndex)+1>iDefaultTabSize)
	{
	//	printf("pas normal...(%i, %i) avec derivee: (%i, %f)\n", 
	//		*startIndex, *stopIndex,minMaxPosition, derivee[minMaxPosition]); fflush(stdout);//DEBUG!!!!
		(*startIndex)=minMaxPosition;
		(*stopIndex)=minMaxPosition;
	}
}

/*%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
% function getXvalueFromLSQ
% calcule la transition en faisant l'intersection de la droite de 
% pente nulle passant par Y = a + b X
% (point le plus bas de l'intersillon) et de l'approximation par LSQ 
% des pentes de transition sillon/intersillon
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%*/
edgePosition_t segment_LSQ::getXvalueFromLSQ(edgePosition_t y, edgePosition_t a, edgePosition_t b, 
									short lastExtrema)
{
	edgePosition_t x;
	if (fabs(b)< 1)
	{
	    badLSQSlope++;
		return iWrongPixelValue;//lastExtrema;	
		// iWrongPixelValue		=>	 post-treatment		
		// lastExtrema			=>	approximative value 
	}
	else
		x=(y - a)/b; //	x=(y-c2)/c1;
    if(x<1)
        x=iWrongPixelValue;//lastExtrema;
	if (x>=nbOfColumns) 
		x=iWrongPixelValue;//lastExtrema;
	
	goodLSQSlope++;	//	DEBUG!!!

return x;
}

void segment_LSQ::specificSegment(large_index_t currentLineIndex, bool optimized)
{
	small_index_t j=0;

	bool searchMax=true;
	bool search2eMin=false;

	short yMin=0, yMax=0; //BAPST initialization
  short lastMin=derivSamplesNbr;
  short lastMax=derivSamplesNbr;
  bool LastMinExists=false;
	edgePosition_t aMin, aMax, bMin, bMax;	// coefficients de la LSQ pour les pentes
	small_index_t startIndex=0;//BAPST initialization
	small_index_t stopIndex=0; //BAPST initialization

	computeLineDerivative(derivee, currentLineIndex, derivSamplesNbr);
	for (j = derivSamplesNbr+1; j<nbOfColumns-derivSamplesNbr;j++)
	{
		if(searchMax)
		{	//	recherche d'un maximum de la derivee
		
			// Time Optimization loop!
			while(j+iPixIncrement<nbOfColumns && 
				(derivee[j+iPixIncrement]>derivee[j-1]+32))
				j+=iPixIncrement;

			if (derivee[j]<derivee[j-1]) {
				if(derivee[j-1] > tolerance)
				{   // Maximum local de la dérivée => transition intersillon/sillon
					searchMax=false;
					
					lastMax=j-1;
					yMin = findMin(currentLineIndex, lastMin, lastMax);
					if(LastMinExists)
					{
						findstartStopIndex(derivee, lastMin, &startIndex, &stopIndex);
						findLSQ(currentLineIndex, startIndex, stopIndex, &aMin, &bMin);

						if(bUseMiddleOfSlope)
						{
							tab_edge_tmp[num_edge].stop=getXvalueFromLSQ((yMax+yMin)/2.0, aMin, 
													bMin, lastMin);
						}
						else
							tab_edge_tmp[num_edge].stop=getXvalueFromLSQ(yMin, aMin, 
													bMin, lastMin);
					}
					findstartStopIndex(derivee, lastMax, &startIndex, &stopIndex);
					findLSQ(currentLineIndex, startIndex, stopIndex, &aMax, &bMax);
				}
				else
				{	// maximum qui ne satisfait pas la tolerance
					if(LastMinExists)
					{
						searchMax=false;
						search2eMin=true;
					}
				}
			}
		}
		else
		{	//  Minimum local de la dérivée => transition sillon/intersillon
			// Time Optimization loop!
			while(j+iPixIncrement<nbOfColumns && 
				(derivee[j+iPixIncrement]<derivee[j-1]-32))
				j+=iPixIncrement;
			
			if (derivee[j]>derivee[j-1])
			{
				if(derivee[j-1] < -tolerance)
				{	// min found
					searchMax=true;

					lastMin = j-1;
					yMax = findMax(currentLineIndex, lastMax, lastMin);

					if(!search2eMin)
					{
						num_edge++;

						if(bUseMiddleOfSlope)
						{
							tab_edge_tmp[num_edge].start=getXvalueFromLSQ((yMax+yMin)/2.0, aMax, 
												bMax, lastMax);
						}
						else
							tab_edge_tmp[num_edge].start=getXvalueFromLSQ(yMin, aMax, 
												bMax, lastMax);

						if(LastMinExists)
						{
							if(tab_edge_tmp[num_edge].start<tab_edge_tmp[num_edge-1].stop)
								num_edge--;
						}
						else
							LastMinExists=true;
					}
				}
				else
				{	
					//  min qui ne satisfait pas la tolerance 
					//  => recherche au max si on avait deja un min
					if(search2eMin)
					{
						searchMax=true;
					}
				}
				search2eMin=false;
			}
		}
	}
	if(searchMax && LastMinExists)
	{						
		if(bUseMiddleOfSlope)
		{
			tab_edge_tmp[num_edge].stop=getXvalueFromLSQ((yMax+yMin)/2.0, aMin, 
									bMin, lastMin);
			if(tab_edge_tmp[num_edge].stop<startIndex ||
						tab_edge_tmp[num_edge].stop>stopIndex)
				tab_edge_tmp[num_edge].stop=lastMin;
		}
		else
			tab_edge_tmp[num_edge].stop=getXvalueFromLSQ(yMin, aMin, 
									bMin, lastMin);
	}
	else if(search2eMin && LastMinExists)
	{
		num_edge--;
	}
}
