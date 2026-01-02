/*-----------------------------------------------------------------------------
 BDRStraceExtraction.cpp

 Lionel Seydoux
 Version 1.0
 created: 2007 Fribourg
 last modified: 30.01.08

 Functions: stores the trace detected in VAring.cpp and stores them as 
            double traces.
------------------------------------------------------------------------------*/

#include "BDRStraceExtraction.h"
#include "BDRSDoubleTraceCharacteristics.h"
#include "va_last_h.h"  //BAPST
#include <stdio.h>
#include <limits.h>

static const int    BDRS_MAX_CANDIDATES = 10;
static const double BDRS_HIST_LIMIT = 60;
static const int    BDRS_MAX_TRACE_WIDTH = 50;
static const int    BDRS_MIN_TRACE_WIDTH = 17;
static const double MAX_SPACE_BETWEEN_SAMPLES = 3;
static const double SPACE_BETWEEN_SAMPLES = MAX_SPACE_BETWEEN_SAMPLES / 6;
static const int    BDRS_MAXCUTLENGTH=100;
static const double BDRS_DEFAULT_TRACE_WIDTH=32;
static const double BDRS_SPACE_BETWEEN_TRACES = 1.81 * BDRS_HIST_LIMIT;



//static member init
int BDRSdoubleTrace::nextStaticTraceIndex=1;





/////////////////////////////////////////////////////////////////////////////
//      CLASS BDRSdoubleTrace
/////////////////////////////////////////////////////////////////////////////
/***************************************************************************
 * Constructors: 
 * *************************************************************************/
BDRSdoubleTrace::BDRSdoubleTrace(double initPos){
    outerTrace = NULL;
    innerTrace = NULL;
    lastDoubleTracePos = initPos;
    upLimit = initPos + BDRS_HIST_LIMIT;
    downLimit = initPos - BDRS_HIST_LIMIT;
    isValid = true;
    traceID = BDRSdoubleTrace::getNextTraceIndex();
    topMaxMagnitude = 0;
    topStdDeviation = 0;
    bottomMaxMagnitude = 0;
    bottomStdDeviation = 0;
}

BDRSdoubleTrace::BDRSdoubleTrace(pBDRStraceExtracted _outerTrace,
                               pBDRStraceExtracted _innerTrace,
                               double _meanSize){
    outerTrace = _outerTrace;
    innerTrace = _innerTrace;
    meanSize = _meanSize;
    isValid = true;
    traceID = BDRSdoubleTrace::getNextTraceIndex();
    topMaxMagnitude = 0;
    topStdDeviation = 0;
    bottomMaxMagnitude = 0;
    bottomStdDeviation = 0;
}
/***************************************************************************
 * Destructor: 
 * *************************************************************************/
BDRSdoubleTrace::~BDRSdoubleTrace(){
    if(outerTrace != NULL){
        delete outerTrace;
    }
    if(innerTrace != NULL){
        delete innerTrace;
    }
}




/***************************************************************************
 * updateLastDoubleTracePos: 
 * 
 * *************************************************************************/
void BDRSdoubleTrace::updateLastDoubleTracePos(double pos){
    lastDoubleTracePos = pos;
    upLimit = pos + BDRS_HIST_LIMIT;
    downLimit = pos - BDRS_HIST_LIMIT;
}



/***************************************************************************
 * correctDeviation: 
 * 
 * *************************************************************************/
void BDRSdoubleTrace::correctDeviation(double dev){
    lastDoubleTracePos += dev;
    upLimit += dev;
    downLimit += dev;
    
    if(outerTrace != NULL){
        outerTrace->correctDeviation(dev);
    }
    if(innerTrace != NULL){
        innerTrace->correctDeviation(dev);
    }
}



/***************************************************************************
 * invertTraces: 
 * 
 * *************************************************************************/
void BDRSdoubleTrace::invertTraces(){
    pBDRStraceExtracted tmp;
    
    tmp = outerTrace;
    outerTrace = innerTrace;
    innerTrace = tmp;
}



/***************************************************************************
 * setTraceValid: 
 * 
 * *************************************************************************/
void BDRSdoubleTrace::setTraceValid(){
    isValid = true;
    if(outerTrace != NULL){
        outerTrace->setValid();
    }
    if(innerTrace != NULL){
        innerTrace->setValid();
    }
}



/***************************************************************************
 * setTraceInvalid: 
 * 
 * *************************************************************************/
void BDRSdoubleTrace::setTraceInvalid(){
    isValid = false;
    if(outerTrace != NULL){
        outerTrace->setInvalid();
    }
    if(innerTrace != NULL){
        innerTrace->setInvalid();
    }
}



/***************************************************************************
 * getQuality: return the ratio invalidPixels-validPixels of a trace
 * 
 * *************************************************************************/
double BDRSdoubleTrace::getQuality(){
    int length1, length2;
    
    isValid = false;
    if(outerTrace != NULL){
        if(innerTrace != NULL){
            length1 = outerTrace->getTraceLength();
            length2 = innerTrace->getTraceLength();
            return ((outerTrace->getQuality()*length1 + 
                     innerTrace->getQuality()*length2) / (length1 + length2));
        }
        else{
            //only outer trace --> quality divided by 2
            return (outerTrace->getQuality() * 0.5);
        }
    }
    else{
        if(innerTrace != NULL){
            //only inner trace --> quality divided by 2
            return (innerTrace->getQuality() * 0.5);
        }
        else{
            //nor inner or outer trace --> quality null
            return (0);
        }  
    }
}



/***************************************************************************
 * getStringTraceIndex: return trace id as a string
 * 
 * *************************************************************************/
char* BDRSdoubleTrace::getStringTraceIndex(){
    int totalTraceIndex, indexlength;
    
    totalTraceIndex = bdrsIDtoRINGNB * vaParameters.getRingNumber() + traceID;
    indexlength = strlen(itoa(totalTraceIndex,cTraceIndex,10));
    for (int i=0; i<vaTRACEIDLENGTH-1-indexlength; i++){
        cTraceIndex[i]='0';
    }
    sprintf(cTraceIndex + vaTRACEIDLENGTH - 1 - indexlength, "%i", 
                                                               totalTraceIndex);
  
    return cTraceIndex;
}


/***************************************************************************
 * calculateTraceCharacteristics: calculate the standard deviation and
 *                                the max magnitude of the double trace.
 * *************************************************************************/
