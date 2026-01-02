/*-----------------------------------------------------------------------------
 BDRShistogram.cpp

 Lionel Seydoux
 Version 1.0
 created: 2007 Fribourg
 last modified: 30.01.08

 Functions: calculate the candidates-based histogram.
            used in the VAring.cpp file for traces extraction.
------------------------------------------------------------------------------*/

#include "BDRShistogram.h"
#include "va_last_h.h" //BAPST


//constanst declaration
static const int MAX_NB_OF_SAMPLES = 400;
static const int BDRS_MAX_TRACE_WIDTH = 50;
static const double BDRS_NB_CANDIDATES_TO_ADD = 2;



/****************************************************************************
 * Constructor: need the range of values and the nb of bins as arguments
 *              contains three vectors: - the histogram
 *                                      - the derivate of the histogram
 *                                      - the max of the histogram
 ***************************************************************************/
BDRShistogram::BDRShistogram(int max, int min, int nbBins){
    
    nbOfBins = nbBins;
    maxVal = max;
    minVal = min;
    h = (double)(max-min)/(double)nbOfBins;
    
    histogram = new int[nbOfBins];
    derivHistogram = new int[nbOfBins];
    maxOfHistogram = new double[nbOfBins];
    resetHistogram();
    resetDerivHistogram();
    
    candidatesForHist=NULL;
}

/****************************************************************************
 * Destructor: free memory.
 ***************************************************************************/
BDRShistogram::~BDRShistogram(){
    int i;
    
    if(candidatesForHist!=NULL){
        for(i=0; i<nbOfLinesForHist; i++){
            delete[] candidatesForHist[i]->p_white_pixels;
            delete candidatesForHist[i];
        }
        delete[] candidatesForHist;
    }
    
    delete[] maxOfHistogram;
    delete[] derivHistogram;
    delete[] histogram;
}


/****************************************************************************
 * resetHistogram: clear histogram
 * 
 ***************************************************************************/
void BDRShistogram::resetHistogram(){
    int i;
    
    for(i=0; i<nbOfBins; i++){
        histogram[i] = 0;
    }
}



/****************************************************************************
 * resetDerivHistogram: clear derivate of histogram
 * 
 ***************************************************************************/
void BDRShistogram::resetDerivHistogram(){
    int i;
    
    for(i=0; i<nbOfBins; i++){
        derivHistogram[i] = 0;
    }
}



/****************************************************************************
 * resetMax: clear max of histogram
 * 
 ***************************************************************************/
void BDRShistogram::resetMax(){
    int i;
    
    for(i=0; i<nbOfBins; i++){
        maxOfHistogram[i] = 0;
    }
}



/******************************************************************************
 * initHistogram: allocate memory to store candidates for histogram calculation
 *  
 ******************************************************************************/
void BDRShistogram::initHistogram(int nbOfData){
    int i;
    
    nbOfLinesForHist = nbOfData;
    candidatesForHist = new st_line_info*[nbOfLinesForHist];
    for(i=0; i<nbOfLinesForHist; i++)
        candidatesForHist[i] = allocateSt_line_info(MAX_NB_OF_SAMPLES);
}



/****************************************************************************
 * addCandidates: add candidates to the line idx.
 *  
 ***************************************************************************/
void BDRShistogram::addCandidates(st_line_info* candidates, int idx)
{
    int i, j, nbOfNewCandidats, nb;
    double start, stop, inc;
        
    nbOfNewCandidats = 0;
    nb = candidates->nb_white_pixels;
    for(i=0; i<nb; i++)
    {
        start = candidates->p_white_pixels[i].start;
        stop = candidates->p_white_pixels[i].stop;

        // limit of candidates spacing
        if(stop-start < BDRS_MAX_TRACE_WIDTH)
        {
            inc = (stop-start)/(BDRS_NB_CANDIDATES_TO_ADD*2+1);

            for(j=0; j<=BDRS_NB_CANDIDATES_TO_ADD; j++)
            {
                // check memleak
                if(nbOfNewCandidats >= MAX_NB_OF_SAMPLES)
                {
                    vaLog.Print(vaError,"too many candidates for histogram");
                    vaLog.CloseLogFile();
                    exit(EXIT_FAILURE);
                }

                // save candidates
                candidatesForHist[idx]->p_white_pixels[nbOfNewCandidats].start = start + (2*j)   * inc;
                candidatesForHist[idx]->p_white_pixels[nbOfNewCandidats].stop  = start + (2*j+1) * inc;

                nbOfNewCandidats++;
            }
        }
    }
    candidatesForHist[idx]->nb_white_pixels = nbOfNewCandidats;
}

