/*-----------------------------------------------------------------------------
 BDRStraceCollection.cpp

 Lionel Seydoux
 Version 1.0
 created: 2007 Fribourg
 last modified: 30.01.08

 Functions: loads the traces stored into /RingProcessing/Traces and set
            the neighbourhood. only the traces features are loaded, not the
            traces themselves (all amplitudes).
------------------------------------------------------------------------------*/

#include "BDRSTraceCollection.h"
#include "VATraceInOut.h"
#include "va_last_h.h"  //BAPST
#include <stdio.h>
#include <limits.h>

static const int    vaMIN_TRACE_LENGT =     100;
static const int    vaMAX_NB_OF_FILES =     200;
static const double vaMAXTRACESIZEFACTOR =  1.5;



 /////////////////////////////////////////////////////////////////////////
 //BDRS_traceCollection class
 /////////////////////////////////////////////////////////////////////////


/********************************************************
 * Constructor:
 * open and count the files   chunkX_traces.txt
 * init the trace collections and the traces
 *******************************************************/
BDRS_traceCollection::BDRS_traceCollection(){
    int i, maxNbOfFiles = vaMAX_NB_OF_FILES; 
    char pcFileName[vaPATHLENGTH + vaNAMELENGTH];
    FILE *tmp_pDataFile, **pDataFile, **pDataFile_backup, *pParmsFile;
    BDRStraceIterator itr;
  
    nbOfChunks = 0;
    meanTraceSize = 0;
    totNbOfTraces = 0;

    pDataFile = new FILE*[maxNbOfFiles];
    //Open the source files sequentially
    do{
        //Create the file name
        sprintf(pcFileName, "%s%s%i_%s", getTraceFilePath(),
                                         vaBDRSTRACEFILENAME,
                                         nbOfChunks+1,
                                         vaTRACEFILENAME);
        //test if file exists
        if((tmp_pDataFile = fopen(pcFileName,"r")) != NULL){
            pDataFile[nbOfChunks] = tmp_pDataFile;
            nbOfChunks++;
        }
        //increase size of pDataFile if needed
        if(nbOfChunks==maxNbOfFiles){
            maxNbOfFiles += vaMAX_NB_OF_FILES;
            pDataFile_backup = new FILE*[maxNbOfFiles];
            memcpy(pDataFile_backup, pDataFile,
                   (maxNbOfFiles-vaMAX_NB_OF_FILES)*sizeof(FILE*));
            delete[] pDataFile;
            pDataFile = pDataFile_backup;
        }
    }while (tmp_pDataFile!=NULL); //stop when all files are open
    if(nbOfChunks == 0){
            vaLog.Print(vaError, "no such file found: %s\n",pcFileName);
            vaLog.CloseLogFile();
            exit(EXIT_FAILURE);
    }
    
    //as many lists as the number of chunks
    validTraceList = new BDRStraceListType[nbOfChunks];
    for(i=0; i<nbOfChunks; i++){
        loadTracesFromFile(i, pDataFile[i]);
    }
    meanTraceSize /= totNbOfTraces;
    maxTraceSize = meanTraceSize*vaMAXTRACESIZEFACTOR;
    
    //Open the parms backup file
    sprintf(pcFileName, "%s%s%s", vaParameters.projectPath(),
                                  vaBDRSPATH, vaBDRS_PARMSBACKUP_FILENAME);
    if ((pParmsFile=fopen(pcFileName,"rb"))==NULL){
        vaLog.Print(vaError, "opening file: %s\n",pcFileName);
        vaLog.CloseLogFile();
        exit(EXIT_FAILURE);
    }
    fscanf(pParmsFile, "%d",&nbOfRings);
    fclose(pParmsFile);
}

/********************************************************
 * Destructor:
 *******************************************************/
BDRS_traceCollection::~BDRS_traceCollection(){
    delete[] validTraceList; 
}




/**************************************************************************
* prepareData: correctOverlapping traces and check neighbourhood validity.
* 
***************************************************************************/
void BDRS_traceCollection::prepareData(){
    
    //format the data
    checkOverlappingTraces();
    correctOverlappingTraces();
    correctInvalidNeighbourhood();
}



