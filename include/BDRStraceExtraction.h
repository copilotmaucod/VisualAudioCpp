/*-----------------------------------------------------------------------------
 BDRStraceExtraction.h

 Lionel Seydoux
 Version 1.0
 created: 2007 Fribourg
 last modified: 30.01.08

 Functions: stores the trace detected in VAring.cpp and stores them as 
            double traces.
------------------------------------------------------------------------------*/
#ifndef TRACECOLLECTION_LIONEL_H_
#define TRACECOLLECTION_LIONEL_H_


#include "VisualAudio.h"
#include "BDRS.h"



//constants declaration
static const int bdrsIDtoRINGNB = 10000;
static const int BDRS_MAX_NB_OF_TRACES = 150;




class   BDRStraceExtracted;        
typedef BDRStraceExtracted* pBDRStraceExtracted; 
typedef list <pBDRStraceExtracted>     BDRStraceExtractedListType;
typedef BDRStraceExtractedListType::iterator BDRStraceExtractedListIteratorType;

class   BDRSdoubleTrace;
typedef BDRSdoubleTrace*            pBDRSdoubleTrace;
typedef list <pBDRSdoubleTrace>     BDRSdoubleTraceListType;
typedef BDRSdoubleTraceListType::iterator   BDRSdoubleTraceListIteratorType;



typedef struct{
    bool    outerTraceProcessed;
    bool    innerTraceProcessed;
} DoubleTraceControl;




class BDRSdoubleTrace{
protected:
//general features
    int                     startTime;
    int                     stopTime;
    int                     traceLength;
    unsigned int            traceID;
    char                    cTraceIndex[vaTRACEIDLENGTH];
    double                  meanSize;
    bool                    isValid;   // whether the trace will be saved on HDD
//specific features
    pBDRStraceExtracted     outerTrace;
    pBDRStraceExtracted     innerTrace;
    double                  lastDoubleTracePos;
    double                  upLimit;
    double                  downLimit;
//neighbourhood
    BDRSdoubleTraceListType outerNHood;
    BDRSdoubleTraceListType innerNHood;
//characteristics
    double                  topMaxMagnitude;
    double                  topStdDeviation;
    double                  bottomMaxMagnitude;
    double                  bottomStdDeviation;
//static members    
    static int              nextStaticTraceIndex;


public:
    BDRSdoubleTrace(double initPos);
    BDRSdoubleTrace(pBDRStraceExtracted outerTrace,
                    pBDRStraceExtracted innerTrace, double meanSize);
    BDRSdoubleTrace(){};
    ~BDRSdoubleTrace();

    int     getTraceID(){return traceID;};
    char*   getStringTraceIndex();
    int     getStartTime(){return startTime;};
    int     getStopTime(){return stopTime;};
    int     getTraceLength(){return traceLength;};
    void    setStartTime(int time){startTime = time;};
    void    setStopTime(int time){stopTime = time;};
    void    setTraceLength(){traceLength = stopTime-startTime+1;};
    double  getMeanSize(){return meanSize;};
    void    setMeanSize(double size){meanSize = size;};
    void    setTraceValid();
    void    setTraceInvalid();
    bool    traceIsValid(){return isValid;};
    double  getQuality();

    double  getLastDoubleTracePos(){return lastDoubleTracePos;};
    double  getUpLimit(){return upLimit;};
    double  getDownLimit(){return downLimit;};
    pBDRStraceExtracted getOuterTrace(){return outerTrace;};
    pBDRStraceExtracted getInnerTrace(){return innerTrace;};
    void    setOuterTrace(pBDRStraceExtracted trace){outerTrace = trace;};
    void    setInnerTrace(pBDRStraceExtracted trace){innerTrace = trace;};
    
    void    updateLastDoubleTracePos(double pos);
    void    correctDeviation(double dev);
    void    invertTraces();
    void 	calculateTraceCharacteristics();
    double  getTopMaxMagnitude(){return topMaxMagnitude;};
    double  getBottomMaxMagnitude(){return bottomMaxMagnitude;};
    double  getTopStdDeviation(){return topStdDeviation;};
    double  getBottomStdDeviation(){return bottomStdDeviation;};
    
    BDRSdoubleTraceListType* getOuterNHood(){return &outerNHood;};
    BDRSdoubleTraceListType* getInnerNHood(){return &innerNHood;};
    
    static void setNextTraceIndexToStart(){nextStaticTraceIndex=1;};
    static int getNextTraceIndex(){return nextStaticTraceIndex++;};
};



class BDRStraceExtracted{
private:
    //basic features
    int         startIndex;     
    int         traceLength;    
    bool        isValid;

    //trace
    double*     p_raisingEdges; // array of the detected raising edges
    double*     p_fallingEdges; // array of the detected falling edges

    //statistics
    int     countWrong;
    int     countCorrect;
    int     lastValidSampleIndex;
    double  firstRaisingPos;
    double  firstFallingPos;
    double  lastRaisingPos;
    double  lastFallingPos;
    double  mostLeftPos;
    double  mostRightPos;


public:
    BDRStraceExtracted(st_white_pixels range, int startTime, int stopTime);
    BDRStraceExtracted(int _startIndex, int _traceLength,
                       double *_p_raisingEdges, double *_p_fallingEdges);
    BDRStraceExtracted(){};
    ~BDRStraceExtracted();
    