void BDRSdoubleTrace::calculateTraceCharacteristics(){

	int nbOfSamplesLoaded = 0;
	double topMaxMag = 0.0;
	double bottomMaxMag = 0.0;
	double topStdDev = 0.0;
	double bottomStdDev = 0.0;

	BDRStraceCharCalculator* tcc = BDRStraceCharCalculator::getInstance();

	if((outerTrace != NULL) && (innerTrace != NULL)){
		//load top of double-trace
		nbOfSamplesLoaded = tcc->loadDoubleTraceFile(outerTrace, innerTrace, bdrsTop);
		if(nbOfSamplesLoaded > 0){
			topMaxMag = tcc->getMaxMagnitude();
			topStdDev = tcc->getCompensatedStdDev();
		}
		//load bottom of double-trace
		nbOfSamplesLoaded = tcc->loadDoubleTraceFile(outerTrace, innerTrace, bdrsBottom);
		if(nbOfSamplesLoaded > 0){
			bottomMaxMag = tcc->getMaxMagnitude();
			bottomStdDev = tcc->getCompensatedStdDev();
		}
	}
	else if(outerTrace != NULL){
		//load top of single-trace (outer)
		nbOfSamplesLoaded = tcc->loadSingleTraceFile(outerTrace, bdrsOuter, bdrsTop);
		if(nbOfSamplesLoaded > 0){
			topMaxMag = tcc->getMaxMagnitude();
			topStdDev = tcc->getCompensatedStdDev();
		}
		//load bottom of single-trace (outer)
		nbOfSamplesLoaded = tcc->loadSingleTraceFile(outerTrace, bdrsOuter, bdrsBottom);
		if(nbOfSamplesLoaded > 0){
			bottomMaxMag = tcc->getMaxMagnitude();
			bottomStdDev = tcc->getCompensatedStdDev();
		}
	}
	else if(innerTrace != NULL){
		//load top of single-trace (innner)
		nbOfSamplesLoaded = tcc->loadSingleTraceFile(innerTrace, bdrsInner, bdrsTop);
		if(nbOfSamplesLoaded > 0){
			topMaxMag = tcc->getMaxMagnitude();
			topStdDev = tcc->getCompensatedStdDev();
		}
		//load bottom of single-trace (inner)
		nbOfSamplesLoaded = tcc->loadSingleTraceFile(innerTrace, bdrsInner, bdrsBottom);
		if(nbOfSamplesLoaded > 0){
			bottomMaxMag = tcc->getMaxMagnitude();
			bottomStdDev = tcc->getCompensatedStdDev();
		}
	}

	// write results to attributes
	topMaxMagnitude = topMaxMag;
	bottomMaxMagnitude = bottomMaxMag;
	topStdDeviation = topStdDev;
	bottomStdDeviation = bottomStdDev;

	return;
}








/////////////////////////////////////////////////////////////////////////////
//      CLASS BDRStraceExtracted
/////////////////////////////////////////////////////////////////////////////

/***************************************************************************
 * Constructors: allocate the max size of the trace (length of chunk) and
 *               add the first sample.
 * *************************************************************************/
BDRStraceExtracted::BDRStraceExtracted(st_white_pixels range,
                                       int startTime, int stopTime){
    
    startIndex = startTime;
    traceLength = 1;
    isValid = true;
    
    p_raisingEdges = new edgePosition_t[stopTime-startTime+1];
    p_fallingEdges = new edgePosition_t[stopTime-startTime+1];
    
    countWrong = 0;
    countCorrect = 0;
    lastValidSampleIndex = 0;
    mostLeftPos = DBL_MAX;
    mostRightPos = 0;
    p_raisingEdges[lastValidSampleIndex] = range.start;
    p_fallingEdges[lastValidSampleIndex] = range.stop;
    
    firstRaisingPos = p_raisingEdges[lastValidSampleIndex];
    firstFallingPos = p_fallingEdges[lastValidSampleIndex];
    lastRaisingPos = p_raisingEdges[lastValidSampleIndex];
    lastFallingPos = p_fallingEdges[lastValidSampleIndex];
}

BDRStraceExtracted::BDRStraceExtracted(int _startIndex, int _traceLength,
                                       double *_p_raisingEdges,
                                       double *_p_fallingEdges){
    int i;
    startIndex = _startIndex;
    traceLength = _traceLength;
    p_raisingEdges = _p_raisingEdges;
    p_fallingEdges = _p_fallingEdges;
    isValid = true;
    bool firstSampleFound;
    
    countWrong = 0;
    countCorrect = 0;
    lastValidSampleIndex = 0;
    mostLeftPos = DBL_MAX;
    mostRightPos = 0;
    firstSampleFound = false;
    for(i=0; i<traceLength; i++){
        if(p_fallingEdges[i] > 0){
            countCorrect++;
            lastValidSampleIndex = i;
            if(p_fallingEdges[i] > mostRightPos){
                mostRightPos = p_fallingEdges[i];
            }
            if(p_raisingEdges[i] < mostLeftPos){
                mostLeftPos = p_raisingEdges[i];
            }
            if(!firstSampleFound){
                firstRaisingPos = p_raisingEdges[i];
                firstFallingPos = p_fallingEdges[i];
                firstSampleFound = true;
            }
        }
        else{
            countWrong++;
        }
    }
    if(!firstSampleFound){
        firstRaisingPos = dWrongPixelValue;
        firstFallingPos = dWrongPixelValue;
    }
    lastRaisingPos = p_raisingEdges[lastValidSampleIndex];
    lastFallingPos = p_fallingEdges[lastValidSampleIndex];
}

/***************************************************************************
 * Destructor:
 * *************************************************************************/
BDRStraceExtracted::~BDRStraceExtracted(){
    delete[] p_raisingEdges;
    delete[] p_fallingEdges;
}




/***************************************************************************
 * reinitLastValidPos:
 * 
 * *************************************************************************/
void BDRStraceExtracted::reinitLastValidPos(){
    lastRaisingPos = p_raisingEdges[lastValidSampleIndex];
    lastFallingPos = p_fallingEdges[lastValidSampleIndex];
}



/***************************************************************************
 * addSample: add a sample in the end of the trace
 *            the values are in range
 *            check the deviation with the last valid sample. if deviation 
 *            is > BDRS_MAX_SPACE_BETWEEN_SAMPLES pixels, then the new
 *            sample is BDRS_SPACE_BETWEEN_SAMPLES further. This avoid the
 *            small cuts of misleading the extraction
 * 
 * *************************************************************************/
void BDRStraceExtracted::addSample(st_white_pixels range, int time){
    lastValidSampleIndex = time-startIndex;
    //check if correct
    if(traceLength == lastValidSampleIndex){
        //check if not too much deviation
        if(fabs(range.start-lastRaisingPos) > MAX_SPACE_BETWEEN_SAMPLES){
            if(range.start > lastRaisingPos){
                p_raisingEdges[lastValidSampleIndex] = lastRaisingPos + 
                                                       SPACE_BETWEEN_SAMPLES;
            }
            else{
                p_raisingEdges[lastValidSampleIndex] = lastRaisingPos - 
                                                       SPACE_BETWEEN_SAMPLES;
            }
        }
        else{
            p_raisingEdges[lastValidSampleIndex] = range.start;
        }
        if(fabs(range.stop-lastFallingPos) > MAX_SPACE_BETWEEN_SAMPLES){
            if(range.stop > lastFallingPos){
                p_fallingEdges[lastValidSampleIndex] = lastFallingPos + 
                                                       SPACE_BETWEEN_SAMPLES;
            }
            else{
                p_fallingEdges[lastValidSampleIndex] = lastFallingPos - 
                                                       SPACE_BETWEEN_SAMPLES;
            }
        }
        else{
            p_fallingEdges[lastValidSampleIndex] = range.stop;
        }
        //save last sample
        lastRaisingPos = p_raisingEdges[lastValidSampleIndex];
        lastFallingPos = p_fallingEdges[lastValidSampleIndex];
        if(lastRaisingPos < mostLeftPos){
            mostLeftPos = lastRaisingPos;
        }
        if(lastFallingPos > mostRightPos){
            mostRightPos = lastFallingPos;
        }
        countCorrect++;
        traceLength++;
    }
}



/***************************************************************************
 * addInvalidSample: add a sample with the value -1
 * 
 * *************************************************************************/
void BDRStraceExtracted::addInvalidSample(int time){
    if(traceLength == time-startIndex){
        p_raisingEdges[traceLength] = dWrongPixelValue;
        p_fallingEdges[traceLength] = dWrongPixelValue;
        countWrong++;
        traceLength++;
    }
}



/***************************************************************************
 * getQuality: returns que ratio validSamples/totSamples
 * 
 * *************************************************************************/
