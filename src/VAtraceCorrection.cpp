/********************************************************
Visual Audio Project
Sylvain Stotzer
File Name: trace_correction.cpp

Function: correction of the trace edges. Correct the impulses
by different means.

********************************************************/

#include <stdio.h>
#include "VAtraceCorrection.h"
#include "VAring.h"
#include <math.h> //BAPST
#include "va_last_h.h"  //BAPST

#define MINIMUMSTD 0.1

void VA_TraceCorrection::initTraceCorrection()
{
	lNbOfImpuls = 0;
	lNbOfDuplicatedPixels = 0;
	lNbOfInterpolatedPixels = 0;
	lNbOfLargeImpulsCorrection=0;
	lNbOfInsufficientLSQPoints=0;
	oldBackIndex=0;
	oldFutureIndex=0;

	int iMinimumCorrectPixels=10;	// this defines the small gaps as 10 and surroundings as 10

	singlePixelsLMSInterpolator = new LMSTool(2, 2, 4);
	smallGapsLMSInterpolator = new LMSTool(2, iMinimumCorrectPixels, 2*iMinimumCorrectPixels);
	longGapsLMSInterpolator = new LMSTool(vaParameters.largerOrderInterpolation(), vaParameters.largerOrderInterpolationGapSize(), 
							vaParameters.largerOrderInterpolationGapSize()*2*vaParameters.largerOrderInterpolation());

	for(int i=0; i<4; i++)
	{
		errorMap[i] = NULL;
	}
	initErrorMap();
}

/******************************************************************************
correctionScenario: sequence of correction operations
*******************************************************************************/
void VA_TraceCorrection::correctionScenario()
{
	initTraceCorrection();

	float fSF=vaParameters.getScaleFactor()*1.0/vaScale10x;	//	Scale Factor: depends on the optics
	int iTimeFactor=1;		// time factor: depends on the image sampling freq
	if(vaParameters.getTheoreticalLinesPerRing()==va130K)
		iTimeFactor=2;
	
	printf("\r----- Start impuls correction"); fflush(stdout);
	
	lNbOfInterpolatedPixels+=checkForSmallGaps(singlePixelsLMSInterpolator);

	extendWrongArea(iTimeFactor+1);

	lNbOfInterpolatedPixels+=checkForSmallGaps(smallGapsLMSInterpolator);


	switch (vaParameters.LMSDenoising())
	{
	case 5:
		checkFitting(2, iTimeFactor*3, 2*fSF, fSF);
		checkFitting(2, iTimeFactor*10, 2*fSF, fSF);
		checkFitting(2, iTimeFactor*30, 3*fSF, 2*fSF);
		break;
	case 4:
		checkFitting(4, iTimeFactor*8, fSF, 0);
		break;
	case 3:
		checkFitting(4, iTimeFactor*10, 2*fSF, fSF);
		break;
	case 2:
		checkFitting(2, iTimeFactor*5, 2*fSF, 0);
		break;
	case 1:
		checkFitting(2, iTimeFactor*4, 2*fSF, fSF);
		break;
	}

	if(vaParameters.nbOfDenoiseIteration()<1)
		correctWrongPixels(true, true);	// (true, true) means: compute statistics 
										// and duplicate pixels if parametrized
	else
	{
		for(int i=0; i<vaParameters.nbOfDenoiseIteration();i++)
		{
			if(i>0)
				initErrorMap();
			
			lNbOfImpuls+=checkImpuls(false); // false: use second derivative

			if(vaParameters.derivativeDenoising()>0)// to define all points for the derivative computation
				correctWrongPixels(false, false);

			if(vaParameters.derivativeDenoising()>4)
				lNbOfImpuls+=meanDerivativeCorrection(iTimeFactor*15);
			if(vaParameters.derivativeDenoising()>3)
				lNbOfImpuls+=meanDerivativeCorrection(iTimeFactor*12);
			if(vaParameters.derivativeDenoising()>2)
				lNbOfImpuls+=meanDerivativeCorrection(iTimeFactor*9);
			if(vaParameters.derivativeDenoising()>1)
				lNbOfImpuls+=meanDerivativeCorrection(iTimeFactor*6);
			if(vaParameters.derivativeDenoising()>0)
				lNbOfImpuls+=meanDerivativeCorrection(iTimeFactor*3);

			correctWrongPixels(i==vaParameters.nbOfDenoiseIteration()-1, i==vaParameters.nbOfDenoiseIteration()-1);	// true means: compute statistics, false means: no statistics
		}
	}

	printf("\b\b\b\b\r----- End impuls correction    "); fflush(stdout);
}
/******************************************************************************
traceCorrection:Effectue la correction des erreurs de Edge Detection
edge:	I	tableau des points extraits pour chaque frontiere
nb_samples:	la taille des tableaux representant chaque frontiere
			(pour eviter le depassement de tableau!)
*******************************************************************************/
void VA_TraceCorrection::traceCorrection(edgePosition_t*	edge_topExtern,
										edgePosition_t*		edge_topIntern,
										edgePosition_t*		edge_bottomExtern,
										edgePosition_t*		edge_bottomIntern,
										large_index_t		_nb_samples)
{
	nb_samples=_nb_samples;
	iNbEdges=4;
	edgesArray[topExternEdge] = edge_topExtern;
	edgesArray[topInternEdge] = edge_topIntern;
	edgesArray[bottomExternEdge] = edge_bottomExtern;
	edgesArray[bottomInternEdge] = edge_bottomIntern;

	correctionScenario();

	freeMemory();
}