/******************************************************************************
* checkOverlappingTraces: detect overlapping traces.
*                         define substitute trace if needed.
*                         precondition for correctOverlappingTraces() function
* 
******************************************************************************/
void BDRS_traceCollection::checkOverlappingTraces(){
    BDRStraceIterator traceIterator1, traceIterator2;
    pBDRStrace currentRingTrace, nextRingTrace;
    int i, j, count;
    int currentTraceStartTime, nextTraceStartTime;
    int currentTraceStopTime, nextTraceStopTime;
    //double currentTraceMeanSize, nextTraceMeanSize;
    double currentMeanFallingPos, currentMeanRaisingPos;
    double currentMeanFallingPosBackup, currentMeanRaisingPosBackup;
    double nextMeanFallingPos, nextMeanRaisingPos;
    
    count=0;
    printf("----- Checking overlapping traces: "); fflush(stdout);
    for(i=0; i<nbOfRings-1; i++){          
        for(j=0; j<nbOfChunks; j++){
            traceIterator1 = validTraceList[j].begin();         
            //reach the first trace of the wanted ring
            while((traceIterator1!=validTraceList[j].end()) &&
                  ((*traceIterator1)->getRingNb() != i)){
                traceIterator1++;
            }
            //while the iterator points to a trace of the same ring
            while((traceIterator1!=validTraceList[j].end()) &&
                  ((*traceIterator1)->getRingNb() == i)){
                currentRingTrace = (*traceIterator1);
                //current trace features
                //currentTraceMeanSize = currentRingTrace->getMeanSize();
                currentTraceStartTime = currentRingTrace->getStartTime();
                currentTraceStopTime = currentRingTrace->getStopTime();
                currentMeanFallingPos = currentRingTrace->getMeanFallingPos();
                currentMeanRaisingPos = currentRingTrace->getMeanRaisingPos();
                currentMeanFallingPosBackup = currentMeanFallingPos;
                currentMeanRaisingPosBackup = currentMeanRaisingPos;
                
                //currentTrace valid, reach the first trace of the next ring
                traceIterator2 = validTraceList[j].begin(); 
                while((traceIterator2!=validTraceList[j].end()) &&
                      ((*traceIterator2)->getRingNb()) != i+1){
                    traceIterator2++;
                }
                //while the iterator points to a trace of the same ring
                while((traceIterator2!=validTraceList[j].end()) && 
                      ((*traceIterator2)->getRingNb() == i+1)){
                    nextRingTrace = (*traceIterator2);
                    //next trace features
                    //nextTraceMeanSize = nextRingTrace->getMeanSize();
                    nextTraceStartTime = nextRingTrace->getStartTime();
                    nextTraceStopTime = nextRingTrace->getStopTime();
                    nextMeanFallingPos = nextRingTrace->getMeanFallingPos();
                    nextMeanRaisingPos = nextRingTrace->getMeanRaisingPos();
                                                    
                    currentMeanFallingPos = currentMeanFallingPosBackup;
                    currentMeanRaisingPos = currentMeanRaisingPosBackup;
                    //process overlapping check      
                    normalizeMeanPositions(currentRingTrace,
                                           nextRingTrace,
                                           &currentMeanRaisingPos,
                                           &currentMeanFallingPos,
                                           &nextMeanRaisingPos,
                                           &nextMeanFallingPos);
                     //test if the two traces may be overlapping
                    if((currentMeanRaisingPos < nextMeanFallingPos) && 
                       (nextMeanRaisingPos < currentMeanFallingPos) &&
                       (currentRingTrace->getTraceID() != 
                        nextRingTrace->getTraceID()) &&
                       (currentTraceStartTime < nextTraceStopTime) &&
                       (nextTraceStartTime < currentTraceStopTime)){
                        //traces are overlapping
                        count++;
                        //find best trace
                        if(currentRingTrace->getQuality() > 
                        nextRingTrace->getQuality()){
                            //currentTrace is more reliable than nextTrace is
                            nextRingTrace->replaceTrace(currentRingTrace);
                            nextRingTrace->protectTrace();
                        }
                        else{
                            //nextTrace is more reliable than currentTrace is
                            currentRingTrace->replaceTrace(nextRingTrace);
                            currentRingTrace->protectTrace();
                        }
                    }
                    traceIterator2++;       
                }
                traceIterator1++;
            }
        }       
    }   
    printf("%i redundant traces found\n", count); fflush(stdout);
}



/******************************************************************************
* correctOverlappingTraces: needs the method correctOverlappingTraces() to be
*                           called before.
*                           replaces with their substitutes.
*                           update neighbourhood between rings.
* 
******************************************************************************/
void BDRS_traceCollection::correctOverlappingTraces(){
    BDRStraceIterator traceIterator;
    pBDRStrace currentTrace, substitTrace;
    int i, j, count;
    
    count=0;
    printf("----- Correcting overlapping traces: "); fflush(stdout);
    
    //parse all the traces
    for(j=0; j<nbOfChunks; j++){
        traceIterator = validTraceList[j].begin();          
        while(traceIterator!=validTraceList[j].end()){
            currentTrace = (*traceIterator);
        
            if(currentTrace->traceIsToBeReplaced()){
                count++;
                substitTrace = currentTrace->getSubstituteTrace();
                //trace is replaced by another valid trace
                //modifies currentTrace's inner NHood
                for(i=0; i<currentTrace->getNbInnerNeighbours(); i++){
                    substitTrace->addInnerNeighbour(
                                            currentTrace->getInnerNeighbour(i));
                    currentTrace->getInnerNeighbour(i)->addOutterNeighbour(
                                                                  substitTrace);
                    currentTrace->getInnerNeighbour(i)->removeOutterNeighbour(
                                                                  currentTrace);
                }
                //modifies currentTrace's outter NHood
                for(i=0; i<currentTrace->getNbOutterNeighbours(); i++){
                    substitTrace->addOutterNeighbour(
                                           currentTrace->getOutterNeighbour(i));
                    currentTrace->getOutterNeighbour(i)->addInnerNeighbour(
                                                                  substitTrace);
                    currentTrace->getOutterNeighbour(i)->removeInnerNeighbour(
                                                                  currentTrace);
                }
                //update trace itr
                traceIterator = validTraceList[j].erase(traceIterator);
                traceIterator--;
            }
            traceIterator++;        
        }
    }   
    printf("%i traces replaced\n", count); fflush(stdout);
}



