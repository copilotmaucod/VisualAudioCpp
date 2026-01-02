/*-----------------------------------------------------------------------------
 BDRSsound.cpp

 Lionel Seydoux
 Version 1.0
 created: 2007 Fribourg
 last modified: 30.01.08

 Functions: contain the chained object for final sound and the final sound
            loading and interpolation before wav file creation.
------------------------------------------------------------------------------*/

#include "BDRSsound.h"
#include "va_last_h.h"  //BAPST
#include <stdio.h>


//constants declaration
static const int    bdrsFILENAME_LENGTH = 8;
static const double bdrsWRONG_PIXEL_VAL = DBL_MAX;
//static const int    bdrsDEFAULT_HUSH_LENGTH = 16;







///////////////////////////////////////////////////////////////
//  class BDRScompleteTrace
///////////////////////////////////////////////////////////////

/**************************************************************
 * Constructor: 
 *************************************************************/
BDRScompleteTrace::BDRScompleteTrace(){
    trace = NULL;
    prevTrace = NULL;       
    nextTrace = NULL;
    //hushToPrev = bdrsDEFAULT_HUSH_LENGTH;
    //hushToNext = bdrsDEFAULT_HUSH_LENGTH;
    hasBeenParsed = false;
}
/**************************************************************
 * Destructor: 
 *************************************************************/
BDRScompleteTrace::~BDRScompleteTrace(){}














///////////////////////////////////////////////////////////////
//  class BDRSsound
///////////////////////////////////////////////////////////////

/*************************************************************************
 * Constructors:
 * **********************************************************************/
bdrsSound::bdrsSound(){
    
}

bdrsSound::bdrsSound(int _nbOfSamples, double _meanTraceWidth, int _songNb){
    nbOfSamples = _nbOfSamples;
    songNb = _songNb;
    meanTraceWidth = _meanTraceWidth;
    offsetCompensation = 0;
    lastInnerStopPos = bdrsWRONG_PIXEL_VAL;
    lastOuterStopPos = bdrsWRONG_PIXEL_VAL;
    extract_val = new edgePosition_t[nbOfSamples];
    edge_topExtern = new edgePosition_t[nbOfSamples];
    edge_topIntern = new edgePosition_t[nbOfSamples];
    edge_bottomExtern = new edgePosition_t[nbOfSamples];
    edge_bottomIntern = new edgePosition_t[nbOfSamples];
}
/*************************************************************************
 * Destructors:
 * **********************************************************************/
bdrsSound::~bdrsSound(){
    //delete[] extract_val;
    freeEdges();
}

void bdrsSound::freeEdges(){
    if(edge_topExtern != NULL){
        delete[] edge_topExtern;
        edge_topExtern = NULL;
    }
    if(edge_topIntern != NULL){
        delete[] edge_topIntern;
        edge_topIntern = NULL;
    }
    if(edge_bottomExtern != NULL){  
        delete[] edge_bottomExtern;
        edge_bottomExtern = NULL;
    }
    if(edge_bottomIntern != NULL){
        delete[] edge_bottomIntern;
        edge_bottomIntern = NULL;
    }
}


/*************************************************************************
 * putTracesTogether: fetch the pieces of sound and create the final sound
 * **********************************************************************/
void bdrsSound::putTracesTogether(pBDRScompleteTrace firstTrace,
                                  vaSoundTable *pSoundData){
    extractSound(firstTrace);             
    interpolate();      
    pSoundData->pvaDataCh1 = extract_val;
}


/*************************************************************************
 * interpolate: interpolate wrong values
 * **********************************************************************/