void VA_TraceCorrection::traceCorrection(edgePosition_t*	edge_topExtern,
										edgePosition_t*		edge_topIntern,
										large_index_t		_nb_samples)
{
	nb_samples=_nb_samples;
	iNbEdges=2;
	edgesArray[topExternEdge] = edge_topExtern;
	edgesArray[topInternEdge] = edge_topIntern;

	correctionScenario();

	freeMemory();
}
/*************************************************************
* function freeMemory()
* defini les errormpas.
* PRE: edgesArray et nb_samples sont deja definis
**************************************************************/
void VA_TraceCorrection::freeMemory()
{
	delete(smallGapsLMSInterpolator);
	delete(longGapsLMSInterpolator);
	delete(singlePixelsLMSInterpolator);
	
	for(int i=0; i<iNbEdges; i++)
	{
		if(errorMap[i])
		{			
			delete [] errorMap[i];
			errorMap[i]=NULL;
		}
	}
}

/*************************************************************
* function initErrorMap()
* defini les errormpas.
* PRE: edgesArray et nb_samples sont deja definis
**************************************************************/
void VA_TraceCorrection::initErrorMap()
{
	for(int i=0; i<iNbEdges; i++)
	{
		if(!errorMap[i])
			errorMap[i] = new edgePosition_t[nb_samples];
		memcpy(errorMap[i], edgesArray[i], nb_samples*sizeof(edgePosition_t));
	}
}

/*************************************************************
* function extendWrongArea()
* extend the iWrongPixel area by iNbPix before and after each
* wrong area. These surrounding pixels are considered as not fully correct
**************************************************************/
void VA_TraceCorrection::extendWrongArea(int iNbPix)
{
	for(int i=0; i<iNbEdges; i++)
		extendWrongArea(errorMap[i], iNbPix);
}

void VA_TraceCorrection::extendWrongArea(edgePosition_t* inputArray, int iNbPix)
{
	long j, i=iNbPix+1;
	long maxVal=nb_samples-iNbPix-1;
	long lLastWrongIndex=0;

	while (i<maxVal)
	{
		// search for start of wrong area
		if(inputArray[i]==iWrongPixelValue)
		{
			if(i-lLastWrongIndex<2*iNbPix)
			{
				// remove small area of correct pixels (area smaller thant 2*iNbPix)
				j=i-1;
				while(j>lLastWrongIndex)
				{	inputArray[j]=iWrongPixelValue;
					j--;
				}
			}
			else
			{					
				for(j=1; j<=iNbPix;j++)
					inputArray[i-j]=iWrongPixelValue;
			}
			i++;
			// search for end of wrong area
			while (i<maxVal && inputArray[i]==iWrongPixelValue)
				i++;
			for(j=0; j<iNbPix;j++)
				inputArray[i+j]=iWrongPixelValue;
			i+=iNbPix;
			lLastWrongIndex=i-1;
		}
		else
			i++;
	}
}