/*****************************************************************************
* normalizeMeanPositions: normalize meanPositions of current trace in order to
*                         compare them with the meanPositions of next trace.
*                         only geometrical operations (y=ax+b)
* 
******************************************************************************/
void BDRS_traceCollection::normalizeMeanPositions(pBDRStrace currentTrace,
                                                  pBDRStrace nextTrace,
                                                  double *currentMeanRaisingPos,
                                                  double *currentMeanFallingPos,
                                                  double *nextMeanRaisingPos,
                                                  double *nextMeanFallingPos){
    int currentStartTime, nextStartTime, currentStopTime, nextStopTime;
    //int currentLength, nextLength;
    double delta;
    double aCurrent, aNext, currentStartPos, nextStartPos, currentStopPos, nextStopPos;
    
    //save some basic information
    currentStartTime = currentTrace->getStartTime();
    nextStartTime = nextTrace->getStartTime();
    currentStopTime = currentTrace->getStopTime();
    nextStopTime = nextTrace->getStopTime();
    currentStartPos = currentTrace->getMean(bdrsTop);
    currentStopPos = currentTrace->getMean(bdrsBottom);
    nextStartPos = nextTrace->getMean(bdrsTop);
    nextStopPos = nextTrace->getMean(bdrsBottom);
    
    //calculate basic information
    //currentLength = currentTrace->getTraceLength();
    //nextLength = nextTrace->getTraceLength();
    
    aCurrent = (currentStopTime - currentStartTime)/(currentStopPos - currentStartPos);
    aNext = (nextStopTime - nextStartTime)/(nextStopPos - nextStartPos);
    if(currentStartTime < nextStartTime){        
        delta = ((nextStartTime - currentStartTime) / aCurrent) / 2;
        *currentMeanRaisingPos += delta;
        *currentMeanFallingPos += delta;
    }
    else{
        delta = ((currentStartTime - nextStartTime) / aNext) / 2;
        *nextMeanRaisingPos += delta;
        *nextMeanFallingPos += delta;
    }
    if(currentStopTime < nextStopTime){        
        delta = ((nextStopTime - currentStopTime) / aNext) / 2;
        *nextMeanRaisingPos -= delta;
        *nextMeanFallingPos -= delta;
    }
    else{
        delta = ((currentStopTime - nextStopTime) / aCurrent) / 2;
        *currentMeanRaisingPos -= delta;
        *currentMeanFallingPos -= delta;
    }
    
    
    /*
    a = (nextStopTime - nextStartTime)/(nextStopPos - nextStartPos);
    deltaBefore = currentStartTime - nextStartTime;
    deltaAfter = currentStopTime - nextStopTime;
        
    //normalize current mean positions according to next trace length
    delta = ((deltaBefore + deltaAfter) / a) / 2;
    *nextMeanRaisingPos += delta;
    delta = ((deltaBefore + deltaAfter) / a) / 2;
    *nextMeanFallingPos += delta;*/
}




/*************************************************************************
* correctInvalidNeighbourhood:   remove trace itself for its neighbourhood
* 
**************************************************************************/
void BDRS_traceCollection::correctInvalidNeighbourhood(){
    int i;
    BDRStraceIterator itr;
    
    
    for(i=0; i<nbOfChunks; i++){
        for(itr=validTraceList[i].begin(); itr!=validTraceList[i].end(); itr++){
            
            (*itr)->removeOutterNeighbour(*itr);
            (*itr)->removeInnerNeighbour(*itr);
            
        }
    }
}