void bdrsSound::interpolate(){
    int i;
    int firstStep, nextStep, percent;
    
    printf("----- Interpolating song %i:   0%%", songNb);

     
    //correct WRONG VALUES
    percent = 10;
    firstStep = 0;
    for(percent=10; percent<=100; percent = percent+10){
        nextStep = (int)(percent*(nbOfSamples/100));
        for(i=firstStep; i<nextStep; i++){
            if(edge_topExtern[i] == bdrsWRONG_PIXEL_VAL && 
               edge_bottomExtern[i] == bdrsWRONG_PIXEL_VAL){
                edge_topExtern[i] = edge_topExtern[i-1];
                edge_bottomExtern[i] = edge_bottomExtern[i-1];
            }
            else if(edge_topExtern[i] == bdrsWRONG_PIXEL_VAL && 
                    edge_bottomExtern[i] != bdrsWRONG_PIXEL_VAL){
                edge_topExtern[i] = edge_bottomExtern[i]-meanTraceWidth;
            }
            else if(edge_topExtern[i] != bdrsWRONG_PIXEL_VAL && 
                    edge_bottomExtern[i] == bdrsWRONG_PIXEL_VAL){
                edge_bottomExtern[i] = edge_topExtern[i]+meanTraceWidth;
            }
            if(edge_topIntern[i] == bdrsWRONG_PIXEL_VAL && 
               edge_bottomIntern[i] == bdrsWRONG_PIXEL_VAL){
                edge_topIntern[i] = edge_topIntern[i-1];
                edge_bottomIntern[i] = edge_bottomIntern[i-1];
            }
            else if(edge_topIntern[i] == bdrsWRONG_PIXEL_VAL && 
                    edge_bottomIntern[i] != bdrsWRONG_PIXEL_VAL){
                edge_topIntern[i] = edge_bottomIntern[i]+meanTraceWidth;
            }
            else if(edge_topIntern[i] != bdrsWRONG_PIXEL_VAL && 
                    edge_bottomIntern[i] == bdrsWRONG_PIXEL_VAL){
                edge_bottomIntern[i] = edge_topIntern[i]-meanTraceWidth;
            }
            //val = sum of all edges
            extract_val[i] = (edge_topExtern[i] + edge_bottomExtern[i] +
                         edge_topIntern[i] + edge_bottomIntern[i]);
        }
        printf("\b\b\b%i%%", percent); fflush(stdout);
        firstStep = nextStep;
    }
    printf("\n");
    //check first samples and correct them if necessary
    i=0;
    while(i<nbOfSamples && extract_val[i]==0){
        i++;
    }
    while(--i > 0){
        extract_val[i] = extract_val[i+1];
    }
    //check last samples and correct them if necessary
    i=nbOfSamples-1;
    while(i>=0 && extract_val[i]==0){
        i--;
    }
    while(++i < nbOfSamples){
        extract_val[i] = extract_val[i-1];
    }
    
    freeEdges();
}



/*************************************************************************
 * extractSound: fill out the complete sound buffer
 * **********************************************************************/
void bdrsSound::extractSound(pBDRScompleteTrace firstTrace){
    int bufferIdx;
    int percent;
    
    percent = 10;
    bufferIdx = loadBinaryTraces(firstTrace, 0);
    printf("----- Buffering song %i:   0%%", songNb);
    //save the other traces till the end
    while(firstTrace->getNextTrace() != NULL){
        bufferIdx = loadBinaryTraces(firstTrace->getNextTrace(), bufferIdx);
        firstTrace = firstTrace->getNextTrace();
        
        if(bufferIdx >= (int)(percent*(nbOfSamples/100))){
            printf("\b\b\b%i%%", percent); fflush(stdout);
            percent += 10;
        }
    }
    //percent display
    if(percent >100){
        printf("\n");
    }
    else{
        printf("\b\b\b%i%%\n", percent);
    }
    
    fflush(stdout);
}


/*******************************************************************************
 * loadBinaryTraces: fetch the binary trace file stored in
 *                   /RingProcessing/Traces and fill the buffer.
 *                  return the next buffer idx
 * ****************************************************************************/