double BDRStraceExtracted::getQuality(){
    if(countCorrect==0){
        return (0);
    }
    
    return ((double)countCorrect/(double)(countCorrect+countWrong));
}



/***************************************************************************
 * correctDeviation: correct the last valid samples with the mean deviation
 *                   of all the traces
 * 
 * *************************************************************************/
void BDRStraceExtracted::correctDeviation(double deviation){
    lastRaisingPos += deviation;
    lastFallingPos += deviation;
}











/////////////////////////////////////////////////////////////////////////////
//      CLASS BDRStraceExtractionCollection
/////////////////////////////////////////////////////////////////////////////

/***************************************************************************
 * Constructor
 * *************************************************************************/
BDRStraceExtraction::BDRStraceExtraction(){
    totNbOfTraces = 0;
    nbOfDoubleTraces = 0;
    currentStopTime = 0;
    //resetBooleans();
    
        totDev = 0;
    totNbDev = 0;
}

/***************************************************************************
 * Destructor
 * *************************************************************************/
BDRStraceExtraction::~BDRStraceExtraction(){
    BDRSdoubleTraceListIteratorType    itr;

    for(itr=doubleTraceCollection.begin(); 
        itr!=doubleTraceCollection.end(); itr++){
        delete (*itr);         
    } 
    doubleTraceCollection.clear();
    validTraceList.clear();
}



/***************************************************************************
 * dispatchTraces: find for each candidates the corresponding trace to
 *                 complete.
 * 
 * *************************************************************************/
void BDRStraceExtraction::dispatchCandidates(st_line_info* candidates,int time){
    int j, startIdx, stopIdx;
    
    //reset control booleans
    resetIfDoubleTraceIsProcessed();
    //go through all the doubleTraces
    for(j=0; j<nbOfDoubleTraces; j++){
        //find the candidates that could be linked to current doubleTrace
        startIdx = 0;
        while(startIdx < candidates->nb_white_pixels &&
              candidates->p_white_pixels[startIdx].start < 
              doubleTraces[j]->getDownLimit()){startIdx++;}
        stopIdx = startIdx;
        while(stopIdx < candidates->nb_white_pixels &&
              candidates->p_white_pixels[stopIdx].stop < 
              doubleTraces[j]->getUpLimit()){stopIdx++;}
        stopIdx--;

        //if doubleTrace still not complete
        if(doubleTraces[j]->getOuterTrace() == NULL || 
           doubleTraces[j]->getInnerTrace() == NULL){
            bestFitAndCreateNewTrace(candidates, startIdx, stopIdx, 
                                     doubleTraces[j], j, time);
        }
        else{
            bestFit(candidates, startIdx, stopIdx, doubleTraces[j], j, time);
        }
    }
    
    //complete with invalid values the traces having no corresponding candidate
    for(j=0; j<nbOfDoubleTraces; j++){        
        if(doubleTraces[j]->getOuterTrace() != NULL &&
           !doubleTraceIsProcessed[j].outerTraceProcessed){
            doubleTraces[j]->getOuterTrace()->addInvalidSample(time);
        }
        if(doubleTraces[j]->getInnerTrace() != NULL &&
           !doubleTraceIsProcessed[j].innerTraceProcessed){
            doubleTraces[j]->getInnerTrace()->addInvalidSample(time);
        }
    }
}



/***************************************************************************
 * setNoPointDetected: if a line has not point detected
 * 
 * *************************************************************************/
void BDRStraceExtraction::setNoPointDetected(int time){
    BDRStraceExtractedListIteratorType itr;
    
    for(itr=validTraceList.begin(); itr!=validTraceList.end(); itr++){
        (*itr)->addInvalidSample(time);
    }
}



/***************************************************************************
 * initTraces: creates the first doubleTraces and dispath the first samples
 *             into the created doubleTraces
 *             shall not be called if nbOfTraces < 1
 * 
 * *************************************************************************/
void BDRStraceExtraction::initTraces(double *histMax, int nbOfTraces, 
                                        st_line_info* candidates, int time){
    int i;
    
    //create doubleTraces
    for(i=0; i<nbOfTraces; i++){
        doubleTraceCollection.push_back(new BDRSdoubleTrace(histMax[i]));
        doubleTraces[i] = doubleTraceCollection.back();
    }
    nbOfDoubleTraces = nbOfTraces;
    
    resetIfTraceInvalid();
    //check spacing between traces
    traceIsInvalid[0] = false;
    traceIsInvalid[nbOfDoubleTraces-1] = false;
    for(i=1; i<nbOfDoubleTraces-1; i++){
        if(doubleTraces[i]->getLastDoubleTracePos() -
           doubleTraces[i-1]->getLastDoubleTracePos() >=
           BDRS_SPACE_BETWEEN_TRACES &&
           doubleTraces[i+1]->getLastDoubleTracePos() -
           doubleTraces[i]->getLastDoubleTracePos() >=
           BDRS_SPACE_BETWEEN_TRACES){
            
            traceIsInvalid[i] = false;
           }    
    }
    
    //remove invalid double traces
    for(i=0; i<nbOfDoubleTraces; i++){
        if(traceIsInvalid[i]){
            nbOfDoubleTraces--;
            doubleTraceCollection.remove(doubleTraces[i]);
            delete (doubleTraces[i]);
            while(i<nbOfDoubleTraces){
                doubleTraces[i] = doubleTraces[i+1];
                traceIsInvalid[i] = traceIsInvalid[i+1];
                i++;
            }
            i=-1;
        }
    }
    
    
    
    
    
    //add the first samples
    dispatchCandidates(candidates, time);    
}



/***************************************************************************
 * updateTraces: compare the new maximums of the histogram with the existing
 *               doubleTraces.
 *               update the existing ones
 *               correct deviation of the ones that does exist anylonger
 *               create new double traces if detected
 * 
 * *************************************************************************/
void BDRStraceExtraction::updateTraces(int nb, double *histMax, int time){
    int doubleTraceIdx, histMaxIdx;
    
    //reset control booleans
    resetIfDoubleTraceInvalid();
    resetIfTraceIsToBeAdded();
    deviation = 0;
    nbForDeviation = 0;
    
    //update the existing traces limits and detect new traces
    //for each new maximum detected
    for(int i = 0; i < nb; i++){
        //find if corresponding doubleTrace already exists
        doubleTraceIdx = findNearestDoubleTraceFrom(histMax[i]);
        histMaxIdx = findNearestHistMaxFrom(doubleTraceIdx, histMax, nb);
        //test if doubleTrace already exists
        if(histMaxIdx == i){
            if(spaceBetweenTracesIsOK(histMax[i], doubleTraceIdx)){
                //update doubleTrace
                doubleTraceIsInvalid[doubleTraceIdx] = false;
                deviation += histMax[i] - doubleTraces[
                                       doubleTraceIdx]->getLastDoubleTracePos();
                nbForDeviation++;
                doubleTraces[doubleTraceIdx]->updateLastDoubleTracePos(
                                                                    histMax[i]);
            }
        }
        else{
            //new doubleTrace will be created later
            traceIsToBeAdded[i] = true;
        }
    }
    
    //Correct deviation of invalid traces
    deviation /= nbForDeviation;
    totDev += deviation;
    totNbDev++;
    if(nbForDeviation > 0)
    {
        for(int i = 0; i < nbOfDoubleTraces; i++)
        {
            if(doubleTraceIsInvalid[i]) {
                doubleTraces[i]->correctDeviation(deviation);
            }
        }
    }
    
    //check new traces and add them if necessary
    for(int i = 0; i < nb; i++)
    {
        if(traceIsToBeAdded[i])
            addNewDoubleTrace(histMax[i]);
    }
    
    //check if no overlapping
    for(int i = 1; i < nbOfDoubleTraces-1; i++)
    {
        if(doubleTraces[i]->getLastDoubleTracePos() < doubleTraces[i-1]->getLastDoubleTracePos() ||
           doubleTraces[i]->getLastDoubleTracePos() > doubleTraces[i+1]->getLastDoubleTracePos())
        {
            vaLog.Print(vaError, "overlapping doubleTraces in ring %i, chunk %i, line %i\n",
                                 vaParameters.getRingNumber(),
                                 vaParameters.getCurrentChunkNumber(),
                                 time);
            vaLog.CloseLogFile();
            exit(EXIT_FAILURE);            
        }    
    }
}