/******************************************************************************
* loadTracesFromFile: load the global values and call loadTrace for each trace
* 
******************************************************************************/
void BDRS_traceCollection::loadTracesFromFile(int chunkNumber, FILE *pTraceFile){
    char cTemp[vaTRACECOMMENTLENGTH];
    int iTemp, iNbOfTraces;
    pBDRStrace currentTrace;
    BDRStraceIterator traceIterator;

    // read tag + version No + comment
    fgets(cTemp,vaTRACECOMMENTLENGTH, pTraceFile);
    //printf("tag: %s\n", cTemp); fflush(stdout);
    // read nbr of traces
    fscanf(pTraceFile,"%i", &iNbOfTraces);
    totNbOfTraces += iNbOfTraces;
    printf("----- Nb of traces read in chunk %i: %i\n",chunkNumber,iNbOfTraces);
    fflush(stdout);
    // read nbr of trace/groove
    fscanf(pTraceFile,"%i", &iTemp);
    // read nbr of samples/ring
    fscanf(pTraceFile,"%i", &iTemp);
    
    //loads all the traces without the neighbourhood
    for (int i=0; i< iNbOfTraces; i++){
        currentTrace = new BDRS_trace();
        
        /*if(chunkNumber==47 && i==46){
            i++;i--;
        }*/
        
        loadTrace(currentTrace, chunkNumber, pTraceFile);
        if(currentTrace->getTraceLength() > vaMIN_TRACE_LENGT){
          validTraceList[chunkNumber].push_back(currentTrace);
        }
    }

    //loads the neighbourhood
    traceIterator = validTraceList[chunkNumber].begin();
    while(traceIterator != validTraceList[chunkNumber].end()){
        currentTrace = (*traceIterator);
        currentTrace->setOutterNeighboursFromIDs(validTraceList[chunkNumber]);
        currentTrace->setInnerNeighboursFromIDs(validTraceList[chunkNumber]);
        traceIterator++;
    }

    fclose(pTraceFile);
 }
 