int bdrsSound::loadBinaryTraces(pBDRScompleteTrace trace, int bufferIdx){
    pBDRStraceExtracted innerTrace, outerTrace;
    pBDRStrace          doubleTrace;
    int i, countOuter, countInner, count, ringNb;
    int innerStopTime, outerStopTime;
    FILE *traceFile;
    
    doubleTrace = trace->getTrace();
    innerTrace = doubleTrace->getInnerTrace();
    outerTrace = doubleTrace->getOuterTrace();
    ringNb = doubleTrace->getRingNb();
    
    //test if only outer trace exists
    if(innerTrace == NULL && outerTrace != NULL){
        //calculate offset to be compensed
        if(lastOuterStopPos == bdrsWRONG_PIXEL_VAL)
            offsetCompensation = -outerTrace->getFirstRaisingPos();
        else
            offsetCompensation = lastOuterStopPos - 
                                 outerTrace->getFirstRaisingPos();
        //load binary file
        count = outerTrace->getTraceLength();
        traceFile = openFile(doubleTrace->getTraceID(), bdrsOuter);
        loadBinaryTrace(bufferIdx, count, traceFile, bdrsOuter, ringNb);
        fclose(traceFile);
        //padding for inner trace
        for(i=0; i<count; i++){
            edge_bottomIntern[bufferIdx+i] = bdrsWRONG_PIXEL_VAL;
            edge_topIntern[bufferIdx+i] = bdrsWRONG_PIXEL_VAL;
        }
        //update next buffer idx and last amplitude
        bufferIdx += count;
        lastOuterStopPos = outerTrace->getLastRaisingPos()+offsetCompensation;
    }
    //test if only inner trace exists
    else if(innerTrace != NULL && outerTrace == NULL){
        //calculate offset to be compensed
        if(lastInnerStopPos == bdrsWRONG_PIXEL_VAL)
            offsetCompensation = -innerTrace->getFirstRaisingPos();
        else
            offsetCompensation = lastInnerStopPos -
            innerTrace->getFirstRaisingPos();
        //load binary file
        count = innerTrace->getTraceLength();
        traceFile = openFile(doubleTrace->getTraceID(), bdrsInner);
        loadBinaryTrace(bufferIdx, count, traceFile, bdrsInner, ringNb);
        fclose(traceFile);
        //padding for outer trace
        for(i=0; i<count; i++){
            edge_bottomExtern[bufferIdx+i] = bdrsWRONG_PIXEL_VAL;
            edge_topExtern[bufferIdx+i] = bdrsWRONG_PIXEL_VAL;
        }
        //update next buffer idx and last amplitude
        bufferIdx += count;
        lastInnerStopPos = innerTrace->getLastRaisingPos()+offsetCompensation;
    }
    //test if both traces exists
    else{ //(innerTrace != NULL && outterTrace != NULL)
        //calculate offset to be compensed
        if(lastInnerStopPos == bdrsWRONG_PIXEL_VAL)
            if(lastOuterStopPos == bdrsWRONG_PIXEL_VAL)
                offsetCompensation = -outerTrace->getFirstRaisingPos();
            else
                offsetCompensation = lastOuterStopPos - 
                outerTrace->getFirstRaisingPos();
        else
            offsetCompensation = lastInnerStopPos - 
            innerTrace->getFirstRaisingPos();
        //load binary file
        if(outerTrace->getStartIndex() < innerTrace->getStartIndex()){
            countOuter = outerTrace->getTraceLength();
            traceFile = openFile(doubleTrace->getTraceID(), bdrsOuter);
            loadBinaryTrace(bufferIdx, countOuter, traceFile, bdrsOuter,
                            ringNb);
            fclose(traceFile);
            count = innerTrace->getStartIndex() - outerTrace->getStartIndex();
            for(i=0; i<count; i++){
                edge_bottomIntern[bufferIdx+i] = bdrsWRONG_PIXEL_VAL;
                edge_topIntern[bufferIdx+i] = bdrsWRONG_PIXEL_VAL;
            }
            countInner = innerTrace->getTraceLength();
            bufferIdx += count;
            traceFile = openFile(doubleTrace->getTraceID(), bdrsInner);
            loadBinaryTrace(bufferIdx, countInner, traceFile, bdrsInner, 
                            ringNb);
            fclose(traceFile);
            //update next buffer idx
            bufferIdx += max(countInner,countOuter-count);
        }
        //load binary file
        else{  //(outterTrace->getStartTime() > innerTrace->getStartTime())
            countInner = innerTrace->getTraceLength();
            traceFile = openFile(doubleTrace->getTraceID(), bdrsInner);
            loadBinaryTrace(bufferIdx, countInner, traceFile, bdrsInner,
                            ringNb);
            fclose(traceFile);
            count = outerTrace->getStartIndex() - innerTrace->getStartIndex();
            for(i=0; i<count; i++){
                edge_bottomExtern[bufferIdx+i] = bdrsWRONG_PIXEL_VAL;
                edge_topExtern[bufferIdx+i] = bdrsWRONG_PIXEL_VAL;
            }
            countOuter = outerTrace->getTraceLength();
            bufferIdx += count;
            traceFile = openFile(doubleTrace->getTraceID(), bdrsOuter);
            loadBinaryTrace(bufferIdx, countOuter, traceFile, bdrsOuter,
                            ringNb);
            fclose(traceFile);
            //update next buffer idx
            bufferIdx += max(countOuter,countInner-count);
        }
        outerStopTime = outerTrace->getStartIndex() +
                        outerTrace->getTraceLength() - 1;
        innerStopTime = innerTrace->getStartIndex() +
                        innerTrace->getTraceLength() - 1;
        //padding for outer trace
        if(outerStopTime < innerStopTime){
            count = innerStopTime - outerStopTime;
            for(i=1; i<=count; i++){
                edge_bottomExtern[bufferIdx-i] = bdrsWRONG_PIXEL_VAL;
                edge_topExtern[bufferIdx-i] = bdrsWRONG_PIXEL_VAL;
            }
            
        }
        else{
            count = outerStopTime - innerStopTime;
            for(i=1; i<=count; i++){
                edge_bottomIntern[bufferIdx-i] = bdrsWRONG_PIXEL_VAL;
                edge_topIntern[bufferIdx-i] = bdrsWRONG_PIXEL_VAL;
            }
        }
        //update last amplitudes
        lastInnerStopPos = innerTrace->getLastRaisingPos()+offsetCompensation;
        lastOuterStopPos = outerTrace->getLastRaisingPos()+offsetCompensation;
    }
    
    return bufferIdx;
}