/*************************************************************
* function interpolateWrongPixels()
* corrige tous les points marques commme iWrongPixelValue
* retourne le nombre de pixels interpoles
**************************************************************/
long VA_TraceCorrection::interpolateWrongPixels(edgePosition_t*	inputArray,
												edgePosition_t* errorArray,
												edgePosition_t  valueFromLastRing)
{
	long			nbInterpoledPix=0;
	large_index_t	j=0;
	long			startInterpolIndex=0;	// beginning of interpolation area
	large_index_t	stopInterpolIndex;	// end of interpolation area
	large_index_t	nextValidIndex;
	edgePosition_t	startValue=0;
	edgePosition_t	slope=0;

	while(j<nb_samples)
	{
		if(errorArray[j]!=iWrongPixelValue)
			j++;
		else
		{
			if(j>0)
				startInterpolIndex=j-1;
			while(j<nb_samples && errorArray[j]==iWrongPixelValue)
				j++;
			stopInterpolIndex=j;
			if (j==nb_samples)
			{
			
				if(vaParameters.readFromInnerToOuter() && !vaParameters.isStartRing())
				{
					// Debut de frontiere non valide pour un anneau >0
					// => on prend le dernier echantillon du dernier anneau
					slope = (valueFromLastRing-inputArray[startInterpolIndex])
						/ (nb_samples-startInterpolIndex);
					startValue=inputArray[startInterpolIndex];
					stopInterpolIndex=nb_samples;					
				}
				else
				{	// pour la fin de l'anneau: extrapolation 
					// => on prend la pente avec un echantillon valide passe
					// c'est pas genial, mais bon.... // DEBUG!!!
					if(startInterpolIndex>20)
					{
						nextValidIndex = startInterpolIndex-20;
						while(nextValidIndex>0 
									&& errorArray[nextValidIndex] == iWrongPixelValue)
							nextValidIndex--;
						slope = 0;
						startValue= inputArray[startInterpolIndex];
					}
					else
					{
						// means: j==nb_samples && startInterpolIndex<20
						// this case should never happend... 
						startValue=0;
						slope=0;
					}
				}
			}
			else
			{
				if(startInterpolIndex<1)
				{
					if(!vaParameters.readFromInnerToOuter() && !vaParameters.isStartRing())
					{
						// Debut de frontiere non valide pour un anneau >0
						// => on prend le dernier echantillon du dernier anneau
						slope = (inputArray[stopInterpolIndex]-valueFromLastRing)
							/ (stopInterpolIndex+1);
						startValue=valueFromLastRing;
						startInterpolIndex=-1;
					}
					else
					{
						for(long i=0; i<stopInterpolIndex; i++)
						{
							inputArray[i]=inputArray[stopInterpolIndex];
						}
						nbInterpoledPix+=stopInterpolIndex;
						startInterpolIndex=stopInterpolIndex; // to avoid interpolation
					}
				}
				else
				{
					slope = (inputArray[stopInterpolIndex]-inputArray[startInterpolIndex])
								/ (stopInterpolIndex-startInterpolIndex);
					startValue= inputArray[startInterpolIndex];
				}
			}
			interpolatePixels(inputArray, startInterpolIndex, startValue,	
						stopInterpolIndex-startInterpolIndex, slope);
				nbInterpoledPix+=stopInterpolIndex-startInterpolIndex;
		}
	}
	return nbInterpoledPix;
}

