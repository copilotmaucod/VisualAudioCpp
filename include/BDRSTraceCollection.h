/*-----------------------------------------------------------------------------
 BDRStraceCollection.h

 Lionel Seydoux
 Version 1.0
 created: 2007 Fribourg
 last modified: 30.01.08

 Functions: loads the traces stored into /RingProcessing/Traces and set
            the neighbourhood. only the traces features are loaded, not the
            traces themselves (all amplitudes).
------------------------------------------------------------------------------*/
#ifndef BDRSTRACECOLLECTION_H_
#define BDRSTRACECOLLECTION_H_

#include "BDRStraceExtraction.h"




//classes declarations
class       BDRS_trace;
typedef     BDRS_trace* pBDRStrace;
typedef     list <pBDRStrace>               BDRStraceListType;
typedef     BDRStraceListType::iterator     BDRStraceIterator;



class BDRS_traceCollection{
public:
    BDRS_traceCollection(void);
    ~BDRS_traceCollection(void);

private:
    int                 nbOfChunks;
    int                 nbOfRings;
    BDRStraceListType   *validTraceList;
    
    double              meanTraceSize;
    double              maxTraceSize;
    int                 totNbOfTraces;
    
    char                pcTraceFilePath[vaPATHLENGTH + vaNAMELENGTH];
    char                pcTraceFile[vaPATHLENGTH + vaNAMELENGTH];
  

// member functions
public:
    int                 getNbOfChunks()             {return nbOfChunks;};
    int                 getNbOfRings()              {return nbOfRings;};
    BDRStraceListType   getValidTraceList(int i)    {return validTraceList[i];};
    double              getMeanTraceSize()          {return meanTraceSize;};
    void                prepareData();             //initialise data for linking
    void                checkOverlappingTraces();
    void                correctInvalidNeighbourhood();
    void                correctOverlappingTraces();
    void                removeTraceFromTraceList(BDRStraceIterator traceItr,
                                                 BDRStraceListType traceList);
    void                normalizeMeanPositions(pBDRStrace currentTrace,
                                               pBDRStrace nextTrace,
                                               double *currentMeanRaisingPos,
                                               double *currentMeanFallingPos,
                                               double *nextMeanRaisingPos,
                                               double *nextMeanFallingPos);
    BDRStraceListType*  getTracesLists(){return validTraceList;};

private:
    //all these functions and methods are called from prepareData()
    void                initCombinedTrace(bool mergeToStart,
                                          pBDRStrace currentRingTrace,
                                          pBDRStrace nextRingTrace);
    void                loadTracesFromFile(int chunkNumber, FILE *pTraceFile);
    void                loadTrace(pBDRStrace currentTrace,
                                  int chunkNumber, FILE *pTraceFile);
    char*               getNextInt(char* stringValue, int* returnValue);
    char*               getNextToken(char* stringValue, char *returnValue);
    const char*         getTraceFilePath();
    const char*         getTraceFileName(int traceNb);
};



class       BDRScompleteTrace;

class BDRS_trace: public BDRSdoubleTrace{
public:
    BDRS_trace(void);
    ~BDRS_trace(void);

private:
    //used for overlapping
    double          meanRaisingPos;
    double          meanFallingPos;
    double          mostLeftPos;
    double          mostRightPos;
    
    //trace name and neighbourhood
    int             ringNb;
    double          quality;
    int             nbOfOutterNeighbours;
    pBDRStrace      *outterNeighbours;
    int             *outterNeighboursIDs;
    int             nbOfInnerNeighbours;
    pBDRStrace      *innerNeighbours;
    int             *innerNeighboursIDs;
    
    //overlapping params
    bool            toBeReplaced;       // trace will be removed and replaced
    bool            isProtected;        // control flag
    pBDRStrace      substituteTrace;    // will replace this
    
    //trace characteristics
    double          maxMagnitude[2];    //idx 0 for Beginning and idx 1 for End
    double          stdDev[2];        //idx 0 for Beginning and idx 1 for End
    double          meanVal[2];         //idx 0 for Beginning and idx 1 for End
    
    //sound recovery
    BDRScompleteTrace           *completeTrace;
    bool            isInTopFrontier;
    bool            isInBottomFrontier;
    bool            *pIsLinked[2];
    int             zoneNb;

// member functions
public:
    //trace position
    int         getStartTime()      {return startTime;};
    int         getStopTime()       {return stopTime;};
    void        setQuality(double q){quality = q;};
    double      getQuality()        {return quality;};
    double      getMostLeftPos(){return mostLeftPos;};
    double      getMostRightPos(){return mostRightPos;};
    