/****************************************************************************
 * calculateHistogram: plain enough.
 *                     both the raising and the falling candidates are used.
 *  
 ***************************************************************************/
int* BDRShistogram::calculateHistogram()
{
    resetHistogram();

    for(int i = 0; i < nbOfLinesForHist; ++i)
    {
        st_white_pixels* val = candidatesForHist[i]->p_white_pixels;
        int nb = candidatesForHist[i]->nb_white_pixels;

        for(int j = 0; j < nb; ++j)
        {
            int bin = static_cast<int>(val[j].start / h);
            histogram[bin]++;

            bin = static_cast<int>(val[j].stop / h);
            histogram[bin]++;
        }
    }

    return histogram;
}

void BDRShistogram::updateHistogram(int idx)
{
    st_white_pixels* val = candidatesForHist[idx]->p_white_pixels;
    int nb = candidatesForHist[idx]->nb_white_pixels;

    if(idx == 0)
        resetHistogram();

    for(int j = 0; j < nb; ++j)
    {
        int bin = static_cast<int>(val[j].start / h);
        histogram[bin]++;

        bin = static_cast<int>(val[j].stop / h);
        histogram[bin]++;
    }
}


/****************************************************************************
 * calculateRaisingHistogram: histogram of only the raising candidates
 *                            not used
 *  
 ***************************************************************************/
int* BDRShistogram::calculateRaisingHistogram()
{
    int i, j, bin;
    st_white_pixels *val;
    
    resetHistogram();
    for(i=0; i<nbOfLinesForHist; i++){
        val = candidatesForHist[i]->p_white_pixels;
        for(j=0; j<candidatesForHist[i]->nb_white_pixels; j++){
            bin = (int)(val->start / h);
            histogram[bin]++;
        }
    }
    
    return histogram;
}



/****************************************************************************
 * calculateFallingHistogram: histogram of only the falling candidates
 *                            not used
 *  
 ***************************************************************************/
int* BDRShistogram::calculateFallingHistogram()
{
    int i, j, bin;
    st_white_pixels *val;
    
    resetHistogram();
    for(i=0; i<nbOfLinesForHist; i++){
        val = candidatesForHist[i]->p_white_pixels;
        for(j=0; j<candidatesForHist[i]->nb_white_pixels; j++){
            bin = (int)(val->stop / h);
            histogram[bin]++;
        }
    }
    
    return histogram;
}



/****************************************************************************
 * derivateHistogram: calculate the histogram derivative.
 *  
 ***************************************************************************/
int* BDRShistogram::derivateHistogram(){
    int i, j;
    
    derivHistogram[0] = histogram[1];
    j=1;
    nbOfBins = nbOfBins-2;
    for(i=0; i<nbOfBins; i++){
        derivHistogram[j] = histogram[i+2]-histogram[i];
        j++;
    }
    nbOfBins++;
    derivHistogram[nbOfBins] = -histogram[nbOfBins];
    nbOfBins++;
    
    return derivHistogram;
}



/****************************************************************************
 * findMax(): find the local max of the histogram derivative
 *  
 ***************************************************************************/
int BDRShistogram::findMax(){
    int i, firstIdx;
    double maxIdx;
    bool foundMax = false;
    
    derivateHistogram();
    nbOfMax = 0;
    nbOfBins--;
    for(i=1; i<nbOfBins; i++){
        if(derivHistogram[i] < 0 && derivHistogram[i-1] > 0){
            maxIdx = (double)((1-i)*derivHistogram[i] + i*derivHistogram[i-1]) /
                     (double)(-derivHistogram[i]+derivHistogram[i-1]);
            foundMax = true;
        }
        else if (derivHistogram[i] == 0 && derivHistogram[i-1] > 0){
            firstIdx = i;
            while(i<nbOfBins && derivHistogram[i] == 0){
                i++;
            }
            if(derivHistogram[i] < 0){
                maxIdx = ((double)firstIdx+(double)(i-1))*0.5;
                foundMax = true;
            }
        }
        if(foundMax){
            maxOfHistogram[nbOfMax] = (maxIdx+0.5) * h;
            nbOfMax++;
            foundMax = false;
        }
    }
    if(derivHistogram[nbOfBins] < 0 && derivHistogram[nbOfBins-1] > 0){
        maxIdx = (double)((1-nbOfBins)*derivHistogram[nbOfBins] + 
                 nbOfBins*derivHistogram[nbOfBins-1]) /
                 (double)(-derivHistogram[nbOfBins]+derivHistogram[nbOfBins-1]);
        maxOfHistogram[nbOfMax] = (maxIdx+0.5) * h;
        nbOfMax++;
    }
    
    nbOfBins++;
    return nbOfMax;
}
