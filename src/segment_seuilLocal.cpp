/********************************************************************************
 Visual Audio Project
 November 2003
 File Name: segment_seuilLocal.cpp

 Method: localization of the edges using local thresholding
 The _thresholdFactor is in [0 1], but should be restrain to [0.2 0.5] to be efficient
*********************************************************************************/ 

#include "Segmentor.h"
#include "VAring.h"
#include <stdio.h>
#include <math.h> //BAPST
#include "va_last_h.h"  //BAPST

segment_seuilLocal::segment_seuilLocal(acquiredRing* _digitalizedImage, float _thresholdFactor)
{
	initSegmentor(_digitalizedImage);
	tab_val=new small_index_t[nbOfColumns/2];
	line= new vaImageDataTyp[nbOfColumns];
	epThresholdFactor=_thresholdFactor;
	iMargin=5;				// checkMargin for extrema		
}

void segment_seuilLocal::finalize()
{
	delete[] tab_val;
	delete[] line;
}

// determine the local threshold for the current trace
// with a weighted mean of the local mn and may
// returns: min value + difference(min, max) * epThresholdFactor
edgePosition_t segment_seuilLocal::getLocalThreshold(large_index_t currentLineIndex,
												  large_index_t val1, 
												  large_index_t val2)
{		 
	vaImageDataTyp extrem_tmp1=digitalizedImage->getPixel(currentLineIndex,val1);
	vaImageDataTyp extrem_tmp2=digitalizedImage->getPixel(currentLineIndex,val2);

	if (extrem_tmp2<extrem_tmp1)
		return extrem_tmp2+(extrem_tmp1-extrem_tmp2)*epThresholdFactor;
	else	
		return extrem_tmp1+(extrem_tmp2-extrem_tmp1)*epThresholdFactor;
}

void segment_seuilLocal::specificSegment(large_index_t currentLineIndex, bool optimized)
{
	// Binarisation adaptive (en fct de chaque couple min/max)
	// Recherche des min et max d'intensité
	small_index_t	nb_val=0;
	int				iCurrentMax=1;
	large_index_t	next_extrema;
	//bool			bSearch2ndEnd=false;  //BAPST: never used

	digitalizedImage->getLine(currentLineIndex, line);

	Search_min_max(line,0, nbOfColumns-1,&tab_val[0],&nb_val);
		
	// to start binarisation in a black area (searchMax)
	if (nb_val>1)
	{
		if(digitalizedImage->getPixel(currentLineIndex,tab_val[iCurrentMax-1]) >
			digitalizedImage->getPixel(currentLineIndex,tab_val[iCurrentMax]))
			iCurrentMax=iCurrentMax+1;	// iCurrentMax-1 must be a minima to start
	}

	int iCurrentPixelIndex=tab_val[iCurrentMax-1]+1;
	while (iCurrentMax<nb_val){
	// working between tab_val[iCurrentMax-1] and tab_val[iCurrentMax]
		next_extrema=tab_val[iCurrentMax];
		//bSearch2ndEnd=true;  //BAPST: never used

		// threshold definition
		epSeuil=getLocalThreshold(currentLineIndex,tab_val[iCurrentMax], tab_val[iCurrentMax-1]);

		// Time Optimization loop (only in the black area), checking with "epSeuil-10"
		if(digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex)<epSeuil-10){
			while(iCurrentPixelIndex+iPixIncrement<next_extrema && 
				(digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex+iPixIncrement) < epSeuil-10))
				iCurrentPixelIndex+=iPixIncrement;
		}

		while (iCurrentPixelIndex!=next_extrema){
			// binarisation
			if (digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex)>=epSeuil){
				// if white => groove 
				if (!searchingEndOfTrace){
					num_edge++;
					tab_edge_tmp[num_edge].start=subPixelInterpolate(iCurrentPixelIndex-1,
								digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex-1),
								iCurrentPixelIndex, digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex),
								epSeuil);
					searchingEndOfTrace=true;
				}
			}
			else{
				// if black => intergroove
				if(searchingEndOfTrace)
				{
					tab_edge_tmp[num_edge].stop=subPixelInterpolate(iCurrentPixelIndex-1,
								digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex-1),
								iCurrentPixelIndex, digitalizedImage->getPixel(currentLineIndex,iCurrentPixelIndex),
								epSeuil);
					searchingEndOfTrace=false;
					iCurrentPixelIndex=next_extrema-1;		// Time Optimization!
				}
			}
			iCurrentPixelIndex++;
		}
		iCurrentMax++;
	}
	if(searchingEndOfTrace && num_edge>-1)
	{
		num_edge--;
	}
}