    void        setMostLeftPos(double pos){mostLeftPos = pos;};
    void        setMostRightPos(double pos){mostRightPos = pos;};
    void        setTraceLength(int _traceLength){traceLength = _traceLength;};
    void        setStartTime(int _startTime)    {startTime = _startTime;};
    void        setStopTime(int _stopTime)      {stopTime = _stopTime;};
    
    double      getMeanRaisingPos() {return meanRaisingPos;};
    double      getMeanFallingPos() {return meanFallingPos;};
    void        setMeanRaisingPos(double _meanRaisingPos){
                                             meanRaisingPos = _meanRaisingPos;};
    void        setMeanFallingPos(double _meanFallingPos){
                                             meanFallingPos = _meanFallingPos;};

    //trace name and neighbourhood
    int         getRingNb()                     {return ringNb;};
    int         getNbOutterNeighbours()         {return nbOfOutterNeighbours;};
    int         getNbInnerNeighbours()          {return nbOfInnerNeighbours;};
    void        setTraceID(int id);
    void        setNbOutterNeighbours(int nb)   {nbOfOutterNeighbours = nb;};
    void        setNbInnerNeighbours(int nb)    {nbOfInnerNeighbours  = nb;};
    void        setNbOutterNeighboursAndIDs(int nb, int *IDs);
    void        setNbInnerNeighboursAndIDs(int nb, int *IDs);
    pBDRStrace  getOutterNeighbour(int i)       {return outterNeighbours[i];};
    pBDRStrace  getInnerNeighbour(int i)        {return innerNeighbours[i];};
    pBDRStrace* getOutterNeighbours()            {return outterNeighbours;};
    pBDRStrace* getInnerNeighbours()             {return innerNeighbours;};
    void        setOutterNeighboursFromIDs(BDRStraceListType traceList);
    void        setInnerNeighboursFromIDs(BDRStraceListType traceList);
    void        addOutterNeighbour(pBDRStrace newTrace);
    void        addInnerNeighbour(pBDRStrace newTrace);
    void        removeOutterNeighbour(pBDRStrace newTrace);
    void        removeInnerNeighbour(pBDRStrace newTrace);
    
    //overlapping check
    bool        traceIsProtected()      {return isProtected;};
    void        protectTrace()          {isProtected = true;};
    void        unprotectTrace()        {isProtected = false;};
    bool        traceIsToBeReplaced()   {return toBeReplaced;};
    void        replaceTrace(pBDRStrace trace)  {toBeReplaced=true;
                                                 substituteTrace=trace;};
    pBDRStrace  getSubstituteTrace()    {return substituteTrace;};
    void        setSubstituteTrace(pBDRStrace trace){substituteTrace = trace;};

    //characteristics
    void        setMaxMagnitude(double val, TraceSide side) 
                                                   {maxMagnitude[side] = val;};
    double      getMaxMagnitude(TraceSide side)    {return maxMagnitude[side];};
    void        setStdDeviation(double val, TraceSide side)
                                                   {stdDev[side] = val;};
    double      getStdDeviation(TraceSide side)    {return stdDev[side];};
    void        setMean(double val, TraceSide side){meanVal[side] = val;};
    double      getMean(TraceSide side)            {return meanVal[side];};
    
    //sound recovery
    BDRScompleteTrace* getCompleteTraceAddress()   {return completeTrace;};
    void        setCompleteTraceAddress(BDRScompleteTrace *t)
                                                   {completeTrace = t;};
    bool        isAlreadyInTopFrontier()           {return isInTopFrontier;};
    bool        isAlreadyInBottomFrontier()        {return isInBottomFrontier;};
    void        putInTopFrontier()                 {isInTopFrontier = true;};
    void        putInBottomFrontier()              {isInBottomFrontier = true;};
    void        initIsLinkedPtr(bool *b, TraceSide side) {pIsLinked[side] = b;};
    void        setAsLinked(TraceSide side)      {(*(pIsLinked[side])) = true;};
    void        setAsNotLinked(TraceSide side)  {(*(pIsLinked[side])) = false;};
    int         getZone()                          {return zoneNb;};
    void        setZone(int z)                     {zoneNb = z;};
};

#endif /*BDRSTRACECOLLECTION_H_*/