    int     getStartIndex()  {return startIndex;};
    void    setStartIndex(int idx)  {startIndex = idx;};
    int     getTraceLength() {return traceLength;};
    void    setTraceLength(int l){traceLength = l;};
    int     getLastValidSampleIndex(){return lastValidSampleIndex;};
    void    reinitLastValidPos();
    void    addSample(st_white_pixels range, int time);
    void    addInvalidSample(int time);
    double  getQuality();
    double  getMostLeftPos(){return mostLeftPos;};
    double  getMostRightPos(){return mostRightPos;};
    void    setMostLeftPos(double pos){mostLeftPos = pos;};
    void    setMostRightPos(double pos){mostRightPos = pos;};
    void    correctDeviation(double deviation);
    double  getLastRaisingPos(){return lastRaisingPos;};
    double  getLastFallingPos(){return lastFallingPos;};
    double  getFirstRaisingPos(){return firstRaisingPos;};
    double  getFirstFallingPos(){return firstFallingPos;};
    void    setLastRaisingPos(double pos){lastRaisingPos = pos;};
    void    setLastFallingPos(double pos){lastFallingPos = pos;};
    void    setFirstRaisingPos(double pos){firstRaisingPos = pos;};
    void    setFirstFallingPos(double pos){firstFallingPos = pos;};
    double  getRaisingEdge(int i){return p_raisingEdges[i];};
    double  getFallingEdge(int i){return p_fallingEdges[i];};
    double* getRaisingEdge(){return p_raisingEdges;};
    double* getFallingEdge(){return p_fallingEdges;};
    bool    traceIsValid(){return isValid;};
    void    setInvalid(){isValid = false;};
    void    setValid(){isValid = true;};
};





class BDRStraceExtraction{
private:
    //basic features
    BDRStraceExtractedListType  validTraceList;
    int                         totNbOfTraces;
    int                         currentStopTime;
    //advanced features
    BDRSdoubleTraceListType     doubleTraceCollection;
    pBDRSdoubleTrace            doubleTraces[BDRS_MAX_NB_OF_TRACES];
    int                         nbOfDoubleTraces;
    //control parms
    DoubleTraceControl          doubleTraceIsProcessed[BDRS_MAX_NB_OF_TRACES];
    bool                        traceIsToBeAdded[BDRS_MAX_NB_OF_TRACES];
    bool                        doubleTraceIsInvalid[BDRS_MAX_NB_OF_TRACES];
    bool                        traceIsInvalid[BDRS_MAX_NB_OF_TRACES];
    double                      deviation;
    int                         nbForDeviation;
    
    double                      totDev;
    int                         totNbDev;


public:
    BDRStraceExtraction();
    ~BDRStraceExtraction();
    
    //extraction methods
    int     getNbOfDoubleTraces(){return nbOfDoubleTraces;};
    void    initTraces(double *histMax, int nbMax, st_line_info* supposedPos, 
                       int startTime);
    void    updateTraces(int nb, double *histMax, int time);
    bool    spaceBetweenTracesIsOK(double newPos, int idx);
    void    dispatchCandidates(st_line_info* supposedPositions, int startTime);
    void    setNoPointDetected(int time);
    void    setCurrentStopTime(int time){currentStopTime = time;};
    BDRStraceExtractedListType* getTraceList(){return &validTraceList;};
    BDRSdoubleTraceListType*    getDoubleTraceList()
                                               {return &doubleTraceCollection;};
    //post-processing methods
    void    reorganiseTraces();
    
private:
    //control methods
    void    resetIfTraceIsToBeAdded();
    void    resetIfDoubleTraceInvalid();
    void    resetIfTraceInvalid();
    void    resetIfDoubleTraceIsProcessed();
    int     findNearestDoubleTraceFrom(double newPos);
    int     findNearestHistMaxFrom(int idx, double *histMax, int nbMax);
    //extraction methods
    void    addNewDoubleTrace(double newPos);
    void    bestFit(st_line_info* candidates, int startIdx, int stopIdx, 
                    pBDRSdoubleTrace trace, int traceNb, int time);
    void    bestFitAndCreateNewTrace(st_line_info* candidates, int startIdx,
                                     int stopIdx, pBDRSdoubleTrace trace, 
                                     int traceNb, int time);
    //post-processing methods
    void    loadSamples(double *outerRais, double *outerFall,
                        double *innerRais, double *innerFall,
                        pBDRStraceExtracted outerTrace,
                        pBDRStraceExtracted innerTrace,
                        bool outerIsFirst, int firstStep, int i);
    void    addTraceToList(pBDRSdoubleTrace trace, int i, int j, int firstIndex,
                           double meanTraceSize);
    void    setNeighbourhood(pBDRSdoubleTrace tmpTrace, int lastTracesIterator, 
                             int nbOfLastTraces);
};



bool sortAccordingToPos(pBDRSdoubleTrace obj1, pBDRSdoubleTrace obj2);



















#endif /*TRACECOLLECTION_LIONEL_H_*/