/*********************************************
* utility functions
*********************************************/

/*
getMinMaxFromTab:Recherche les valeurs min et max d'un tableau
t:		I/O tableau de valeurs à traiter
nelem:	I   nb d'éléments du tableau
min:	O: valeur min
max:	O: valeur max
*/
void segment_seuilLocal::getMinMaxFromTab(vaImageDataTyp* t,
							  unsigned int nelem, 
							  vaImageDataTyp* min, 
							  vaImageDataTyp* max){
	unsigned int i;
	*min=t[0];*max=t[0];
	for (i=1;i<nelem;++i){
		if (t[i]<*min) *min=t[i];
		else if (t[i]>*max) *max=t[i];
	}
}


bool segment_seuilLocal::isLocalMin(vaImageDataTyp* tabl,
									small_index_t currentIndex,
									small_index_t endIndex)
{   //BAPST type casting 
	small_index_t maxIndex=min(endIndex, (small_index_t)(currentIndex+iMargin));
	small_index_t i=currentIndex+1;

	while (i<maxIndex) 
	if(tabl[i]<tabl[currentIndex])
		return false;
	else
		i++;
	return true;
}

bool segment_seuilLocal::isLocalMax(vaImageDataTyp* tabl,
									small_index_t currentIndex,
									small_index_t endIndex)
{   //BAPST type casting 
	small_index_t maxIndex=min(endIndex, (small_index_t)(currentIndex+iMargin));
	small_index_t i=currentIndex+1;

	while (i<maxIndex) 
	if(tabl[i]>tabl[currentIndex])
		return false;
	else
		i++;
	return true;
}

/*
Search_min_max: Recherche les min. et max. locaux d'un tableau. Pour
				être défini comme max ou min, les max et min doivent
				avoir un delta de plus de "tolérance" % du delta max.
tabl:			I/O tableau de valeurs à traiter
startIndex:		I   index du debut du tableau
stopIndex:		I	index de fin du tableau
p_tab_val		O	Tableau	des min/max. trouvés
p_nb_val		O	Valeur indiquant le nombre de min/max trouvé
*/