/*****************************************************************************
 * sortAccordingToScore: condition used in STD stable_sort() method
 *                       to sort the doubleTraces from the most on the left 
 *                       to the most on the right
 * 
*****************************************************************************/
bool sortAccordingToPos(pBDRSdoubleTrace obj1, pBDRSdoubleTrace obj2){
    return (obj1->getLastDoubleTracePos() < obj2->getLastDoubleTracePos());
}



/*****************************************************************************
 * spaceBetweenTracesIsOK: 
 * 
*****************************************************************************/
bool BDRStraceExtraction::spaceBetweenTracesIsOK(double newPos, int idx){
    bool spaceOK = true;
    
    if(idx == 0){
        //first trace
        if(nbOfDoubleTraces > 1){
            if(doubleTraces[idx+1]->getLastDoubleTracePos() <
            BDRS_SPACE_BETWEEN_TRACES){
            
                spaceOK = false;
            }
        }
    }
    else if(idx == nbOfDoubleTraces-1){
        //last trace
        if(newPos-doubleTraces[idx-1]->getLastDoubleTracePos() <
           BDRS_SPACE_BETWEEN_TRACES){
            
            spaceOK = false;
        }
    }
    else{
        //middle trace
        if(doubleTraces[idx+1]->getLastDoubleTracePos()-newPos <
           BDRS_SPACE_BETWEEN_TRACES
           ||
           newPos-doubleTraces[idx-1]->getLastDoubleTracePos() <
           BDRS_SPACE_BETWEEN_TRACES){
            
            spaceOK = false;
        }
    }
    
    return spaceOK;
}


/*****************************************************************************
 * resetIfTraceIsToBeAdded: reset control boolean
 * 
*****************************************************************************/
void BDRStraceExtraction::resetIfTraceIsToBeAdded(){
    int i;
    
    for(i=0; i<BDRS_MAX_NB_OF_TRACES; i++){
        traceIsToBeAdded[i] = false;
    }
}



/*****************************************************************************
 * resetIfDoubleTraceInvalid: reset control boolean
 * 
*****************************************************************************/
void BDRStraceExtraction::resetIfDoubleTraceInvalid(){
    int i;
    
    for(i=0; i<BDRS_MAX_NB_OF_TRACES; i++){
        doubleTraceIsInvalid[i] = true;
    }
}



/*****************************************************************************
 * resetIfTraceInvalid: reset control boolean
 * 
*****************************************************************************/
void BDRStraceExtraction::resetIfTraceInvalid(){
    int i;
    
    for(i=0; i<BDRS_MAX_NB_OF_TRACES; i++){
        traceIsInvalid[i] = true;
    }
}



/*****************************************************************************
 * resetIfDoubleTraceIsProcessed: reset control boolean
 * 
*****************************************************************************/
void BDRStraceExtraction::resetIfDoubleTraceIsProcessed(){
    int i;
    
    for(i=0; i<BDRS_MAX_NB_OF_TRACES; i++){
        doubleTraceIsProcessed[i].innerTraceProcessed = false;
        doubleTraceIsProcessed[i].outerTraceProcessed = false;
    }
}



/*****************************************************************************
 * addNewDoubleTrace: find wheter the new trace will be in the beginning,
 *                    the middle, or the end of the doubleTraces list.
 *                    check if it is far enough of its futur neighbours
 * 
*****************************************************************************/
void BDRStraceExtraction::addNewDoubleTrace(double newPos){
    bool traceAdded = false;
    int i=0;
    
    //find the future position of the new doubleTrace
    while(i<nbOfDoubleTraces && 
          newPos > doubleTraces[i]->getLastDoubleTracePos()){
        i++;
    }
    
    if(i==0){
        //trace could be in the beginning of the ring
        if(doubleTraces[i]->getLastDoubleTracePos()-newPos >=
           BDRS_SPACE_BETWEEN_TRACES){
            doubleTraceCollection.push_back(new BDRSdoubleTrace(newPos));
            doubleTraces[nbOfDoubleTraces] = doubleTraceCollection.back();
            nbOfDoubleTraces++;
            traceAdded = true;
        }
    }
    else if(i<nbOfDoubleTraces){
        //trace could be in the middle of the ring
        if(doubleTraces[i]->getLastDoubleTracePos()-newPos >=
           BDRS_SPACE_BETWEEN_TRACES &&
           newPos-doubleTraces[i-1]->getLastDoubleTracePos() >=
           BDRS_SPACE_BETWEEN_TRACES){
            doubleTraceCollection.push_back(new BDRSdoubleTrace(newPos));
            doubleTraces[nbOfDoubleTraces] = doubleTraceCollection.back();
            nbOfDoubleTraces++;
            traceAdded = true;
        }
    }
    else{
        //trace could be in the end of the ring
        if(newPos-doubleTraces[i-1]->getLastDoubleTracePos() >=
           BDRS_SPACE_BETWEEN_TRACES){
            doubleTraceCollection.push_back(new BDRSdoubleTrace(newPos));
            doubleTraces[nbOfDoubleTraces] = doubleTraceCollection.back();
            nbOfDoubleTraces++;
            traceAdded = true;
        }
    }
    
    // sort the doubleTraces list
    if(traceAdded){
        stable_sort(&(doubleTraces[0]), &(doubleTraces[nbOfDoubleTraces]), 
                    sortAccordingToPos);
    }

}



/*****************************************************************************
 * findNearestHistMaxFrom: find the nearest histogram max from the 
 *                         doubleTrace idx.
 * 
*****************************************************************************/
int BDRStraceExtraction::findNearestHistMaxFrom(int idx, double *histMax, 
                                                   int nbMax){
    int retVal = 0;
    bool isFound = false;
    double lastDoubleTrace, diff, min = DBL_MAX;
    
    lastDoubleTrace = doubleTraces[idx]->getLastDoubleTracePos();

    for(int i = 0; i < nbMax && !isFound; i++)
    {
        diff = fabs(lastDoubleTrace - histMax[i]);
        if(diff < min)
        {
            retVal = i;
            min = diff;
        }
        else
            isFound = true;
    }
    
    return retVal;
}

/*****************************************************************************
 * findNearestDoubleTraceFrom: find the nearest doubleTrace from the 
 *                             histogram max in argument
 * 
*****************************************************************************/
int BDRStraceExtraction::findNearestDoubleTraceFrom(double newPos)
{
    int retVal = 0;
    bool isFound = false;
    double diff, min = DBL_MAX;
    
    for(int i = 0; i < nbOfDoubleTraces && !isFound; i++)
    {
        diff = fabs(doubleTraces[i]->getLastDoubleTracePos() - newPos);

        if(diff < min)
        {
            retVal = i;
            min = diff;
        }
        else
            isFound = true;
    }
    
    return retVal;
}