/**************************************************************
* loadTrace: load the values of the file in the current trace
*            the neighbourhood is not set (only initiated).
* 
***************************************************************/
 void BDRS_traceCollection::loadTrace(pBDRStrace currentTrace, int chunkNumber, FILE *pTraceFile)
 {
    char cTemp[vaMAXSTRINGLENGTH];
    int iTemp, *piTemp, i, ringNb, tmp;
    int outerStart = 0;
    int innerStart = 0;
    int outerLastValidIdx = 0;
    int innerLastValidIdx = 0;
    double dTemp;
    double startRaising = 0;
    double stopRaising = 0;
    double startFalling = 0;
    double stopFalling = 0;
    char cNextValueBuffer [vaTRACECOMMENTLENGTH];
    char* cNextValue= cNextValueBuffer;
    char* cNextValueBackup = cNextValue;
    char cNextIndex [vaTRACECOMMENTLENGTH];
    pBDRStraceExtracted tmpTrace;
    bool traceInvalid = false;
    
    do
    {
        fgets(cTemp, vaTRACECOMMENTLENGTH, pTraceFile);
    }
    while(cTemp[0] == 10);    //10  == "\n"

    iTemp = atoi(cTemp);
    currentTrace->setTraceID(iTemp);
    ringNb = (int)(iTemp/bdrsIDtoRINGNB);
    
    //id and start and stop time
    fgets(cNextValue,vaTRACECOMMENTLENGTH, pTraceFile);
    cNextValue=getNextInt(cNextValue,&iTemp);
    currentTrace->setStartTime(iTemp);
    tmp = iTemp;
    cNextValue=getNextInt(cNextValue,&iTemp);
    currentTrace->setStopTime(iTemp);
    currentTrace->setTraceLength(iTemp - tmp + 1);
    cNextValue = cNextValueBackup; 
    //carriage return
    fgets(cNextValue,vaTRACECOMMENTLENGTH, pTraceFile);
    //mean size
    cNextValue=getNextToken(cNextValue,cNextIndex);
    dTemp=(double)(atof(cNextIndex));
    currentTrace->setMeanSize(dTemp);
    meanTraceSize += dTemp;
    cNextValue=getNextToken(cNextValue,cNextIndex);
    dTemp=(double)(atof(cNextIndex));
    currentTrace->setQuality(dTemp);
    cNextValue = cNextValueBackup;
    //carriage return
    fgets(cNextValue,vaTRACECOMMENTLENGTH, pTraceFile);
    //outerTrace
    if(*cNextValue != 10){ //check if outer trace exists  10 = \n
        traceInvalid = false;
        tmpTrace = new BDRStraceExtracted();
        currentTrace->setOuterTrace(tmpTrace);
        cNextValue=getNextInt(cNextValue,&iTemp);
        tmpTrace->setStartIndex(iTemp);
        outerStart = iTemp;
        cNextValue=getNextToken(cNextValue,cNextIndex);
        dTemp=(double)(atof(cNextIndex));
        if(dTemp > 0){
            startRaising = dTemp + vaParameters.getRingLeftBorder(ringNb);
            tmpTrace->setFirstRaisingPos(startRaising);
        }
        else{
            startRaising = dWrongPixelValue;
            traceInvalid = true;
        }
        
        cNextValue=getNextToken(cNextValue,cNextIndex);
        dTemp=(double)(atof(cNextIndex));
        if(dTemp > 0){
            tmpTrace->setFirstFallingPos(dTemp +
                                     vaParameters.getRingLeftBorder(ringNb));
        }
        else{
            traceInvalid = true;
        }
        cNextValue=getNextInt(cNextValue,&iTemp);
        tmpTrace->setTraceLength(iTemp - tmpTrace->getStartIndex() + 1);
        cNextValue=getNextToken(cNextValue,cNextIndex);
        dTemp=(double)(atof(cNextIndex));
        if(dTemp > 0){
            stopRaising = dTemp + vaParameters.getRingLeftBorder(ringNb);
            tmpTrace->setLastRaisingPos(stopRaising);
        }
        else{
            stopRaising = dWrongPixelValue;
            traceInvalid = true;
        }
        
        cNextValue=getNextToken(cNextValue,cNextIndex);
        dTemp=(double)(atof(cNextIndex));
        if(dTemp > 0){
            tmpTrace->setLastFallingPos(dTemp +
                                    vaParameters.getRingLeftBorder(ringNb));
        }
        else{
            traceInvalid = true;
        }
        cNextValue=getNextInt(cNextValue,&iTemp);
        outerLastValidIdx = iTemp;
    }
    else{
        currentTrace->setOuterTrace(NULL);
    }
    if(traceInvalid){
        //delete tmpTrace;
        currentTrace->setOuterTrace(NULL);
    }
    
    cNextValue = cNextValueBackup;
    //carriage return
    fgets(cNextValue,vaTRACECOMMENTLENGTH, pTraceFile);
    //innerTrace
    if(*cNextValue != 10){ //check if outer trace exists  10 = \n
        traceInvalid = false;
        tmpTrace = new BDRStraceExtracted();
        currentTrace->setInnerTrace(tmpTrace);
        cNextValue=getNextInt(cNextValue,&iTemp);
        tmpTrace->setStartIndex(iTemp);
        innerStart = iTemp;
        cNextValue=getNextToken(cNextValue,cNextIndex);
        dTemp=(double)(atof(cNextIndex));
        if(dTemp > 0){
            tmpTrace->setFirstRaisingPos(dTemp +
                                     vaParameters.getRingLeftBorder(ringNb));
        }
        else{
            traceInvalid = true;
        }
        cNextValue=getNextToken(cNextValue,cNextIndex);
        dTemp=(double)(atof(cNextIndex));
        if(dTemp > 0){
            startFalling = dTemp + vaParameters.getRingLeftBorder(ringNb);
            tmpTrace->setFirstFallingPos(startFalling);
        }
        else{
            startFalling = dWrongPixelValue;
            traceInvalid = true;
        }
        
        cNextValue=getNextInt(cNextValue,&iTemp);
        tmpTrace->setTraceLength(iTemp - tmpTrace->getStartIndex() + 1);
        cNextValue=getNextToken(cNextValue,cNextIndex);
        dTemp=(double)(atof(cNextIndex));
        if(dTemp > 0){
            tmpTrace->setLastRaisingPos(dTemp +
                                    vaParameters.getRingLeftBorder(ringNb));
        }
        else{
            traceInvalid = true;
        }
        cNextValue=getNextToken(cNextValue,cNextIndex);
        dTemp=(double)(atof(cNextIndex));
        if(dTemp > 0){
            stopFalling = dTemp + vaParameters.getRingLeftBorder(ringNb);
            tmpTrace->setLastFallingPos(stopFalling);
        }
        else{
            stopFalling = dWrongPixelValue;
            traceInvalid = true;
        }
        
        cNextValue=getNextInt(cNextValue,&iTemp);
        innerLastValidIdx = iTemp;
    }
    else{
        currentTrace->setInnerTrace(NULL);
    }
    if(traceInvalid){
        //delete tmpTrace;
        currentTrace->setInnerTrace(NULL);
    }
    
    cNextValue = cNextValueBackup;
    //carriage return
    fgets(cNextValue,vaTRACECOMMENTLENGTH, pTraceFile);
    //characteristics
    cNextValue=getNextToken(cNextValue,cNextIndex);
    dTemp=(double)(atof(cNextIndex));
    currentTrace->setMaxMagnitude(dTemp, bdrsTop);
    cNextValue=getNextToken(cNextValue,cNextIndex);
    dTemp=(double)(atof(cNextIndex));
    currentTrace->setStdDeviation(dTemp, bdrsTop);
    cNextValue = cNextValueBackup;
    //carriage return
    fgets(cNextValue,vaTRACECOMMENTLENGTH, pTraceFile);
    cNextValue=getNextToken(cNextValue,cNextIndex);
    dTemp=(double)(atof(cNextIndex));
    currentTrace->setMaxMagnitude(dTemp, bdrsBottom);
    cNextValue=getNextToken(cNextValue,cNextIndex);
    dTemp=(double)(atof(cNextIndex));
    currentTrace->setStdDeviation(dTemp, bdrsBottom);
    cNextValue = cNextValueBackup;
    //carriage return
    fgets(cNextValue,vaTRACECOMMENTLENGTH, pTraceFile);
    //extremum
    cNextValue=getNextToken(cNextValue,cNextIndex);
    dTemp=(double)(atof(cNextIndex));
    currentTrace->setMostLeftPos(dTemp);
    cNextValue=getNextToken(cNextValue,cNextIndex);
    dTemp=(double)(atof(cNextIndex));
    currentTrace->setMostRightPos(dTemp);
    cNextValue = cNextValueBackup;
    //carriage return
    fgets(cNextValue,vaTRACECOMMENTLENGTH, pTraceFile);
    //neighbourhood numbers
    fscanf(pTraceFile,"%i", &iTemp);
    if(iTemp >  0){
        piTemp = new int[iTemp];
        for(i=0; i<iTemp; i++)
            cNextValue=getNextInt(cNextValue,&(piTemp[i]));
        currentTrace->setNbOutterNeighboursAndIDs(iTemp, piTemp);
    }
    else
        currentTrace->setNbOutterNeighbours(0);
    cNextValue = cNextValueBackup; 
    fgets(cNextValue,vaTRACECOMMENTLENGTH, pTraceFile);
    fgets(cNextValue,vaTRACECOMMENTLENGTH, pTraceFile);
    fscanf(pTraceFile,"%i", &iTemp);
    if(iTemp >  0){
        piTemp = new int[iTemp];
        for(i=0; i<iTemp; i++)
            cNextValue=getNextInt(cNextValue,&(piTemp[i]));
        currentTrace->setNbInnerNeighboursAndIDs(iTemp, piTemp);
    }
    else
        currentTrace->setNbInnerNeighbours(0);
    //set mean values & characteristics
    if(currentTrace->getOuterTrace() == NULL ||
       startRaising == dWrongPixelValue || stopRaising == dWrongPixelValue){
        startRaising = currentTrace->getInnerTrace()->getFirstRaisingPos();
        stopRaising = currentTrace->getInnerTrace()->getLastRaisingPos();
    }
    if(currentTrace->getInnerTrace() == NULL ||
       startFalling == dWrongPixelValue || stopFalling == dWrongPixelValue){
        startFalling = currentTrace->getOuterTrace()->getFirstFallingPos();
        stopFalling = currentTrace->getOuterTrace()->getLastFallingPos();
    }
   
    if(currentTrace->getOuterTrace() != NULL &&
       currentTrace->getInnerTrace() != NULL){
        if(outerStart+outerLastValidIdx -
           innerStart-innerLastValidIdx > 100){
            stopFalling = stopRaising;
        }
        else if(innerStart+innerLastValidIdx -
                outerStart-outerLastValidIdx > 100){
            stopRaising = stopFalling;
        }
    }
   
   
    currentTrace->setMeanRaisingPos((startRaising+stopRaising)*0.5);
    currentTrace->setMeanFallingPos((startFalling+stopFalling)*0.5);
    currentTrace->setMean((startRaising+startFalling)*0.5, bdrsTop);
    currentTrace->setMean((stopRaising+stopFalling)*0.5, bdrsBottom);           
}
 
 
/***********************************************
* getNextInt: get the next value in a CSV file
* 
************************************************/
char* BDRS_traceCollection::getNextInt(char* stringValue, int* returnValue){
    char* cNextValue=strstr(stringValue,",");

    if(cNextValue){
        *returnValue = atoi(stringValue);
        return cNextValue+1;
    }
    else{
        (*returnValue)=atoi(stringValue);
    }
    return NULL;
}
 