/*************************************************************
* function correctWrongPixels()
* correct the wrong pixels either by interpolation or by duplication (if parametrized)
* param:
* computeStatistics: compute the pixels statistics
* correctWithDuplication: apply duplicate (last step of correction)
**************************************************************/
void VA_TraceCorrection::correctWrongPixels(bool computeStatistics, bool correctWithDuplication)
{
	long interpols=0, duplics=0;

	interpols+=checkForSmallGaps(smallGapsLMSInterpolator);
	if (correctWithDuplication && vaParameters.useChannelsCopyCorrection() && !vaParameters.isStereo()) 
	{
		if(iNbEdges==2)
		{
			duplics+=duplicateEdges(edgesArray[topExternEdge], errorMap[topExternEdge], 
				edgesArray[topInternEdge], errorMap[topInternEdge]);
		}

		if(iNbEdges==4)
		{
			duplics+=duplicateEdges(edgesArray[topExternEdge], errorMap[topExternEdge], 
				edgesArray[bottomInternEdge], errorMap[bottomInternEdge]);
			duplics+=duplicateEdges(edgesArray[topInternEdge], errorMap[topInternEdge], 
				edgesArray[bottomExternEdge], errorMap[bottomExternEdge]);
		}
	}
	
	if(vaParameters.largerOrderInterpolation()>0)
	{
		interpols+=checkForLongerGaps();
	}

	interpols+=interpolateWrongPixels(edgesArray[topExternEdge],
							errorMap[topExternEdge], VA_ring::getLastRingValue(topExternEdge));

	interpols+=interpolateWrongPixels(edgesArray[topInternEdge], 
							errorMap[topInternEdge], VA_ring::getLastRingValue(topInternEdge));
	if(iNbEdges==4)
	{
		interpols+=interpolateWrongPixels(edgesArray[bottomExternEdge], 
							errorMap[bottomExternEdge], VA_ring::getLastRingValue(bottomExternEdge));
		interpols+=interpolateWrongPixels(edgesArray[bottomInternEdge],
							errorMap[bottomInternEdge], VA_ring::getLastRingValue(bottomInternEdge));
	}
	if(computeStatistics)
	{
		lNbOfInterpolatedPixels+=interpols;
		lNbOfDuplicatedPixels+=duplics;
	}
}

/*************************************************************
* function duplicateEdges()
* corrige tous les points marques commme iWrongPixelValue
* en recopiant le deplacement d'un autre bord
* retourne le nombre de pixels corriges (dupliques)
**************************************************************/
long VA_TraceCorrection::duplicateEdges(edgePosition_t* edge1, edgePosition_t* errorMap1,
										edgePosition_t* edge2, edgePosition_t* errorMap2)
{
	long nb_duplicatedPix=0;
	large_index_t j=1, startIndex=0, k;
	edgePosition_t slope;

	while(j<nb_samples)
	{
		while(j<nb_samples
			&& errorMap1[j]!=iWrongPixelValue
			&& errorMap2[j]!=iWrongPixelValue)
		{j++;}
		while(j<nb_samples 
			&& !(errorMap1[j-1]!=iWrongPixelValue 
			&& errorMap2[j-1]!=iWrongPixelValue
			&& ((errorMap1[j]!=iWrongPixelValue && errorMap2[j]==iWrongPixelValue )
			|| (errorMap1[j]==iWrongPixelValue  && errorMap2[j]!=iWrongPixelValue ))))
		{j++;}
		// edge1 doit etre corrige, edge2 est correct
		if(j<nb_samples && errorMap1[j]==iWrongPixelValue 
			&& errorMap2[j]!=iWrongPixelValue
			&& errorMap1[j-1]!=iWrongPixelValue 
			&& errorMap2[j-1]!=iWrongPixelValue)
		{
			startIndex=j-1;
			while(j<nb_samples && errorMap1[j]==iWrongPixelValue && errorMap2[j]!=iWrongPixelValue)
			{
				j++;
			}
			if(j==nb_samples)
				return nb_duplicatedPix;

			if(errorMap1[j]!=iWrongPixelValue && errorMap2[j]!=iWrongPixelValue)
			{
				slope = (edge1[j]-edge1[startIndex]-edge2[j]+edge2[startIndex])
							/(j-startIndex);
				duplicatePixels(edge2, edge1, startIndex, j, slope);
				for(k=startIndex+1; k<j ;k++)
					errorMap1[k]=edge1[k];
				nb_duplicatedPix+=j-startIndex;
			}
		}
		// edge1 est correct, edge2 doit etre corrige
		if(j<nb_samples && errorMap1[j]!=iWrongPixelValue
			&& errorMap2[j]==iWrongPixelValue
			&& errorMap1[j-1]!=iWrongPixelValue 
			&& errorMap2[j-1]!=iWrongPixelValue)
		{
			startIndex=j-1;
			while(j<nb_samples && errorMap1[j]!=iWrongPixelValue && errorMap2[j]==iWrongPixelValue)
			{
				j++;
			}
			if(j==nb_samples)
				return nb_duplicatedPix;

			if(errorMap1[j]!=iWrongPixelValue && errorMap2[j]!=iWrongPixelValue)
			{
				slope = (edge2[j]-edge2[startIndex]-edge1[j]+edge1[startIndex])
							/(j-startIndex);
				duplicatePixels(edge1, edge2, startIndex, j, slope);
				for(k=startIndex+1; k<j ;k++)
					errorMap2[k]=edge2[k];
				nb_duplicatedPix+=j-startIndex;
			}
		}
	}
	return nb_duplicatedPix;
}