/*************************************************************************
 * loadBinaryTrace: Open binary trace file and stored amplitudes in buffer
 * **********************************************************************/
void bdrsSound::loadBinaryTrace(int bufferIdx, int count, FILE *traceFile, 
                                TraceSide side, int ringNb){
    int i;
    double increment;

    increment = vaParameters.getDefaultPixelsForward()* ringNb +
                offsetCompensation;
    if(side==bdrsInner){
        fread (&(edge_bottomIntern[bufferIdx]), sizeof(edgePosition_t), 
               count, traceFile);
        fread (&(edge_topIntern[bufferIdx]), sizeof(edgePosition_t),
               count, traceFile);
        for(i=0; i<count; i++){
            if(edge_bottomIntern[bufferIdx+i] > 0)
                edge_bottomIntern[bufferIdx+i] +=increment;
            else
                edge_bottomIntern[bufferIdx+i] = bdrsWRONG_PIXEL_VAL;
            if(edge_topIntern[bufferIdx+i] > 0)
                edge_topIntern[bufferIdx+i] += increment;
            else
                edge_topIntern[bufferIdx+i] = bdrsWRONG_PIXEL_VAL;
        }
    }
    else if(side==bdrsOuter){
        fread (&(edge_topExtern[bufferIdx]), sizeof(edgePosition_t), 
               count, traceFile);
        fread (&(edge_bottomExtern[bufferIdx]), sizeof(edgePosition_t),
               count, traceFile);
        for(i=0; i<count; i++){
            if(edge_bottomExtern[bufferIdx+i] > 0)
                edge_bottomExtern[bufferIdx+i] +=increment;
            else
                edge_bottomExtern[bufferIdx+i] = bdrsWRONG_PIXEL_VAL;
            if(edge_topExtern[bufferIdx+i] > 0)
                edge_topExtern[bufferIdx+i] += increment;
            else
                edge_topExtern[bufferIdx+i] = bdrsWRONG_PIXEL_VAL;
        }
    }
}



/*************************************************************************
* openFile: plain enough
* **********************************************************************/
FILE* bdrsSound::openFile(int traceID, TraceSide side){
    char fileName[bdrsFILENAME_LENGTH] = "0000000";
    char tmpFileName[bdrsFILENAME_LENGTH];
    char pcFilePath[vaPATHLENGTH+vaNAMELENGTH];
    FILE *traceFile;
    int traceIDlentgh;
    
    strcpy(pcFilePath, vaParameters.projectPath());
    strcat(pcFilePath,vaTRACESPATH);
    itoa(traceID, tmpFileName, 10);
    traceIDlentgh=strlen(tmpFileName);
    memcpy(&(fileName[bdrsFILENAME_LENGTH-traceIDlentgh-1]), tmpFileName,
           traceIDlentgh+1);
    strcat(pcFilePath,fileName);
    if(side == bdrsOuter){
        strcat(pcFilePath,"_O");
    }
    else if(side == bdrsInner){
        strcat(pcFilePath,"_I");
    }
    strcat(pcFilePath,".bin");
    
    traceFile = fopen(pcFilePath, "rb");
    if(traceFile==NULL){
        printf("ERROR opening file: %s\n",pcFilePath);fflush(stdout);
        vaLog.Print(vaError, "opening file: %s\n",pcFilePath);
        vaLog.CloseLogFile();
        exit(EXIT_FAILURE);
        return NULL;    // Singy: to avoid this annoying warning
    }
    else{
        return traceFile;
    }
}