/*****************************************************************
* getNextToken: get the next value as a char pointer in a CSV file
* 
******************************************************************/
char* BDRS_traceCollection::getNextToken(char* stringValue, char *returnValue){
    char* cNextValue=strstr(stringValue,",");
    if(cNextValue){
        strncpy(returnValue, stringValue, cNextValue-stringValue);
        returnValue[cNextValue-stringValue]='\0';
        return cNextValue+1;
    }
    else{
        strcpy(returnValue, stringValue);
        returnValue[strlen(stringValue)-1]='\0';
    }
    return NULL;
}

/*****************************************************************
* getTraceFilePath: return the filepath
* 
******************************************************************/
const char* BDRS_traceCollection::getTraceFilePath(){
    
    strcpy(pcTraceFilePath,vaParameters.projectPath());
    strcat(pcTraceFilePath,vaTRACESPATH);
    
    return pcTraceFilePath;
}

/*****************************************************************
* getTraceFilePath: return the filepath
* 
******************************************************************/
const char* BDRS_traceCollection::getTraceFileName(int traceNb){
    char stringTraceNb[vaTRACEIDLENGTH]; 
    char tempString [vaTRACEIDLENGTH]; 
    int i;
    
    for(i=0; i<vaTRACEIDLENGTH; i++){
        stringTraceNb[i] = 48; // "0" ascii
    }
    
    strcpy(pcTraceFile, getTraceFilePath());
    itoa(traceNb, tempString, 10);
    memcpy(&(stringTraceNb[vaTRACEIDLENGTH-1-strlen(tempString)]),
           tempString, strlen(tempString)+1);
    strcat(pcTraceFile, stringTraceNb);
    strcat(pcTraceFile, ".bin");
    
    return pcTraceFile;
}
 
 
 
 
 
 
 
 
 
 /////////////////////////////////////////////////////////////////////////
 //BDRS_trace class
 /////////////////////////////////////////////////////////////////////////
  