/*****************************************************************************
 * bestFit: place the candidates number startIdx to stopIdx into the
 *          correct trace.
 * 
*****************************************************************************/
void BDRStraceExtraction::bestFit(st_line_info* candidates, int startIdx, 
                                     int stopIdx, pBDRSdoubleTrace trace, 
                                     int traceNb, int time){
    int i;
    double min1, min2, temp1, temp2;
    st_white_pixels range1, range2;
    bool outerIsHalfComplete=false, innerIsHalfComplete=false;
    
    //exit if no new candidates
    if(candidates->nb_white_pixels < 1){return;}
    
    //if only outer exists
    if(trace->getOuterTrace() != NULL && trace->getInnerTrace() == NULL){
        //find closest raising point for outerTrace
        min1 = DBL_MAX;
        for(i=startIdx; i<=stopIdx; i++){
            if(fabs(candidates->p_white_pixels[i].start -
               trace->getOuterTrace()->getLastRaisingPos()) < min1){
                min1 = fabs(candidates->p_white_pixels[i].start -
                           trace->getOuterTrace()->getLastRaisingPos());
                range1.start = candidates->p_white_pixels[i].start;
            }
        }
        //find closest falling point  for outerTrace
        min1 = DBL_MAX;
        for(i=startIdx; i<=stopIdx; i++){
            if(fabs(candidates->p_white_pixels[i].stop -
               trace->getOuterTrace()->getLastFallingPos()) < min1){
                min1 = fabs(candidates->p_white_pixels[i].stop -
                           trace->getOuterTrace()->getLastFallingPos());
                range1.stop = candidates->p_white_pixels[i].stop;
            }
        }
        //complete existing trace or add invalid sample
        if(stopIdx-startIdx >= 0){
            trace->getOuterTrace()->addSample(range1, time);
        }
        else{
            trace->getOuterTrace()->addInvalidSample(time);
        }
        doubleTraceIsProcessed[traceNb].outerTraceProcessed = true;
    }
    
    //if only inner exists
    if(trace->getOuterTrace() == NULL && trace->getInnerTrace() != NULL){
        //find closest raising point for innerTrace
        min2 = DBL_MAX;
        for(i=startIdx; i<=stopIdx; i++){
            if(fabs(candidates->p_white_pixels[i].start -
               trace->getInnerTrace()->getLastRaisingPos()) < min2){
                min2 = fabs(candidates->p_white_pixels[i].start -
                           trace->getInnerTrace()->getLastRaisingPos());
                range2.start = candidates->p_white_pixels[i].start;
            }
        }
        //find closest falling point  for innerTrace
        min2 = DBL_MAX;
        for(i=startIdx; i<=stopIdx; i++){
            if(fabs(candidates->p_white_pixels[i].stop -
               trace->getInnerTrace()->getLastFallingPos()) < min2){
                min2 = fabs(candidates->p_white_pixels[i].stop -
                           trace->getInnerTrace()->getLastFallingPos());
                range2.stop = candidates->p_white_pixels[i].stop;
            }
        }
        //complete existing trace or add invalid sample
        if(stopIdx-startIdx >= 0){
            trace->getInnerTrace()->addSample(range2, time);
        }
        else{
            trace->getInnerTrace()->addInvalidSample(time);
        }
        doubleTraceIsProcessed[traceNb].innerTraceProcessed = true;
    }
    
    //if outer & inner exist
    if(trace->getOuterTrace() != NULL && trace->getInnerTrace() != NULL){
        //find closest raising from outer and inner traces
        min1 = DBL_MAX;
        min2 = DBL_MAX;
        for(i=startIdx; i<=stopIdx; i++){
            temp1 = fabs(candidates->p_white_pixels[i].start -
                         trace->getOuterTrace()->getLastRaisingPos());
            temp2 = fabs(candidates->p_white_pixels[i].start -
                         trace->getInnerTrace()->getLastRaisingPos());
            if(temp1 < temp2){
                if(temp1 < min1){
                    min1 = temp1;
                    range1.start = candidates->p_white_pixels[i].start;
                }
            }
            else{
                if(temp2 < min2){
                    min2 = temp2;
                    range2.start = candidates->p_white_pixels[i].start;
                }
            }
        }
        if(min1 < DBL_MAX)
            outerIsHalfComplete = true;
        if(min2 < DBL_MAX)
            innerIsHalfComplete = true;
        
        //find closest falling from outer and inner traces
        min1 = DBL_MAX;
        min2 = DBL_MAX;
        for(i=startIdx; i<=stopIdx; i++){
            temp1 = fabs(candidates->p_white_pixels[i].stop -
                         trace->getOuterTrace()->getLastFallingPos());
            temp2 = fabs(candidates->p_white_pixels[i].stop -
                         trace->getInnerTrace()->getLastFallingPos());
            if(temp1 < temp2){
                if(temp1 < min1){
                    min1 = temp1;
                    range1.stop = candidates->p_white_pixels[i].stop;
                }
            }
            else{
                if(temp2 < min2){
                    min2 = temp2;
                    range2.stop = candidates->p_white_pixels[i].stop;
                }
            }
        }
        
        //complete existing trace or add invalid sample
        if(stopIdx-startIdx >= 0){
            if(min1 < DBL_MAX && outerIsHalfComplete){
                trace->getOuterTrace()->addSample(range1, time);
            }
            else if(!doubleTraceIsProcessed[traceNb].outerTraceProcessed){
                trace->getOuterTrace()->addInvalidSample(time);
            }
            if(min2 < DBL_MAX && innerIsHalfComplete){
                trace->getInnerTrace()->addSample(range2, time);
            }
            else if(!doubleTraceIsProcessed[traceNb].innerTraceProcessed){
                trace->getInnerTrace()->addInvalidSample(time);
            }
        }
        else{
            trace->getOuterTrace()->addInvalidSample(time);
            trace->getInnerTrace()->addInvalidSample(time);
        }
        doubleTraceIsProcessed[traceNb].outerTraceProcessed = true;
        doubleTraceIsProcessed[traceNb].innerTraceProcessed = true;
    }
}