void segment_seuilLocal::Search_min_max(vaImageDataTyp* tabl,
					small_index_t  startIndex,
					small_index_t  stopIndex,
					small_index_t* p_tab_val,
					small_index_t* p_nb_val){

	//initialisation
	vaImageDataTyp minTablVal; 
	vaImageDataTyp maxTablVal;
	getMinMaxFromTab(tabl, stopIndex, &minTablVal, &maxTablVal);
	large_index_t delta_min=(large_index_t)((maxTablVal-minTablVal)*0.4);	// epThresholdFactor);
	large_index_t val_min=(large_index_t)minTablVal;	//	tabl[startIndex];	//	minTablVal;
	large_index_t val_max=(large_index_t)maxTablVal;	//	tabl[startIndex];	//    maxTablVal;
	small_index_t pos_min=0;
	small_index_t pos_max=0;
	small_index_t i=startIndex; 
	small_index_t currentExtrema=0;
	small_index_t start=0;
	bool last_extrema_was_a_max; //utile pour gerer les parties plates et eviter d'avoir 2 max a suivre
	bool bGoingUp; //	direction de la pente

	//	Recherche de la direction initiale
	while ((i<(stopIndex-1))&&(tabl[i]==tabl[i+1])){
		i++;
	}

	if(tabl[i]>tabl[i+1])
	{	// next extrema will be a min => going down!
		bGoingUp = false;
		if(tabl[i]>val_min+delta_min)
			last_extrema_was_a_max = false;	// do not consider the beginning area as a min
		else
			last_extrema_was_a_max = true;	// consider that the beginning area can be a min
	}
	else
	{	// next extrema will be a max => going up!
		bGoingUp = true;
		last_extrema_was_a_max = true;
	}

	//Tant que tout le vecteur n'a pas été parcouru
	while (i<(stopIndex-1)){
   
		//Tant que UP 
		while ((i<(stopIndex-1))&&(tabl[i+1]>tabl[i])){
			i++; 
			bGoingUp=true;
		}
		//Si UP ou première fois
		if (bGoingUp){ 
			//Tant que plat
			start=i;
			while ((i<(stopIndex-1))&&(tabl[i]==tabl[i+1])){
				i++;
			}
			//Si plat, calcul valeur du milieu
			currentExtrema=(small_index_t)((start+i)*0.5);
		}
		//Si delta >Tolerance%
		if (tabl[currentExtrema]>(val_min+delta_min) && 
			isLocalMax(tabl, currentExtrema, stopIndex)){
			//Si le dernier pic n'était pas un max
			if (!last_extrema_was_a_max){
				//Enregistrement du max supposé
				val_max=(large_index_t)(tabl[currentExtrema]);
				pos_max=currentExtrema;
				last_extrema_was_a_max=true;
				//Ecriture du min
				if(pos_min>0)
				{
					p_tab_val[(*p_nb_val)]=pos_min;
					(*p_nb_val)++;
				}
				i=currentExtrema+iMargin;
			}
			else{
				//Si nouveau max plus grand que le précédent: écrasement.
				if (val_max<tabl[currentExtrema]){
					val_max=(large_index_t)(tabl[currentExtrema]);
					pos_max=currentExtrema;  
				}            
			}
			i++;
		}
   
		//Tant que Down 
		while ((i<(stopIndex-1))&&(tabl[i+1]<tabl[i])){
			i++;
			bGoingUp=false;
		}
		//Si DOWN ou première fois
		if (!bGoingUp){
			//Tant que plat
			start=i;
			while ((i<(stopIndex-1))&&(tabl[i]==tabl[i+1])){
				i++;
			}
			currentExtrema=(small_index_t)((start+i)*0.5);
		}
		//Si delta >Tolerance%
		if (tabl[currentExtrema]+delta_min<val_max &&
			isLocalMin(tabl, currentExtrema, stopIndex)){
			//Si le dernier pic était un max
			if (last_extrema_was_a_max){
				//Enregistrement du min supposé
				val_min=(large_index_t)(tabl[currentExtrema]);
				pos_min=currentExtrema;
				//Ecriture du max
				last_extrema_was_a_max=false;
				if(pos_max>0)
				{
					p_tab_val[(*p_nb_val)]=pos_max;
					(*p_nb_val)++;
				}
				i=currentExtrema+iMargin;
			}
			else{
				//Si nouveau min plus petit que le précédent: écrasement.
				if (val_min>tabl[currentExtrema]){
					val_min=(large_index_t)(tabl[currentExtrema]);
					pos_min=currentExtrema;
				}           
			}
			i++;
		}
	}

	if (last_extrema_was_a_max && (*p_nb_val)>0){
		p_tab_val[(*p_nb_val)]=pos_max;
        (*p_nb_val)++;
    }
	else{
         p_tab_val[(*p_nb_val)]=pos_min;
        (*p_nb_val)++;  
    }
}