/*****************************************************************
* Constructor
******************************************************************/
BDRS_trace::BDRS_trace(){
    //doubleTrace attributes
    outerTrace = NULL;
    innerTrace = NULL;
    isValid = true;
    traceID = BDRSdoubleTrace::getNextTraceIndex();
    
    //redondency correction
    toBeReplaced = false;
    isProtected = false;
    substituteTrace = NULL;
    
    completeTrace = NULL;
    isInTopFrontier = false;
    isInBottomFrontier = false;
    zoneNb = INT_MAX;
}
/*****************************************************************
* Destructor
******************************************************************/
BDRS_trace::~BDRS_trace(){ 
    
}



/*****************************************************************
* setTraceID: plain enough
* 
******************************************************************/
void BDRS_trace::setTraceID(int id){
    traceID = id;
    ringNb = (int)(id/bdrsIDtoRINGNB);
}



/*****************************************************************
* setNbOutterNeighbours: initiates the outter neighbourhood
* 
******************************************************************/
void BDRS_trace::setNbOutterNeighboursAndIDs(int _nbOutterNeighbours, int *IDs){
    nbOfOutterNeighbours = _nbOutterNeighbours;
    
    if(nbOfOutterNeighbours > 0){
        outterNeighbours = new pBDRStrace[nbOfOutterNeighbours];
        outterNeighboursIDs = IDs;
    }
}



/*****************************************************************
* setNbInnerNeighbours: initiates the inner neighbourhood
* 
******************************************************************/
void BDRS_trace::setNbInnerNeighboursAndIDs(int _nbInnerNeighbours, int *IDs){
    nbOfInnerNeighbours = _nbInnerNeighbours;
    
    if(nbOfInnerNeighbours > 0){
        innerNeighbours = new pBDRStrace[nbOfInnerNeighbours];
        innerNeighboursIDs = IDs;
    }
}



/*****************************************************************
* setOutterNeighbour: initiates the inner neighbourhood
* 
******************************************************************/
void BDRS_trace::setOutterNeighboursFromIDs(BDRStraceListType traceList){
    int i,j, lastToTest;
    BDRStraceIterator firstTraceItr, traceIterator;
    
    firstTraceItr = traceList.begin(); 
    traceIterator = firstTraceItr;
    lastToTest = nbOfOutterNeighbours;
    j=0;
    for(i=0; i<lastToTest; i++){
        traceIterator = firstTraceItr;
        while((traceIterator != traceList.end() && 
              (outterNeighboursIDs[i] != (*traceIterator)->getTraceID())))
            traceIterator++;
        if(traceIterator != traceList.end()){
            outterNeighbours[j] = (*traceIterator);
        }
        else{
            nbOfOutterNeighbours--;
            j--;
        }
        j++;            
    }
}



/*****************************************************************
* setInnerNeighbour: initiates the inner neighbourhood
* 
******************************************************************/
void BDRS_trace::setInnerNeighboursFromIDs(BDRStraceListType traceList){
    int i,j,lastToTest;
    BDRStraceIterator firstTraceItr, traceIterator;
    
    firstTraceItr = traceList.begin(); 
    traceIterator = firstTraceItr;
    lastToTest = nbOfInnerNeighbours;
    j=0;
    for(i=0; i<lastToTest; i++){
        traceIterator = firstTraceItr;
        while((traceIterator != traceList.end()) && 
              (innerNeighboursIDs[i] != (*traceIterator)->getTraceID()))
            traceIterator++;
        if(traceIterator != traceList.end()){
            innerNeighbours[j] = (*traceIterator);
        }
        else{
            nbOfInnerNeighbours--;
            j--;
        }
        j++;            
    }
}