/*****************************************************************************
 * bestFitAndCreateNewTrace: create new trace if detected and complete
 *                           the other traces
 * 
*****************************************************************************/
void BDRStraceExtraction::bestFitAndCreateNewTrace(st_line_info* candidates, 
                                                      int startIdx, int stopIdx,
                                                      pBDRSdoubleTrace trace,
                                                      int traceNb, int time){
    int i, nbOfValidTraces;
    double tempStart, tempStop;
    st_line_info newCandidates;
    bool isFirst;

    newCandidates.nb_white_pixels=0;
    newCandidates.p_white_pixels = new st_white_pixels[BDRS_MAX_CANDIDATES];

    //count the number of potential new points
    resetIfTraceInvalid();
    nbOfValidTraces = 0;
    for(i=startIdx; i<=stopIdx ; i++){
        tempStop = candidates->p_white_pixels[i].stop;
        tempStart = candidates->p_white_pixels[i].start;
        //test if candidate is valid
        if((tempStop - tempStart) < BDRS_MAX_TRACE_WIDTH && 
           (tempStop - tempStart) > BDRS_MIN_TRACE_WIDTH){
            traceIsInvalid[i] = false;
            nbOfValidTraces++;
        }
    }
    //if nbOfValidTraces == 2
    if(nbOfValidTraces == 2){
        if(trace->getOuterTrace() != NULL && trace->getInnerTrace() == NULL){
            //only one 1 trace exists at the moment. if 1 out of the 2 
            //candidates is more on the left than the existing trace, invert
            //outer and inner trace
            isFirst = true;
            for(i=startIdx; i<=stopIdx; i++){
                if(!traceIsInvalid[i]){
                    if(candidates->p_white_pixels[i].stop < 
                       trace->getOuterTrace()->getLastRaisingPos()){
                        trace->invertTraces();
                    }
                    break;
                }
            }
        }
        isFirst = true;
        for(i=startIdx; i<=stopIdx ; i++){
            if(!traceIsInvalid[i] && isFirst && trace->getOuterTrace() == NULL){
                // create a new trace with the more on the left candidate
                if(trace->getInnerTrace() != NULL){
                    if(trace->getInnerTrace()->getLastRaisingPos() -
                       candidates->p_white_pixels[i].stop <
                       BDRS_DEFAULT_TRACE_WIDTH){
                        validTraceList.push_back(new BDRStraceExtracted(
                                                  candidates->p_white_pixels[i], 
                                                  time, currentStopTime));
                        trace->setOuterTrace(validTraceList.back());
                        doubleTraceIsProcessed[traceNb].outerTraceProcessed =
                                                                           true;
                        totNbOfTraces++;
                    }
                    else{
                        // save the candidate has not been used to init a trace 
                        newCandidates.p_white_pixels[
                                                 newCandidates.nb_white_pixels]= 
                                                 candidates->p_white_pixels[i];
                        newCandidates.nb_white_pixels++;
                    }
                }
                else{
                    validTraceList.push_back(new BDRStraceExtracted(
                                                  candidates->p_white_pixels[i], 
                                                  time, currentStopTime));
                    trace->setOuterTrace(validTraceList.back());
                    doubleTraceIsProcessed[traceNb].outerTraceProcessed = true;
                    totNbOfTraces++;
                }
            }
            else if(!traceIsInvalid[i] && !isFirst && 
                    trace->getInnerTrace() == NULL){
                // create a new trace with the more on the right candidate
                if(trace->getOuterTrace()->getLastFallingPos() <
                   candidates->p_white_pixels[i].start){
                    validTraceList.push_back(new BDRStraceExtracted(
                                                  candidates->p_white_pixels[i], 
                                                  time, currentStopTime));
                    trace->setInnerTrace(validTraceList.back());
                    doubleTraceIsProcessed[traceNb].innerTraceProcessed = true;
                    totNbOfTraces++;
                }
                else{
                    // save the candidate has not been used to init a trace 
                    newCandidates.p_white_pixels[newCandidates.nb_white_pixels]= 
                                                  candidates->p_white_pixels[i];
                    newCandidates.nb_white_pixels++;
                }
            }
            else{
                // save the candidate has not been used to init a trace 
                newCandidates.p_white_pixels[newCandidates.nb_white_pixels] = 
                                                  candidates->p_white_pixels[i];
                newCandidates.nb_white_pixels++;
            }
            if(!traceIsInvalid[i]){
                isFirst = false;
            }
        }
    }
    //if nbOfValidTraces == 1
    else if(nbOfValidTraces == 1){
        for(i=startIdx; i<=stopIdx ; i++){
            if(!traceIsInvalid[i]){
                if(trace->getOuterTrace() == NULL){
                    //outer == NULL so is inner: create a new outer trace
                    validTraceList.push_back(new BDRStraceExtracted(
                                                  candidates->p_white_pixels[i], 
                                                  time, currentStopTime));
                    trace->setOuterTrace(validTraceList.back());
                    doubleTraceIsProcessed[traceNb].outerTraceProcessed = true;
                    totNbOfTraces++;
                }
                else if(trace->getInnerTrace() == NULL){
                    //only inner == NULL so is inner
                    if(candidates->p_white_pixels[i].start > 
                       trace->getOuterTrace()->getLastFallingPos()){
                        //create a new inner trace if point if more on the right
                        //than last outer sample
                        validTraceList.push_back(new BDRStraceExtracted(
                                                  candidates->p_white_pixels[i], 
                                                  time, currentStopTime));
                        trace->setInnerTrace(validTraceList.back());
                        doubleTraceIsProcessed[traceNb].innerTraceProcessed = 
                                                                           true;
                        totNbOfTraces++;
                    }
                    else if(candidates->p_white_pixels[i].stop < 
                       trace->getOuterTrace()->getLastRaisingPos()){
                        //invert inner and outer
                        //create a new outer trace if point if more on the left
                        //than last outer sample
                        trace->invertTraces();
                        validTraceList.push_back(new BDRStraceExtracted(
                                                  candidates->p_white_pixels[i], 
                                                  time, currentStopTime));
                        trace->setOuterTrace(validTraceList.back());
                        doubleTraceIsProcessed[traceNb].outerTraceProcessed = 
                                                                           true;
                        totNbOfTraces++;
                    }
                    else{
                        // save the candidate has not been used to init a trace
                        newCandidates.p_white_pixels[
                                                newCandidates.nb_white_pixels] = 
                                                  candidates->p_white_pixels[i];
                        newCandidates.nb_white_pixels++;
                    }
                }
            }
        }
    }
    else{
        // save the candidate has not been used to init a trace
        for(i=startIdx; i<=stopIdx ; i++){
            newCandidates.p_white_pixels[newCandidates.nb_white_pixels] = 
                                                  candidates->p_white_pixels[i];
            newCandidates.nb_white_pixels++;
        }
    }
    
    // dispatch the candidates that have not been used to init a trace
    bestFit(&newCandidates, 0, newCandidates.nb_white_pixels, trace, traceNb, 
            time);
    
    delete[] newCandidates.p_white_pixels;
}