/*************************************************************
* function initDiffStatTool()
* initialise le stat tool avec les differences entre 2 echantillons consecutifs
**************************************************************/
bool VA_TraceCorrection::initDiffStatTool(statTool *diffStats, 
										  vaDiffTool* diffTool, 
										  int nbOfValuesForSTD, 
										  float initHighFactor,
										  large_index_t nb_samples)
{
	large_index_t	index=1;
	int				counter=0;
	edgePosition_t	diffValue;
	edgePosition_t	stdValue;
	
	// initialisation du statTool
	while(counter < nbOfValuesForSTD && index < nb_samples)
	{
		if(diffTool->isDerivable(index))
		{
			(*diffStats).addInitValue(diffTool->getDiff(index));
			counter++;
		}
		index++;
	}
	
	if(counter<nbOfValuesForSTD/10)
	{
		vaLog.PrintMsgWithID(Warning_StatToolNotEnoughValidLinesID_15);
		return false;
	}

	if(index==nb_samples)
		(*diffStats).completeValues();

	// 2e phase d'initialisation du statTool 
	// pour eliminer l'influence des grands pics sur le std
	stdValue= (*diffStats).getStd();
	counter=0;
	index=1;
	while(counter < nbOfValuesForSTD && index < nb_samples)
	{
		diffValue=diffTool->getDiff(index);
		if(diffTool->isDerivable(index) &&
				diffValue<initHighFactor*stdValue)
		{
			(*diffStats).addValue(diffValue);
			counter++;
		}
		index++;
	}
	return true;
}
/*************************************************************
* function checkImpuls()
* cherche les impulsions dans le tableau et marque tous les 
* pixels concernes commme iWrongPixelValue
* retourne le nombre d'impuls detectees
**************************************************************/
long VA_TraceCorrection::checkImpuls(bool useFirstDerivative)
{
	long impulses=0;
	
	for(int i=0; i<iNbEdges; i++)
		impulses+= checkImpuls(edgesArray[i], errorMap[i], useFirstDerivative);
	return impulses;

}

long VA_TraceCorrection::checkImpuls(edgePosition_t* inputArray,bool useFirstDerivative)
{
	return checkImpuls(inputArray, inputArray, useFirstDerivative);
}

long VA_TraceCorrection::checkImpuls(edgePosition_t* inputArray, edgePosition_t* outputArray, 
									 bool useFirstDerivative)
{
	large_index_t	index=1;
	long			nbOfImpuls=0;
	int				nbOfValuesForSTD = 1000;
	int				halfNbForSTD = nbOfValuesForSTD/2;
	edgePosition_t	diffValue;
	edgePosition_t	stdValue;
	statTool		diffStats(nbOfValuesForSTD);
	float			highFactor = vaParameters.getImpulsHighThreshold();
	float			lowFactor =	vaParameters.getImpulsLowThreshold();
	bool			statToolIsOK;

	vaDiffTool* diffTool;
	if(useFirstDerivative)
		diffTool=new diffFirstOrder(inputArray, nb_samples);
	else
		diffTool=new diffSecondOrder(inputArray, nb_samples);

	statToolIsOK=initDiffStatTool(&diffStats, diffTool, nbOfValuesForSTD, 
					vaParameters.getImpulsHighThreshold(), nb_samples);

	if(!statToolIsOK)
		return 0;

	// recherche des impuls dans tout le tableau
	stdValue= diffStats.getStd();
	index=1;
	while(index<nb_samples)
	{
		// check of the current value
		if(diffTool->isDerivable(index))
		{
			stdValue= diffStats.getStd();
			diffValue=diffTool->getDiff(index);
			if(fabs(diffValue)>highFactor*stdValue)
			{
				index=removeRegionFromImpuls(inputArray, outputArray, diffTool, index, stdValue, lowFactor, nb_samples);
				nbOfImpuls++;
			}
		
		}
		// stats update
		if(index<nb_samples-halfNbForSTD-2 && diffTool->isDerivable(index+halfNbForSTD))
		{
			diffValue=diffTool->getDiff(index+halfNbForSTD);
			if(fabs(diffValue)<2*highFactor*stdValue)
				diffStats.addValue(diffValue);
		}
		index++;
	}
	delete diffTool;
	return nbOfImpuls;
}