/*****************************************************************
* addOutterNeighbour: add a new neighbour.
*                     increment nbOfNeighbours.
*                     add the id too.
* 
******************************************************************/
void BDRS_trace::addOutterNeighbour(pBDRStrace newTrace){
    nbOfOutterNeighbours++;
    pBDRStrace *newNeighboursList = new pBDRStrace[nbOfOutterNeighbours];
    int *newIDs = new int[nbOfOutterNeighbours];
    
    int i=0;
    //check whether newTrace already is in the list
    while((i<nbOfOutterNeighbours-1) && (outterNeighbours[i]!=newTrace))
        i++;
    if(i == nbOfOutterNeighbours-1){
    //newTrace isn't in the list yet
        memcpy(newNeighboursList, outterNeighbours,
               (nbOfOutterNeighbours-1)*sizeof(pBDRStrace));
        newNeighboursList[nbOfOutterNeighbours-1] = newTrace;
        memcpy(newIDs, outterNeighboursIDs,
               (nbOfOutterNeighbours-1)*sizeof(pBDRStrace));
        newIDs[nbOfOutterNeighbours-1] = newTrace->getTraceID();
        
        if(nbOfOutterNeighbours > 1){
            delete[] outterNeighboursIDs;
            delete[] outterNeighbours;
        }
    
        outterNeighbours = newNeighboursList;
        outterNeighboursIDs = newIDs;
    }
    else
        nbOfOutterNeighbours--;
}



/*****************************************************************
* addInnerNeighbour: add a new neighbour.
*                    increment nbOfNeighbours.
*                    add the id too.
* 
******************************************************************/
void BDRS_trace::addInnerNeighbour(pBDRStrace newTrace){
    nbOfInnerNeighbours++;
    pBDRStrace *newNeighboursList = new pBDRStrace[nbOfInnerNeighbours];
    int *newIDs = new int[nbOfInnerNeighbours];
    
    int i=0;
    //check whether newTrace already is in the list
    while((i<nbOfInnerNeighbours-1) && (innerNeighbours[i]!=newTrace))
        i++;
    if(i == nbOfInnerNeighbours-1){
    //newTrace isn't in the list yet
        memcpy(newNeighboursList, innerNeighbours,
               (nbOfInnerNeighbours-1)*sizeof(pBDRStrace));
        newNeighboursList[nbOfInnerNeighbours-1] = newTrace;
        memcpy(newIDs, innerNeighboursIDs,
               (nbOfInnerNeighbours-1)*sizeof(pBDRStrace));
        newIDs[nbOfInnerNeighbours-1] = newTrace->getTraceID();
        
        if(nbOfInnerNeighbours > 1){
          delete[] innerNeighboursIDs;
          delete[] innerNeighbours;
        }
    
        innerNeighbours = newNeighboursList;
        innerNeighboursIDs = newIDs;
    }
    else
        nbOfInnerNeighbours--;
}



/*****************************************************************
* removeOutterNeighbour: remove a given neighbour.
*                        decrement nbOfNeighbours.
*                        remove the id too.
* 
******************************************************************/
void BDRS_trace::removeOutterNeighbour(pBDRStrace newTrace){
    //nbOfOutterNeighbours--;
    if(nbOfOutterNeighbours==0){return;}
    
    pBDRStrace *newNeighboursList = new pBDRStrace[nbOfOutterNeighbours];
    int *newIDs = new int[nbOfOutterNeighbours];
    int i,j;
    
    j=0;
    for(i=0; i<nbOfOutterNeighbours; i++){
        if(outterNeighbours[i] != newTrace){
            newNeighboursList[j] = outterNeighbours[i];
            newIDs[j] = outterNeighboursIDs[i];
            j++;
        }
    }
    nbOfOutterNeighbours = j;
    
    delete[] outterNeighboursIDs;
    delete[] outterNeighbours;
    
    outterNeighbours = newNeighboursList;
    outterNeighboursIDs = newIDs;
}



/*****************************************************************
* removeInnerNeighbour: remove a given neighbour.
*                       decrement nbOfNeighbours.
*                       remove the id too.
* 
******************************************************************/
void BDRS_trace::removeInnerNeighbour(pBDRStrace newTrace){
    //nbOfInnerNeighbours--;
    if(nbOfInnerNeighbours==0){return;}
    
    pBDRStrace *newNeighboursList = new pBDRStrace[nbOfInnerNeighbours];
    int *newIDs = new int[nbOfInnerNeighbours];
    int i,j;
    
    j=0;
    for(i=0; i<nbOfInnerNeighbours; i++){
        if(innerNeighbours[i] != newTrace){
            newNeighboursList[j] = innerNeighbours[i];
            newIDs[j] = innerNeighboursIDs[i];
            j++;
        }
    }
    nbOfInnerNeighbours = j;
    
    delete[] innerNeighboursIDs;
    delete[] innerNeighbours;
    
    innerNeighbours = newNeighboursList;
    innerNeighboursIDs = newIDs;
}