/*****************************************************************************
* reorganiseTraces: divides trace being cut by another chunk.
* 
******************************************************************************/
void BDRStraceExtraction::reorganiseTraces(){
    large_index_t i, j=0, k, resizeFactor, nbCol, chunkNumber, firstIndex;
    int xPos, yPos, lastYpos, coordToTest, lastDoubleTraceItr;
    int ringLeftBorder, nbOfMeanValues, nbOfNewTraces, nbOfLastTraces=0;
    bool emptyDoubleTrace, shallDivideTrace; //, isFirst = true;
    double outerRais, innerRais, outerFall, innerFall, meanTraceSize; 
    
    int lastdoubleTrace, traceNb, firstStep, lastIdx;
    int outerStartIndex, innerStartIndex, outerStopIndex, innerStopIndex;
    pBDRStraceExtracted outerTrace, innerTrace;
    bool outerIsFirst;
    
    lastDoubleTraceItr = iWrongPixelValue;
    resizeFactor = vaParameters.getDecimationFactor();
    nbCol = vaParameters.getCracksNbCol();
    chunkNumber = vaParameters.getCurrentChunkNumber();
    ringLeftBorder = vaParameters.getDecimatedRingLeftBorder();
    
    lastdoubleTrace = nbOfDoubleTraces;
    //printf("ok to start reorganise\n"); fflush(stdout);
    for(traceNb=0; traceNb<lastdoubleTrace; traceNb++){
       // printf("dtraces %i out of %i reorganised\n",traceNb, lastdoubleTrace);
        outerTrace = doubleTraces[traceNb]->getOuterTrace();
        innerTrace = doubleTraces[traceNb]->getInnerTrace();
        
        i=0; nbOfNewTraces=0; firstIndex=0; nbOfMeanValues=0; meanTraceSize=0;
        
        emptyDoubleTrace = false;
        //detect if outer and inner traces begin at the same index
        if(outerTrace == NULL){
            if(innerTrace == NULL){
                 emptyDoubleTrace = true;
            }
            else{
                firstStep = innerTrace->getStartIndex();
                outerIsFirst = false;
                lastIdx = innerTrace->getTraceLength();
            }
        }
        else{
            if(innerTrace == NULL){
                firstStep = outerTrace->getStartIndex();
                outerIsFirst = true;
                lastIdx = outerTrace->getTraceLength();
            }
            else{
                if(outerTrace->getStartIndex() > innerTrace->getStartIndex()){
                    firstStep = outerTrace->getStartIndex() - 
                                innerTrace->getStartIndex();
                    outerIsFirst = false;
                }
                else{
                    firstStep = innerTrace->getStartIndex() - 
                                outerTrace->getStartIndex();
                    outerIsFirst = true;
                }
                lastIdx = max(outerTrace->getStartIndex() +
                              outerTrace->getTraceLength(),
                              innerTrace->getStartIndex() +
                              innerTrace->getTraceLength());
                if(outerIsFirst){
                    lastIdx -= outerTrace->getStartIndex();
                }
                else{
                    lastIdx -= innerTrace->getStartIndex();
                }
            }
        }
    if(!emptyDoubleTrace){
        //start reorganising
        while(i<lastIdx){
           // printf("i=%i out of %i\n",i, lastIdx);
            loadSamples(&outerRais, &outerFall, &innerRais, &innerFall,
                        outerTrace, innerTrace, outerIsFirst, firstStep, i);
            //while one of the trace sample is defined
            while(i<lastIdx && (outerRais>0 || innerRais>0)){
                if(outerRais >0){
                    meanTraceSize += (outerFall - outerRais);
                    nbOfMeanValues++;
                }
                if(innerRais >0){
                    meanTraceSize += (innerFall - innerRais);
                    nbOfMeanValues++;
                }
                i++;
                loadSamples(&outerRais, &outerFall, &innerRais, &innerFall,
                            outerTrace, innerTrace, outerIsFirst, firstStep, i);
            }
            j=0;
            //while both of the traces samples are undefined
            while(i<lastIdx && outerRais<=0 && innerRais<=0){
                i++; j++;
                loadSamples(&outerRais, &outerFall, &innerRais, &innerFall,
                            outerTrace, innerTrace, outerIsFirst, firstStep, i);
            }
            //test if end of trace reached
            if(nbOfNewTraces==0 && i==lastIdx){
                break;//no division has been found
            }
            //test cut length
            if(j>BDRS_MAXCUTLENGTH && i<lastIdx){    
                //chercher les coordonnées du point a tester
                k=0; xPos=0;
                loadSamples(&outerRais, &outerFall, &innerRais, &innerFall,
                            outerTrace, innerTrace, outerIsFirst, firstStep, i);
                if(outerRais > 0){xPos+=(int)outerRais; k++;}
                if(outerFall > 0){xPos+=(int)outerFall; k++;}
                if(innerRais > 0){xPos+=(int)innerRais; k++;}
                if(innerFall > 0){xPos+=(int)innerFall; k++;}
                loadSamples(&outerRais, &outerFall, &innerRais, &innerFall,
                        outerTrace, innerTrace, outerIsFirst, firstStep, i-j-1);
                if(outerRais > 0){xPos+=(int)outerRais; k++;}
                if(outerFall > 0){xPos+=(int)outerFall; k++;}
                if(innerRais > 0){xPos+=(int)innerRais; k++;}
                if(innerFall > 0){xPos+=(int)innerFall; k++;}
                xPos /= (k*resizeFactor);
                if(outerIsFirst){
                    yPos = (i-j+outerTrace->getStartIndex()) / resizeFactor;
                    lastYpos = (i+outerTrace->getStartIndex()) / resizeFactor;
                }
                else{
                    yPos = (i-j+innerTrace->getStartIndex()) / resizeFactor;
                    lastYpos = (i+innerTrace->getStartIndex()) / resizeFactor;
                }
                //test si point fait partie d'un autre chunk
                shallDivideTrace = false;
                while(yPos <= lastYpos){
                    coordToTest = bdrsAttr.cracksDefinition->data.ptr[
                                                                yPos *
                                                                nbCol +
                                                                xPos +
                                                                ringLeftBorder];
                    if((coordToTest != chunkNumber+1 && 
                       coordToTest != MINPIXELVALUE &&
                       coordToTest != MAXPIXELVALUE)
                       ||
                       j>10*BDRS_MAXCUTLENGTH){
                        shallDivideTrace = true;
                        break;
                    }
                    yPos++;
                }
                
                if(shallDivideTrace){
                    //créé une nouvelle trace
                    if(nbOfMeanValues < 10) // magic number. lionel
                        addTraceToList(doubleTraces[traceNb], i, j, firstIndex, 
                                                      BDRS_DEFAULT_TRACE_WIDTH);
                    else
                       addTraceToList(doubleTraces[traceNb], i, j, firstIndex, 
                                                (meanTraceSize/nbOfMeanValues));
                    setNeighbourhood(doubleTraceCollection.back(),
                                     lastDoubleTraceItr, nbOfLastTraces);
                    nbOfNewTraces++; firstIndex = i;
                }
            }
        }
        if(nbOfNewTraces!=0){// || i!=lastIdx){
            //dernier bout de trace a sauver (trace a été divisée)
            if(nbOfMeanValues < 10)   //magic number. lionel
                addTraceToList(doubleTraces[traceNb], i, j, firstIndex,
                                                      BDRS_DEFAULT_TRACE_WIDTH);
            else
                addTraceToList(doubleTraces[traceNb], i, j, firstIndex, 
                                                (meanTraceSize/nbOfMeanValues));
            setNeighbourhood(doubleTraceCollection.back(), lastDoubleTraceItr, 
                             nbOfLastTraces);
            //sauve un pointer sur les nouvelles traces
            lastDoubleTraceItr = nbOfDoubleTraces;
            nbOfLastTraces = ++nbOfNewTraces;
            while(nbOfNewTraces > 0){
                lastDoubleTraceItr--;
                nbOfNewTraces--;
            }
            doubleTraces[traceNb]->setTraceInvalid();
        }
        else{
            //trace non-divisée.
            if(outerTrace == NULL){
                //shouldn't happen
            }
            else if(innerTrace == NULL){
                doubleTraces[traceNb]->setStartTime(
                                                   outerTrace->getStartIndex());
                doubleTraces[traceNb]->setStopTime(outerTrace->getStartIndex() +
                                                   outerTrace->getTraceLength()-
                                                   j-1);
                doubleTraces[traceNb]->setTraceLength();
                doubleTraces[traceNb]->getOuterTrace()->setTraceLength(
                    doubleTraces[traceNb]->getOuterTrace()->getTraceLength()-j);
            }
            else{
                outerStartIndex = outerTrace->getStartIndex();
                innerStartIndex = innerTrace->getStartIndex();
                outerStopIndex = outerStartIndex + 
                                 outerTrace->getTraceLength() - 1;
                innerStopIndex = innerStartIndex + 
                                 innerTrace->getTraceLength() - 1;
                doubleTraces[traceNb]->setStartTime(min(outerStartIndex,
                                                        innerStartIndex));
                doubleTraces[traceNb]->setStopTime(max(outerStopIndex - j,
                                                       innerStopIndex - j));
                doubleTraces[traceNb]->setTraceLength();   
                doubleTraces[traceNb]->getOuterTrace()->setTraceLength(
                    doubleTraces[traceNb]->getOuterTrace()->getTraceLength()-j);
                doubleTraces[traceNb]->getInnerTrace()->setTraceLength(
                    doubleTraces[traceNb]->getInnerTrace()->getTraceLength()-j);
            }

            setNeighbourhood(doubleTraces[traceNb], lastDoubleTraceItr, 
                             nbOfLastTraces);
            lastDoubleTraceItr = traceNb; 
            nbOfLastTraces = 1;
            if(nbOfMeanValues < 10) //magic number. lionel
                doubleTraces[traceNb]->setMeanSize(BDRS_DEFAULT_TRACE_WIDTH);
            else
                doubleTraces[traceNb]->setMeanSize(meanTraceSize /
                                                   nbOfMeanValues);
        }
        //isFirst = false;
    }
    }
}