/*************************************************************
* function removeRegionFromImpuls()
* definit a iWrongPixelValue tous les pixels dont le std depasse stdValue
* retourne l'index du prochain sample a controler
* version pour enlever les impulsions
**************************************************************/
large_index_t VA_TraceCorrection::removeRegionFromImpuls(edgePosition_t* inputArray, 
												edgePosition_t* outputArray,
												vaDiffTool* diffTool,
												large_index_t currentIndex, 
												edgePosition_t stdValue,
												float factor,
												large_index_t nb_samples)
{
	large_index_t	backIndex=currentIndex-1;
	large_index_t	futureIndex=currentIndex+1;
	int		iDefaultWrongAreaAroundImpuls=2;// pix to remove even if correct
	int		iMaxGap=4;		// si 2 impulses sont séparées de iMaxGap pix, 
							//  elles sont considerees comme 1 seule impuls	
	int		gapBetweenImpulse=iMaxGap;

	if(currentIndex>0)
	{
		while(gapBetweenImpulse>0 && backIndex>0)
		{
			while(backIndex>0 && (!diffTool->isDerivable(backIndex) ||
				fabs(diffTool->getDiff(backIndex))>factor*stdValue))
			{
				backIndex--;
				gapBetweenImpulse=iMaxGap;
			}
			if(backIndex>0)
				backIndex--;
			gapBetweenImpulse--;
		}
		if(backIndex>0)
			backIndex+=iMaxGap;
		if(backIndex>iDefaultWrongAreaAroundImpuls)
			backIndex-=iDefaultWrongAreaAroundImpuls;
		else
			backIndex=0;
	} 	
	else 
		backIndex=0;

	if(currentIndex<nb_samples-1)
	{
		gapBetweenImpulse=iMaxGap;
		while(gapBetweenImpulse>0 && futureIndex<nb_samples-1)
		{
			while(futureIndex<nb_samples-1 && (!diffTool->isDerivable(futureIndex)
				|| fabs(diffTool->getDiff(futureIndex))>factor*stdValue))
			{
				futureIndex++;
				gapBetweenImpulse=iMaxGap;
			}
			gapBetweenImpulse--;
			futureIndex++;
		}
		if(futureIndex<nb_samples-1)
			futureIndex-=iMaxGap;
		else
			futureIndex-=iMaxGap-gapBetweenImpulse;
		if(futureIndex<nb_samples-1-iDefaultWrongAreaAroundImpuls)
			futureIndex+=iDefaultWrongAreaAroundImpuls;
		else
			futureIndex=nb_samples-1;
	}
	else 
		futureIndex=nb_samples-1;

	if(stdValue<MINIMUMSTD)			// Security check
		return futureIndex;

	if(futureIndex>nb_samples-1 ||  backIndex> nb_samples-1 )
		vaLog.PrintMsgWithID(Error_TraceCorrectionIndexID_159, backIndex, futureIndex);


	if (futureIndex-backIndex>1000)
	{
		if(backIndex!=oldBackIndex && futureIndex!=oldFutureIndex)	// to avoid multiple output messages
		{
			vaLog.Print(vaDebug,"Correction (impuls) on %i pixels: (%i, %i), std: %f\n",  futureIndex-backIndex, backIndex, futureIndex, stdValue);//DEBUG!!!!
			oldBackIndex=backIndex;
			oldFutureIndex=futureIndex;
			lNbOfLargeImpulsCorrection++;
		}
		if(factor<3*vaParameters.getImpulsHighThreshold())
			return removeRegionFromImpuls(inputArray, outputArray, diffTool, currentIndex, 
											stdValue, 1.5*factor, nb_samples);			
		else
			{
				return futureIndex;
			//	backIndex = max(0, currentIndex-5);
			//	futureIndex = min(currentIndex+5, nb_samples-1);
				// and continue with the correction...
			}
	}
	setWrongPixels(outputArray, backIndex, futureIndex);
	return futureIndex+1;
}

/*************************************************************
* function setWrongPixels()
* defini tous les pixels à iWrongPixelValue dans l'interval
* entre backIndex et futureIndex
**************************************************************/
void VA_TraceCorrection::setWrongPixels(edgePosition_t* edgeArray, 
										large_index_t backIndex, 
										large_index_t futureIndex)
{
	for (large_index_t i = backIndex; i<futureIndex; i++)
		edgeArray[i]=(edgePosition_t)iWrongPixelValue;
}

/*************************************************************
* function interpolatePixels()
* interpole une frontiere lineairement depuis le dernier point
* valide jusqu'au prochain point valide
**************************************************************/
void VA_TraceCorrection::interpolatePixels (edgePosition_t* inputArray,
					long startIndex, edgePosition_t val_start, 
					large_index_t nbOfSamplesToCorrect, edgePosition_t slope)
{
	large_index_t i;

	for (i=1;i<nbOfSamplesToCorrect;i++){
		inputArray[startIndex+i]=val_start+slope*i;
	}
}

/*************************************************************
* function duplicatePixels()
* copie les variations d'une frontiere sur une autre
**************************************************************/

void VA_TraceCorrection::duplicatePixels(edgePosition_t* correctEdgesArray, 
										edgePosition_t* wrongEdgesArray,
										large_index_t startIndex, 
										large_index_t stopIndex,
										edgePosition_t slope)
{
	large_index_t i;
	for (i=startIndex+1;i<stopIndex;i++)
	{
		wrongEdgesArray[i]=wrongEdgesArray[i-1]+correctEdgesArray[i]
							-correctEdgesArray[i-1]+slope;
	}
}

/*************************************************************
* function meanDerivativeCorrection()
* corrige les pentes trop importantes sur une derivee moyennee
* PRE: il n'y a pas de pixels indefinis (=iWrongPixelValue) dans l'edge
* retourne le nombre d'impuls detectees
**************************************************************/
long VA_TraceCorrection::meanDerivativeCorrection(int derivSamplesNbr)
{	
	long l=0;

	edgePosition_t* derivative=new edgePosition_t[nb_samples];
	for(int i=0; i<iNbEdges; i++)
	{
		computeLineDerivative(edgesArray[i], derivative, derivSamplesNbr);
		l=checkImpuls(derivative, errorMap[i], true);
	}
	delete[] derivative;
	return l;
}
/*************************************************************
* function computeMeanDerivative()
* retourne la derivee moyenne sur derivSamplesNbr pixels
* PRE: il n'y a pas de pixels indefinis (=iWrongPixelValue) dans l'inputArray
**************************************************************/
void VA_TraceCorrection::computeLineDerivative(edgePosition_t* inputArray,
									  edgePosition_t* deriveeTab,
									  int derivSamplesNbr)
{
	large_index_t j=0;
	deriveeTab[derivSamplesNbr]=inputArray[derivSamplesNbr+1] - inputArray[0];
	deriveeTab[0]=0;
	deriveeTab[nb_samples-1]=0;

	// initialisation de la dérivée pour le debut et la fin de la ligne
	for(j=1; j<derivSamplesNbr;j++)
	{
		deriveeTab[derivSamplesNbr]+=
				inputArray[derivSamplesNbr+j+1]	- inputArray[j];
		deriveeTab[j]=deriveeTab[j-1] 
					+ inputArray[2*j]
					+ inputArray[2*j-1] 
					- inputArray[j]
					- inputArray[j-1];
		deriveeTab[nb_samples-j-1]=deriveeTab[nb_samples-j] 
					+ inputArray[nb_samples-j-1]
					+ inputArray[nb_samples-j-2] 
					- inputArray[nb_samples-2*(j+1)]
					- inputArray[nb_samples-2*(j+1)-1];
	}
	
	for (j = derivSamplesNbr+1; j<nb_samples-derivSamplesNbr;j++)
	{	//calcul de la dérivée
		if(inputArray[j]==iWrongPixelValue)
			vaLog.PrintMsgWithID(Error_IWrongInDerivativeID_160, j);	//	DEBUG!!!

		deriveeTab[j] = deriveeTab[j-1] 
				+ inputArray[j-derivSamplesNbr-1]
				- inputArray[j-1]
				- inputArray[j]
				+ inputArray[j+derivSamplesNbr];
	}
}