/*************************************************************
* loadSamples:
* 
**************************************************************/
void BDRStraceExtraction::loadSamples(double *outerRais, double *outerFall,
                                      double *innerRais, double *innerFall,
                                      pBDRStraceExtracted outerTrace,
                                      pBDRStraceExtracted innerTrace,
                                      bool outerIsFirst, int firstStep, int i){
    if(outerIsFirst){
        if(i<outerTrace->getTraceLength()){
            (*outerRais) = outerTrace->getRaisingEdge(i);
            (*outerFall) = outerTrace->getFallingEdge(i);
        }
        else{
            (*outerRais) = dWrongPixelValue; (*outerFall) = dWrongPixelValue;
        }
        if(i>=firstStep && innerTrace !=NULL && i-firstStep<innerTrace->getTraceLength()){
            (*innerRais) = innerTrace->getRaisingEdge(i-firstStep);
            (*innerFall) = innerTrace->getFallingEdge(i-firstStep);
        }
        else{
            (*innerRais) = dWrongPixelValue; (*innerFall) = dWrongPixelValue;
        }
    }
    else{
        if(innerTrace !=NULL && i<innerTrace->getTraceLength()){
            (*innerRais) = innerTrace->getRaisingEdge(i);
            (*innerFall) = innerTrace->getFallingEdge(i);
        }
        else{
            (*innerRais) = dWrongPixelValue; (*innerFall) = dWrongPixelValue;
        }
        if(i>=firstStep && i-firstStep<outerTrace->getTraceLength()){
            (*outerRais) = outerTrace->getRaisingEdge(i-firstStep);
            (*outerFall) = outerTrace->getFallingEdge(i-firstStep);
        }
        else{
            (*outerRais) = dWrongPixelValue; (*outerFall) = dWrongPixelValue;
        }
    }
}


/*************************************************************
* addTraceToList:
* ajoute les traces divisée a validTraceList
**************************************************************/
void BDRStraceExtraction::addTraceToList(pBDRSdoubleTrace trace, int i, int j,
                                         int firstIndex, double meanTraceSize){
    double *fallingEdges, *raisingEdges;
    pBDRStraceExtracted newOuter, newInner;
    int outerLength, innerLength, outerFirstIndex, innerFirstIndex;
    int outerTemp, innerTemp;
    
    //init indices
    if(trace->getOuterTrace() == NULL){
        innerLength = i-j-firstIndex;
        outerLength = 0;
        innerFirstIndex = firstIndex;
        outerFirstIndex = iWrongPixelValue;
    }
    else if(trace->getInnerTrace() == NULL){
        outerLength = i-j-firstIndex;
        innerLength = 0;
        outerFirstIndex = firstIndex;
        innerFirstIndex = iWrongPixelValue;
    }
    else{
        if(trace->getOuterTrace()->getStartIndex() <
           trace->getInnerTrace()->getStartIndex()){
            outerLength = i-j-firstIndex;
            innerLength = outerLength -
                          trace->getInnerTrace()->getStartIndex() +
                          trace->getOuterTrace()->getStartIndex();
            outerFirstIndex = firstIndex;
            innerFirstIndex = firstIndex -
                              trace->getInnerTrace()->getStartIndex() +
                              trace->getOuterTrace()->getStartIndex();
        }
        else{
            innerLength = i-j-firstIndex;
            outerLength = innerLength -
                          trace->getOuterTrace()->getStartIndex() +
                          trace->getInnerTrace()->getStartIndex();
            innerFirstIndex = firstIndex;
            outerFirstIndex = firstIndex -
                              trace->getOuterTrace()->getStartIndex() +
                              trace->getInnerTrace()->getStartIndex();
        }
    }    
    if(outerFirstIndex < 0){outerFirstIndex = 0;}
    else{outerLength = i-j-firstIndex;}
    if(innerFirstIndex < 0){innerFirstIndex = 0;}
    else{innerLength = i-j-firstIndex;}
        
    //outerTrace
    if(outerLength > 0){
        raisingEdges=new double[outerLength];
        fallingEdges=new double[outerLength];
        memcpy(raisingEdges, 
               &(trace->getOuterTrace()->getRaisingEdge()[outerFirstIndex]), 
               outerLength*sizeof(double));
        memcpy(fallingEdges, 
               &(trace->getOuterTrace()->getFallingEdge()[outerFirstIndex]), 
               outerLength*sizeof(double));
        outerTemp = outerFirstIndex + trace->getOuterTrace()->getStartIndex();
        newOuter = new BDRStraceExtracted(outerTemp, outerLength,
                                          raisingEdges, fallingEdges);
        validTraceList.push_back(newOuter);
    }
    else{
        newOuter = NULL;
        outerTemp = INT_MAX;
        outerLength = -INT_MAX;
    }
    
    //innerTrace
    if(innerLength > 0){
        raisingEdges=new double[innerLength];
        fallingEdges=new double[innerLength];
        memcpy(raisingEdges, 
               &(trace->getInnerTrace()->getRaisingEdge()[innerFirstIndex]), 
               innerLength*sizeof(double));
        memcpy(fallingEdges, 
               &(trace->getInnerTrace()->getFallingEdge()[innerFirstIndex]), 
               innerLength*sizeof(double));
        innerTemp = innerFirstIndex + trace->getInnerTrace()->getStartIndex();
        newInner = new BDRStraceExtracted(innerTemp, innerLength,
                                          raisingEdges, fallingEdges);
        validTraceList.push_back(newInner);
    }
    else{
        newInner = NULL;
        innerTemp = INT_MAX;
        innerLength = -INT_MAX;
    }
    
    //doubleTrace
    doubleTraceCollection.push_back(new BDRSdoubleTrace(newOuter, newInner,
                                                        meanTraceSize));
    doubleTraces[nbOfDoubleTraces] = doubleTraceCollection.back();
    doubleTraces[nbOfDoubleTraces]->setStartTime(min(outerTemp, innerTemp));
    doubleTraces[nbOfDoubleTraces]->setStopTime(max(outerTemp+outerLength-1,
                                                    innerTemp+innerLength-1));
    doubleTraces[nbOfDoubleTraces]->setTraceLength();
    nbOfDoubleTraces++;     
}



/********************************************************************
 * setNeighbourhood: update neighbourhood
 * 
 * *****************************************************************/
void BDRStraceExtraction::setNeighbourhood(pBDRSdoubleTrace tmpTrace, 
                                           int lastTracesIterator, 
                                           int nbOfLastTraces){
    pBDRSdoubleTrace tmpLastTrace;
    
    if(lastTracesIterator != iWrongPixelValue){
        while(nbOfLastTraces>0){
            tmpLastTrace = doubleTraces[lastTracesIterator];
            
            //test if tmpTrace and tmpLastTrace are neighbours
            if((tmpLastTrace->getStartTime() < 
                tmpTrace->getStartTime() + tmpTrace->getTraceLength()) &&
               (tmpTrace->getStartTime() <
                tmpLastTrace->getStartTime() + tmpLastTrace->getTraceLength())){
                    tmpTrace->getOuterNHood()->push_back(tmpLastTrace);
                    tmpLastTrace->getInnerNHood()->push_back(tmpTrace);
            }
            nbOfLastTraces--; lastTracesIterator++;
        }
    }
}




