/*-----------------------------------------------------------------------------
 BDRSlinkingGeneral.cpp

 Lionel Seydoux
 Version 1.0
 created: 2007 Fribourg
 last modified: 31.01.08

 Functions: algorithms of linking
------------------------------------------------------------------------------*/
#include "BDRSlinkingGeneral.h"
#include "BDRS.h"
#include "wavAccess.h"
#include "va_last_h.h"  //BAPST
#include <limits.h>
#include <math.h> // for log in bestMatching
#define bdrsJAVACALL "java -Xmx512M -classpath " //allocate 512MB heap mem size
#define bdrsGUICALL "LinkCheckGUI.jar LinkCheckGUI "

static const int bdrsSPACE_FOR_TOPBOTTOM = 50;
static const int bdrsINC_FOR_BORDER_MODIFICATION = 100;
static const int bdrsMIN_BORDER_SPACE = 400;

static const int bdrsMAX_SONGS_NUMBER = 4000;  //BAPST (was 200)

static const double MAX_TOP_BOTTOM_DIST = 110; //55 pix top and 55 pix bottom
static const double MAX_TOP_BOTTOM_DIST_POW2 = MAX_TOP_BOTTOM_DIST *
                                               MAX_TOP_BOTTOM_DIST;





///////////////////////////////////////////////////////////////////////////////
// BDRSfrontier class
///////////////////////////////////////////////////////////////////////////////

/*****************************************************************************
 * Constructor
 * **************************************************************************/
BDRSfrontier::BDRSfrontier(pBDRStrace trace, TraceSide side){
    int i;
    
    nbOfTraces = 0;
    nbOfZones = 0;
    isAlreadyCombined = false;
    closestFrontier = NULL;
    minDist = DBL_MAX;
    bordersToTest = new FrontierBorderList;
    chunkNb = vaParameters.getCurrentChunkNumber();
    this->addTraceToFrontier(trace, side);
    for(i=0; i<bdrsMAX_NBOFTRACES_PER_CHUNK; i++){
        isLinked[i] = false;
    }
    this->initChunkLinkCtrl();
}
/*****************************************************************************
 * Destructor
 * **************************************************************************/
BDRSfrontier::~BDRSfrontier(){
    FrontierBorderListIteratorType itr;
    ChunkLinkCtrlListIterator itr2;
    
    for(itr=bordersToTest->begin(); itr!=bordersToTest->end(); itr++){
        delete (*itr);
    }
    delete bordersToTest;
    
    for(itr2=chunkLinkCtrl.begin(); itr2!=chunkLinkCtrl.end(); itr2++){
        delete (*itr2);
    }
}



/*****************************************************************************
 * addBorders: add new borders in borderList
 * 
 * **************************************************************************/
void BDRSfrontier::addBorders(int start, int stop){
    pFrontierBorder newBorder = new FrontierBorder;
    newBorder->start = start;
    newBorder->stop = stop;
    
    bordersToTest->push_back(newBorder);
}

/*****************************************************************************
 * addTraceToFrontier: add trace properties in a frontier
 *                     set the trace as "put in a frontier"
 *                     used in the frontier scanning process
 * 
*****************************************************************************/
void BDRSfrontier::addTraceToFrontier(pBDRStrace trace, TraceSide _side){
    
    side = _side;
    traces[nbOfTraces] = trace;
    stdDev[nbOfTraces] = trace->getStdDeviation(side);
    if(side==bdrsTop){
        xTime[nbOfTraces] = (int)(trace->getMean(bdrsTop));
        yTime[nbOfTraces] = trace->getStartTime();
        trace->initIsLinkedPtr(&(isLinked[nbOfTraces]), bdrsTop);
    }
    else if(side==bdrsBottom){
        xTime[nbOfTraces] = (int)trace->getMean(bdrsBottom);
        yTime[nbOfTraces] = trace->getStopTime();
        trace->initIsLinkedPtr(&(isLinked[nbOfTraces]), bdrsBottom);
    }
    else{
        vaLog.Print(vaError, "invalid argument in BDRSfrontier constructor\n");
        vaLog.CloseLogFile();
        exit(EXIT_FAILURE);
    }
    if(side==bdrsTop)
        trace->putInTopFrontier();
    else if(side==bdrsBottom)
        trace->putInBottomFrontier();
    nbOfTraces++;
}



/*****************************************************************************
 * initChunkLinkCtrl: init structure to determine the order of traces linking
 * 
*****************************************************************************/
void BDRSfrontier::initChunkLinkCtrl(){
    ChunkLinkCtrl *init;
    
    init = new ChunkLinkCtrl;
    init->couple = NULL;
    init->isOver = true;
    init->startPos = -INT_MAX;
    chunkLinkCtrl.push_back(init);
    
    init = new ChunkLinkCtrl;
    init->couple = NULL;
    init->isOver = true;
    init->startPos = INT_MAX;
    chunkLinkCtrl.push_back(init);
}



/*****************************************************************************
 * addChunkLink: add a couple in the structure to determine the order of
 *               traces linking
 * 
*****************************************************************************/
void BDRSfrontier::addChunkLink(pFrontierCouple couple, int pos){
    ChunkLinkCtrlListIterator itr;
    ChunkLinkCtrl *link;
    
    link = new ChunkLinkCtrl;
    link->couple = couple;
    link->isOver = false;
    link->startPos = pos;
    
    itr = chunkLinkCtrl.begin();
    while((*itr)->startPos < pos){
        itr++;
    }
    chunkLinkCtrl.insert(itr, link);
}



/*****************************************************************************
 * addChunkLink: set the structures to determine the order of
 *               traces linking that a couple has been linked
 * 
*****************************************************************************/
void BDRSfrontier::setLinkAsOver(pFrontierCouple couple){
    ChunkLinkCtrlListIterator itr;
    
    itr = chunkLinkCtrl.begin();
    while(itr != chunkLinkCtrl.end() && (*itr)->couple != couple){
        itr++;
    }
    if(itr != chunkLinkCtrl.end()){
        (*itr)->isOver = true;
    }
}



/*****************************************************************************
 * isLinkable: return whether a couple is linkable
 * 
*****************************************************************************/
bool BDRSfrontier::isLinkable(pFrontierCouple couple){
    ChunkLinkCtrlListIterator prev, next, cur;
    
    cur = chunkLinkCtrl.begin();
    while((*cur)->couple != couple){
        cur++;
    }
    next = cur;
    next++;
    prev = cur;
    prev--;
    
    return ((*prev)->isOver && (*next)->isOver && !((*cur)->isOver));
}












///////////////////////////////////////////////////////////////////////////////
// BDRSfrontierParser class
///////////////////////////////////////////////////////////////////////////////

/*****************************************************************************
 * Constructor
 * **************************************************************************/
BDRSfrontierParser::BDRSfrontierParser(BDRStraceListType   *_tracesList, 
                                       int _nbOfChunks, int _nbOfRings){
    int i;
    
    frontierList = new FrontierListType[2];
    lastZone.zoneNb = 0;
    tracesList = _tracesList;
    nbOfChunks = _nbOfChunks;
    nbOfRings = _nbOfRings;
    nbOfCouples = 0;
    nbOfCompleteTrace = 0;
    noGUIneed = false;
    
    for(i=0; i<bdrsMAX_CHUNK_LINK_CTRL_NODES; i++){ 
        coupleIsOver[i] = false;
    }
}
/*****************************************************************************
 * Destructor
 * **************************************************************************/
BDRSfrontierParser::~BDRSfrontierParser(){
    
    freeFrontiersList();
    freeFrontiersCouplesList();
    freeCompleteTracesList();
}

void BDRSfrontierParser::freeFrontiersList(){
    FrontierListIteratorType itr;
    
    for(itr=frontierList[0].begin(); itr!=frontierList[0].end(); itr++){
        delete (*itr);
    }
    frontierList[0].clear();
    for(itr=frontierList[1].begin(); itr!=frontierList[1].end(); itr++){
        delete (*itr);
    }
    frontierList[1].clear();
    delete[] frontierList;
}

void BDRSfrontierParser::freeFrontiersCouplesList(){
    FrontierCoupleListIteratorType itr;
    
    for(itr=frontiersToLink.begin(); itr!=frontiersToLink.end(); itr++){
        delete (*itr);
    }
    frontiersToLink.clear();
    nbOfCouples = 0;
}

void BDRSfrontierParser::freeCompleteTracesList(){
    CompleteTraceIteratorType itr;
    
    for(itr=completeTracesList.begin(); itr!=completeTracesList.end(); itr++){
        delete (*itr);
    }
    completeTracesList.clear();
    nbOfCompleteTrace = 0;
}





/*****************************************************************************
 * extractFrontiers: start frontier detection with all the traces without
 *                   outer neighborhood
 *                   save in a queue the new frontiers starts found during a
 *                   a frontier extraction
 *                   then start frontier detection will all the traces
 *                   previously put in a queue
*****************************************************************************/
void BDRSfrontierParser::extractFrontiers(){
    int i;
    BDRStraceIterator   itr;
    FrontierQueueIteratorType   queueItr;
    FrontierQueueType   topFrontierQueue;
    FrontierQueueType   bottomFrontierQueue;
    
    for(i=0; i<nbOfChunks; i++){
        vaParameters.setCurrentChunkNumber(i);
        //start frontier detection for all traces having no left neighbour
        isFirstTopFrontierOfChunk = true;
        isFirstBottomFrontierOfChunk = true;
        for(itr=tracesList[i].begin(); itr!=tracesList[i].end(); itr++){
            if((*itr)->getNbOutterNeighbours() == 0){
                startFrontier((*itr), frontierList, bdrsTop, &topFrontierQueue);
                startFrontier((*itr), frontierList, bdrsBottom,
                              &bottomFrontierQueue);
            }
        }
        
        //start top frontier detection for traces in queue
        for(queueItr = topFrontierQueue.begin();
            queueItr != topFrontierQueue.end();
            queueItr++){
            startFrontier((*queueItr), frontierList,
                          bdrsTop, &topFrontierQueue);
        }
        
        //start bottom frontier detection for traces in queue
        for(queueItr = bottomFrontierQueue.begin();
            queueItr != bottomFrontierQueue.end();
            queueItr++){
            startFrontier((*queueItr), frontierList,
                          bdrsBottom, &bottomFrontierQueue);
        }
        topFrontierQueue.clear();
        bottomFrontierQueue.clear();
        
        //analyze chunk geometry to detect zones
        if(!(frontierList[bdrsTop].empty()) &&
           !(frontierList[bdrsBottom].empty())){
            lastTopFrontierOfChunk = frontierList[bdrsTop].end();
            lastTopFrontierOfChunk--;
            lastBottomFrontierOfChunk = frontierList[bdrsBottom].end();
            lastBottomFrontierOfChunk--;
            findChunkZones();
        }
    }
    printf("----- Nb of top frontiers detected: %i\n",
           frontierList[bdrsTop].size());
    printf("----- Nb of bottom frontiers detected: %i\n",
           frontierList[bdrsBottom].size());
    vaLog.Print(vaInfo, "¦ %i top frontiers and %i bottom frontiers detected\n",
                 frontierList[bdrsTop].size(), frontierList[bdrsBottom].size());
    fflush(stdout);
    
    
    //debug fonctions
    /*for(i=0; i<=20; i++){
        displayFrontiers(i, bdrsTop);
        displayFrontiers(i, bdrsBottom);
    }*/
    /*for(i=0; i<=20; i++){
        displayFrontiers(i, bdrsTop);
        displayFrontiers(i, bdrsBottom);
    }*/
    /*for(i=0; i<=20; i++){
        displayFrontiers(i, bdrsTop);
        displayFrontiers(i, bdrsBottom);
    }*/
    /*for(i=0; i<=20; i++){
        displayFrontiers(i, bdrsTop);
        displayFrontiers(i, bdrsBottom);
    }*/

    //free memory
    topFrontierQueue.clear();
    bottomFrontierQueue.clear();
}



/*****************************************************************************
 * findChunkZones: analyse chunk geometrie and detect zones
 *                                                                   
 *                                                                   
 *                            ***************************                                       
 *                         ***                 ¦         *******               
 *                     ****                    ¦   zone 2       *          
 *                 ****                        ¦                *         
 *            *****                            *****************                           
 *           *          zone 1                *                
 *           *                                *
 *            *                                ***************        
 *             ***********                     ¦   zone 3     *                  
 *                        *                    ¦      ********               
 *                         *                   ¦     *                  
 *                          *************************                                          
 *                                                                    
*****************************************************************************/
void BDRSfrontierParser::findChunkZones(){
    FrontierListIteratorType itrT, itrB, tempItr;
    int i, j, nbOfTracesT, nbOfTracesB;
    bool zoneFound;
    
    //parses all the frontiers of the current chunk
    lastTopFrontierOfChunk++;
    lastBottomFrontierOfChunk++;
    for(itrT=firstTopFrontierOfChunk;
        itrT!=lastTopFrontierOfChunk;
        itrT++){
        nbOfTracesT = (*itrT)->getNbOfTraces();
        for(itrB=firstBottomFrontierOfChunk; 
            itrB!=lastBottomFrontierOfChunk;
            itrB++){
            nbOfTracesB = (*itrB)->getNbOfTraces();
            zoneFound = false;
            //find connected zones by finding same traces
            for(i=0; !zoneFound && i<nbOfTracesT; i++){
                for(j=0; !zoneFound && j<nbOfTracesB; j++){
                    if((*itrT)->getTrace(i) == (*itrB)->getTrace(j)){
                        lastZone.topToBottomShift = j-i;
                        (*itrT)->addZone(lastZone);
                        (*itrB)->addZone(lastZone);
                        (*itrT)->getTrace(i)->setZone(lastZone.zoneNb);
                        //(*itrB)->getTrace(i)->setZone(lastZone);
                        zoneFound = true;
                    }
                }
            }
            //apply zone nb to all trace belonging to it
            if(zoneFound){
                while(i<nbOfTracesT && j<nbOfTracesB &&
                      (*itrT)->getTrace(i) == (*itrB)->getTrace(j)){
                    (*itrT)->getTrace(i)->setZone(lastZone.zoneNb);
                    //(*itrB)->getTrace(i)->setZone(lastZone);
                    i++; j++;
                }
                lastZone.zoneNb++;
            }
        }
    }
}



/*****************************************************************************
 * startFrontier: create a new frontier object from a trace
 *                scan from the trace
 *                put the complete frontier object into the corresponding
 *                list (top or bottom one)
 * 
*****************************************************************************/
void BDRSfrontierParser::startFrontier(pBDRStrace trace, FrontierListType *list,
                              TraceSide side, FrontierQueueType *frontierQueue){
    
    pBDRSfrontier f = new BDRSfrontier(trace, side);
    scanTraces(f, trace, side, frontierQueue);
    f->setNbOfBorders(1);
    f->addBorders(f->getXTime(0), f->getXTime(f->getNbOfTraces()-1));
    list[side].push_back(f);
    if(side == bdrsTop && isFirstTopFrontierOfChunk){
        firstTopFrontierOfChunk = list[side].end();
        firstTopFrontierOfChunk--;
        isFirstTopFrontierOfChunk = false;
    }
    else if(side == bdrsBottom && isFirstBottomFrontierOfChunk){
        firstBottomFrontierOfChunk = list[side].end();
        firstBottomFrontierOfChunk--;
        isFirstBottomFrontierOfChunk = false;
    }
}



/*****************************************************************************
 * scanTraces: scan the inner neighbours of a trace 
 *             either add the neighbours in the frontier or put a new
 *             start frontier into a queue
 * 
*****************************************************************************/
void BDRSfrontierParser::scanTraces(pBDRSfrontier frontier, pBDRStrace trace,
                              TraceSide side, FrontierQueueType *frontierQueue){
    int i,j;
    bool isEndOfFrontier;
    
    isEndOfFrontier = false;
    while(trace->getNbInnerNeighbours() > 0 && !isEndOfFrontier){
        if(trace->getNbInnerNeighbours() == 1){
            if(trace->getInnerNeighbour(0)->getNbOutterNeighbours() == 1){
                if((!trace->getInnerNeighbour(0)->isAlreadyInTopFrontier() && 
                    side==bdrsTop) ||
                    (!trace->getInnerNeighbour(0)->isAlreadyInBottomFrontier()&& 
                    side==bdrsBottom)){
                    frontier->addTraceToFrontier(trace->getInnerNeighbour(0), 
                                                 side);
                }
                else{
                    //end of the frontier
                    isEndOfFrontier = true;
                }
            }
            
            else{   //(trace->getInnerNeighbour(0)->getNbOutterNeighbours() > 1)
                i = findNearestOutterNeighboursOfInnerNeighbour(trace, side);
                if(trace->getInnerNeighbour(0)->getOutterNeighbour(i)==trace){
                    if((!trace->getInnerNeighbour(0)->isAlreadyInTopFrontier()
                        && side==bdrsTop) ||
                      (!trace->getInnerNeighbour(0)->isAlreadyInBottomFrontier()
                        && side==bdrsBottom)){
                        frontier->addTraceToFrontier(
                                             trace->getInnerNeighbour(0), side);
                    }
                    else{
                    //end of the frontier
                    isEndOfFrontier = true;
                    }
                }
                else{
                    //end of the frontier
                    isEndOfFrontier = true;
                }
            }            
            trace = trace->getInnerNeighbour(0);
        }
        else{ //(trace->getNbInnerNeighbours() > 1)
            i = findNearestInnerNeighbours(trace, side);
            
            for(j=0; j<trace->getNbInnerNeighbours(); j++){
                if(j != i){
                    if((!trace->getInnerNeighbour(j)->isAlreadyInTopFrontier()
                        && side==bdrsTop) ||
                      (!trace->getInnerNeighbour(j)->isAlreadyInBottomFrontier()
                        && side==bdrsBottom)){
                    //save the new start trace in a queue
                        frontierQueue->push_back(trace->getInnerNeighbour(j));
                    }
                }
                else{
                //continue frontier for nearest neighbour
                    if((!trace->getInnerNeighbour(j)->isAlreadyInTopFrontier()
                        && side==bdrsTop) ||
                       (!trace->getInnerNeighbour(j)->isAlreadyInBottomFrontier()
                        && side==bdrsBottom)){
                        frontier->addTraceToFrontier(
                                             trace->getInnerNeighbour(j), side);
                    }
                }
            }
            trace = trace->getInnerNeighbour(i);
        }
    }
}



/*****************************************************************************
 * findNearestInnerNeighbours: return a pointer to the inner neighbour beeing
 *                             the closest to a trace
 * 
*****************************************************************************/
int BDRSfrontierParser::findNearestInnerNeighbours(pBDRStrace trace, TraceSide side)
{
    int traceTime, difference;
    int retIdx = 0;
    
    difference = INT_MAX;
    
    if(side == bdrsTop)
    {
        traceTime = trace->getStartTime();

        for(int i = 0; i < trace->getNbInnerNeighbours(); i++)
        {
            if(fabs(trace->getInnerNeighbour(i)->getStartTime() - traceTime) < difference)
            {
                difference = (int)fabs(trace->getInnerNeighbour(i)->getStartTime() - traceTime);
                retIdx = i;
            }
        }
    }
    else
    {
        traceTime = trace->getStopTime();

        for(int i = 0; i < trace->getNbInnerNeighbours(); i++)
        {
            if(fabs(trace->getInnerNeighbour(i)->getStopTime() - traceTime) < difference)
            {
                difference = (int)fabs(trace->getInnerNeighbour(i)->getStopTime() - traceTime);
                retIdx = i;
            }
        } 
    }
    
    return retIdx;
}



/*****************************************************************************
 * findNearestOuterNeighbours: return a pointer to the outer neighbour beeing
 *                             the closest to a trace
 * 
*****************************************************************************/
int BDRSfrontierParser::findNearestOuterNeighbours(pBDRStrace trace, TraceSide side)
{
    int traceTime, difference;
    int retIdx = 0;
    
    difference = INT_MAX;
    
    if(side == bdrsTop)
    {
        traceTime = trace->getStartTime();

        for(int i = 0; i < trace->getNbOutterNeighbours(); i++)
        {
            if(fabs(trace->getOutterNeighbour(i)->getStartTime() - traceTime) < difference)
            {
                difference = (int)fabs(trace->getOutterNeighbour(i)->getStartTime() - traceTime);
                retIdx = i;
            }
        }
    }
    else
    {
        traceTime = trace->getStopTime();

        for(int i = 0; i < trace->getNbOutterNeighbours(); i++)
        {
            if(fabs(trace->getOutterNeighbour(i)->getStopTime() - traceTime) < difference)
            {
                difference = (int)fabs(trace->getOutterNeighbour(i)->getStopTime() - traceTime);
                retIdx = i;
            }
        } 
    }
    
    return retIdx;
}



/*****************************************************************************
 * findNearestOutterNeighboursOfInnerNeighbour:          
 *                                                      ¦   ¦
 *                       return value if processing     ¦   ¦
 *                       top of frontier             -> ¦   ¦
 *                                                      ¦   ¦
 *                                                      ¦   ¦
 *                                                      ¦   ¦
 *                                                          ¦
 *                                                          ¦ <- INNER NEIGHBOUR
 *                                                      ¦   ¦
 *                                                      ¦   ¦
 *                                             TRACE -> ¦   ¦
 *                                                      ¦   ¦
 *                       return value if processing     ¦   ¦
 *                       bottom of frontier          -> ¦   ¦
 *                                                      ¦   ¦
 * 
 * 
 * this function returns the closest outer neighbour of the unique inner
 * neighbour of a trace
 * 
*****************************************************************************/
int BDRSfrontierParser::findNearestOutterNeighboursOfInnerNeighbour(pBDRStrace trace, TraceSide side)
{
    int innerTraceTime, difference;
    int retIdx = 0;
    pBDRStrace innerTrace;
    difference = INT_MAX;
    
    innerTrace = trace->getInnerNeighbour(0);
    
    if(side == bdrsTop)
    {
        innerTraceTime = innerTrace->getStartTime();
        for(int i = 0; i < innerTrace->getNbOutterNeighbours(); i++)
        {
            if(fabs(innerTrace->getOutterNeighbour(i)->getStartTime() - innerTraceTime) < difference)
            {
                difference = (int)fabs(innerTraceTime - innerTrace->getOutterNeighbour(i)->getStartTime());
                retIdx = i;
            }
        }
    }
    else
    {
        innerTraceTime = innerTrace->getStopTime();
        for(int i = 0; i < innerTrace->getNbOutterNeighbours(); i++)
        {
            if(fabs(innerTrace->getOutterNeighbour(i)->getStopTime() - innerTraceTime) < difference)
            {
                difference = (int)fabs(innerTraceTime - innerTrace->getOutterNeighbour(i)->getStopTime());
                retIdx = i;
            }
        }
    }
    
    return retIdx;
}

/*****************************************************************************
 * combineFrontiers: assemble the top and bottom frontiers into couples that
 *                   form the same chunk separation
 *                   try all the top and bottom frontiers combinations several
 *                   times until no more couple is found
 *                   sort those couples from the most promising
 * 
*****************************************************************************/
void BDRSfrontierParser::combineFrontiers(bool autoDetectWayOfReading,
                                          bool readFromCenterToBorder){
    FrontierListIteratorType itrTop, itrBottom;
    bool anyChangesWereDone, shouldCorrectBorders, mutex;
    int count, nbTries;
    
    if(autoDetectWayOfReading){
        detectWayOfReading();
    }
    else{
        vaParameters.setReadFromCenterToBorder(readFromCenterToBorder);
    }
    
    closeRecord();
    
    anyChangesWereDone = true;
    shouldCorrectBorders = false;
    mutex = true;
    count=0;
    nbTries=0;
    //try to find new combinations until all frontiers are linked
    while(anyChangesWereDone || nbTries<=1){
        count++;
        //test all possible combination of top- and bottom-frontier
        for(itrTop=frontierList[bdrsTop].begin(); 
            itrTop!=frontierList[bdrsTop].end();
            itrTop++){
            for(itrBottom=frontierList[bdrsBottom].begin(); 
                itrBottom!=frontierList[bdrsBottom].end();
                itrBottom++){
                if(mutex){
                    findMinimumDist((*itrTop), (*itrBottom),
                                    shouldCorrectBorders);
                }
                else{
                    findMinimumDist2((*itrTop), (*itrBottom), false);
                }
            }
        }

        //correct borders if needed
        anyChangesWereDone = false;
        if(shouldCorrectBorders && !mutex){
            anyChangesWereDone = false;
            for(itrTop=frontierList[bdrsTop].begin(); 
                itrTop!=frontierList[bdrsTop].end();
                itrTop++){
                if(correctBorders(*itrTop)){
                    anyChangesWereDone = true;
                }
            }
            for(itrBottom=frontierList[bdrsBottom].begin(); 
                itrBottom!=frontierList[bdrsBottom].end();
                itrBottom++){
                if(correctBorders(*itrBottom)){
                    anyChangesWereDone = true;
                }
            }
        }
        
        //apply combining if possible
        if(mutex){
            for(itrTop=frontierList[bdrsTop].begin(); 
                itrTop!=frontierList[bdrsTop].end();
                itrTop++){
                if(applyCombining(*itrTop, shouldCorrectBorders, false)){
                    anyChangesWereDone = true;
                }
            }
            if(!shouldCorrectBorders){
                for(itrBottom=frontierList[bdrsBottom].begin(); 
                    itrBottom!=frontierList[bdrsBottom].end();
                    itrBottom++){
                    if(applyCombining(*itrBottom, shouldCorrectBorders,false)){
                        anyChangesWereDone = true;
                    }
                }
            }
        }
        
        //test if all frontier have been combined
        for(itrTop=frontierList[bdrsTop].begin(); 
            itrTop!=frontierList[bdrsTop].end();
            itrTop++){
            (*itrTop)->setClosestFrontier(NULL);
            (*itrTop)->setMinimumDist(DBL_MAX);
        }
        for(itrBottom=frontierList[bdrsBottom].begin(); 
            itrBottom!=frontierList[bdrsBottom].end();
            itrBottom++){
            (*itrBottom)->setClosestFrontier(NULL);
            (*itrBottom)->setMinimumDist(DBL_MAX);
        }
        
        //update control variables in order to know whether to stop or carry on
        if((!anyChangesWereDone && nbTries==0 && !shouldCorrectBorders)){
            shouldCorrectBorders = true;
            anyChangesWereDone = true;
            nbTries++;
        }
        else if(anyChangesWereDone){
            nbTries=0;
        }
        else{
            nbTries++;
        }
        if(shouldCorrectBorders){
            mutex = !mutex;
        }
    }
    
    //end of combining
    printf("----- Nb of iteration for frontier parser: %i\n", count);
    printf("----- Nb of couples detected: %i\n", nbOfCouples);
    vaLog.Print(vaInfo, "¦ nb of couples detected: %i\n", nbOfCouples);
}



/*****************************************************************************
 * findMinimumDist: calculate the distance between the frontier in argument
 *                  determine if they are mutually the closest frontier
 *                  DOES test if another chunk exist between them
 * 
*****************************************************************************/
bool BDRSfrontierParser::findMinimumDist(pBDRSfrontier f1, pBDRSfrontier f2, bool allCombined)
{
    int i, j, k, nbOfTries, triesItr;
    int minDistItr = 0;
    int *f1startIdx, *f1stopIdx, *f2startIdx, *f2stopIdx, *startPos, *stopPos;
    double *dist, minDist;
    FrontierBorderListIteratorType f1_itr, f2_itr;
    FrontierBorderList *f1_borders, *f2_borders;

    bool foundMinDist = false;
    
    if(f1->getChunkNb() == f2->getChunkNb())
        return false;

    nbOfTries = f1->getNbOfBorders() * f2->getNbOfBorders();
    if(nbOfTries == 0)
        return false;
    f1startIdx = new int[nbOfTries];
    f1stopIdx  = new int[nbOfTries];
    f2startIdx = new int[nbOfTries];
    f2stopIdx  = new int[nbOfTries];
    startPos = new int[nbOfTries];
    stopPos  = new int[nbOfTries];
    dist = new double[nbOfTries];
    
    triesItr = 0;
    minDist = DBL_MAX;
    
    //parses all borders
    f1_borders = f1->getBorders();
    f2_borders = f2->getBorders();

    for(f1_itr = f1_borders->begin(); f1_itr != f1_borders->end(); f1_itr++)
    {
        for(f2_itr = f2_borders->begin(); f2_itr != f2_borders->end(); f2_itr++)
        {
            //define the range 
            startPos[triesItr] = max((*f1_itr)->start, (*f2_itr)->start);
            stopPos[triesItr] = min((*f1_itr)->stop, (*f2_itr)->stop);
            
            //test if frontiers are completely different
            if(startPos[triesItr] < stopPos[triesItr])
            {
                //reach first idx of top frontier
                i=0;
                while(f1->getXTime(i) < startPos[triesItr]) {i++;}
                //reach first idx of bottom frontier
                f1startIdx[triesItr] = i; j=0;
                while(f2->getXTime(j) < startPos[triesItr]) {j++;}
                //calculate the mean spacing
                f2startIdx[triesItr] = j; k=0; dist[triesItr]=0;

                while(i < f1->getNbOfTraces() && j < f2->getNbOfTraces() &&
                      f1->getXTime(i)<=stopPos[triesItr] && f2->getXTime(j)<=stopPos[triesItr] &&
                      thereIsNoOtherChunkBetween(f1, f2, i, j))
                {
                    dist[triesItr] += (f1->getYTime(i) - f2->getYTime(j));
                    i++; j++; k++;
                }

                f1stopIdx[triesItr] = i-1; f2stopIdx[triesItr] = j-1;
                if(!thereIsNoOtherChunkBetween(f1, f2, i, j)){
                    if(i!=f1startIdx[triesItr] && j!=f2startIdx[triesItr]){
                        stopPos[triesItr] = max(f1->getXTime(i-1), f2->getXTime(j-1));
                    }
                }
                
                //adapt distance for special cases
                if(k > 0)
                    dist[triesItr] /= k;
                if(dist[triesItr] < 0 || k == 0)
                    dist[triesItr] = DBL_MAX;

                if(dist[triesItr] < minDist)
                {
                    minDist = dist[triesItr];
                    minDistItr = triesItr;
                }
            }
            else
                dist[triesItr] = DBL_MAX;

            triesItr++;
        }
    }
    
    //if a min dist were found
    if(minDist > 0 && minDist < DBL_MAX){        
        if(!allCombined){
            if(!f1->isCombined() && minDist < f1->getMinimumDist()){
                f1->setMinimumDist(minDist);
                f1->setClosestFrontier(f2);
                f1->setStartIdx(f1startIdx[minDistItr]);
                f1->setStopIdx(f1stopIdx[minDistItr]);
                f1->setStartPos(startPos[minDistItr]);
                f1->setStopPos(stopPos[minDistItr]);
                foundMinDist = true;
                if(f2->isCombined() && minDist < f2->getMinimumDist()){
                    f2->setMinimumDist(minDist);
                    f2->setClosestFrontier(f1);
                    f2->setStartIdx(f2startIdx[minDistItr]);
                    f2->setStopIdx(f2stopIdx[minDistItr]);
                    f2->setStartPos(startPos[minDistItr]);
                    f2->setStopPos(stopPos[minDistItr]);
                }
            }
            if(!f2->isCombined() && minDist < f2->getMinimumDist()){
                f2->setMinimumDist(minDist);
                f2->setClosestFrontier(f1);
                f2->setStartIdx(f2startIdx[minDistItr]);
                f2->setStopIdx(f2stopIdx[minDistItr]);
                f2->setStartPos(startPos[minDistItr]);
                f2->setStopPos(stopPos[minDistItr]);
                foundMinDist = true;
                if(f1->isCombined() && minDist < f1->getMinimumDist()){
                    f1->setMinimumDist(minDist);
                    f1->setClosestFrontier(f2);
                    f1->setStartIdx(f1startIdx[minDistItr]);
                    f1->setStopIdx(f1stopIdx[minDistItr]);
                    f1->setStartPos(startPos[minDistItr]);
                    f1->setStopPos(stopPos[minDistItr]);
                }
            }
        }
        else{
            if(minDist < f1->getMinimumDist()){
                f1->setMinimumDist(minDist);
                f1->setClosestFrontier(f2);
                f1->setStartIdx(f1startIdx[minDistItr]);
                f1->setStopIdx(f1stopIdx[minDistItr]);
                f1->setStartPos(startPos[minDistItr]);
                f1->setStopPos(stopPos[minDistItr]);
                //f1->setBorder(**min_f1_itr);
                foundMinDist = true;
            }
            if(minDist < f2->getMinimumDist()){
                f2->setMinimumDist(minDist);
                f2->setClosestFrontier(f1);
                f2->setStartIdx(f2startIdx[minDistItr]);
                f2->setStopIdx(f2stopIdx[minDistItr]);
                f2->setStartPos(startPos[minDistItr]);
                f2->setStopPos(stopPos[minDistItr]);
                //f2->setBorder(**min_f2_itr);
                foundMinDist = true;
            }
        }
    }
    
    
    //free memory
    delete[] f1startIdx; delete[] f1stopIdx;
    delete[] f2startIdx; delete[] f2stopIdx;
    delete[] startPos; delete[] stopPos; delete[] dist;
    
    return foundMinDist;
}



/*****************************************************************************
 * findMinimumDist: calculate the distance between the frontier in argument
 *                  determine if they are mutually the closest frontier
 *                  DOES NOT test if another chunk exist between them
 * 
*****************************************************************************/
bool BDRSfrontierParser::findMinimumDist2(pBDRSfrontier f1, pBDRSfrontier f2, bool isCloseRecord)
{
    int i, j, k, nbOfTries, triesItr;
    int minDistItr = 0;
    int *f1startIdx, *f1stopIdx, *f2startIdx, *f2stopIdx, *startPos, *stopPos;
    double *dist, minDist;
    FrontierBorderListIteratorType f1_itr, f2_itr, min_f1_itr, min_f2_itr;
    FrontierBorderList *f1_borders, *f2_borders;
    bool foundMinDist = false;
    
    if(f1->getChunkNb() == f2->getChunkNb())
        return false;

    nbOfTries = f1->getNbOfBorders() * f2->getNbOfBorders();
    if(nbOfTries == 0)
        return false;
    f1startIdx = new int[nbOfTries];
    f1stopIdx  = new int[nbOfTries];
    f2startIdx = new int[nbOfTries];
    f2stopIdx  = new int[nbOfTries];
    startPos = new int[nbOfTries];
    stopPos  = new int[nbOfTries];
    dist = new double[nbOfTries];
    
    triesItr = 0;
    minDist = DBL_MAX;
    //parses all borders
    f1_borders = f1->getBorders();
    f2_borders = f2->getBorders();

    for(f1_itr = f1_borders->begin(); f1_itr != f1_borders->end(); f1_itr++)
    {
        for(f2_itr = f2_borders->begin(); f2_itr != f2_borders->end(); f2_itr++)
        {
            //define the range
            startPos[triesItr] = max((*f1_itr)->start, (*f2_itr)->start);
            stopPos[triesItr] = min((*f1_itr)->stop, (*f2_itr)->stop);
            
            //test if frontiers are completely different
            if(startPos[triesItr] < stopPos[triesItr] && stopPos[triesItr]-startPos[triesItr] > bdrsMIN_BORDER_SPACE)
            {
                //reach first idx of top frontier
                i=0;
                while(f1->getXTime(i) < startPos[triesItr]){i++;}
                //reach first idx of bottom frontier
                f1startIdx[triesItr] = i; j=0;
                while(f2->getXTime(j) < startPos[triesItr]){j++;}
                //calculate the mean spacing
                f2startIdx[triesItr] = j; k=0; dist[triesItr]=0;

                while(i < f1->getNbOfTraces() && j < f2->getNbOfTraces() &&
                      f1->getXTime(i)<=stopPos[triesItr] && f2->getXTime(j)<=stopPos[triesItr])
                {
                    dist[triesItr] += (f1->getYTime(i) - f2->getYTime(j));
                    i++; j++; k++;
                }
                
                //adapt min distance for special cases
                f1stopIdx[triesItr] = i-1; f2stopIdx[triesItr] = j-1;

                if(k > 0)
                    dist[triesItr] /= k;
                if((dist[triesItr] < 0 && !isCloseRecord) || k == 0)
                    dist[triesItr] = DBL_MAX;

                if(dist[triesItr] < minDist)
                {
                    minDist = dist[triesItr];
                    minDistItr = triesItr;
                    min_f1_itr =  f1_itr;
                    min_f2_itr =  f2_itr;
                }
            }
            else
                dist[triesItr] = DBL_MAX;

            triesItr++;
        }
    }
    
    //test if a min dist has been found
    if((minDist > 0 && minDist < DBL_MAX && !isCloseRecord) || (minDist < DBL_MAX && isCloseRecord))
    {
        if(minDist < f1->getMinimumDist())
        {
            f1->setMinimumDist(minDist);
            f1->setClosestFrontier(f2);
            f1->setStartIdx(f1startIdx[minDistItr]);
            f1->setStopIdx(f1stopIdx[minDistItr]);
            f1->setStartPos(startPos[minDistItr]);
            f1->setStopPos(stopPos[minDistItr]);
            f1->setBorder(**min_f1_itr);
            foundMinDist = true;
        }
        if(minDist < f2->getMinimumDist())
        {
            f2->setMinimumDist(minDist);
            f2->setClosestFrontier(f1);
            f2->setStartIdx(f2startIdx[minDistItr]);
            f2->setStopIdx(f2stopIdx[minDistItr]);
            f2->setStartPos(startPos[minDistItr]);
            f2->setStopPos(stopPos[minDistItr]);
            f2->setBorder(**min_f2_itr);
            foundMinDist = true;
        }
    }
    
    //free memory
    delete[] f1startIdx; delete[] f1stopIdx;
    delete[] f2startIdx; delete[] f2stopIdx;
    delete[] startPos; delete[] stopPos; delete[] dist;
    
    return foundMinDist;
}



/*****************************************************************************
 * applyCombining: calculate the distance between the frontier in argument
 *                  determine if they are mutually the closest frontier
 *                  DOES NOT test if another chunk exist between them
 * 
*****************************************************************************/
bool BDRSfrontierParser::applyCombining(pBDRSfrontier f, bool allCombined,
                                        bool isCloseRecord){
    pBDRSfrontier f1 = NULL;
    pBDRSfrontier f2 = NULL;
    int i;
    
    //first test if could be combined
    if((allCombined || !f->isCombined()) && f->getClosestFrontier()!=NULL)
    {
        //test if f1 and f2 are mutual closest frontiers
        if(f->getSide() == bdrsTop){
            f1 = f;
            f2 = f->getClosestFrontier();
        }
        else if(f->getSide() == bdrsBottom){
            f2 = f;
            f1 = f->getClosestFrontier();
        }
        
        //if top-bottom limit of record, test frontiers are no already combined
        if(isCloseRecord){
            for(i=0; i<nbDoubloon; i++){
                if(f1->getChunkNb()==chunk1List[i]-1 &&
                   f2->getChunkNb()==chunk2List[i]-1 &&
                   coupleIsOver[i]){
                    return false;
                }
            }
        }
        
        //check whether both are minimum dist to each other
        if(f1->getClosestFrontier() == f2 && f2->getClosestFrontier() == f1){
            //create the couple if length > 0
            if(f1->getStopPos() - f1->getStartPos() < bdrsMIN_BORDER_SPACE){
                return false;
            }
            
            createFrontierCouple(f1, f2, f1->getStartIdx(), f1->getStopIdx(), 
                                 f2->getStartIdx(), f2->getStopIdx(),
                                 f->getStartPos(), f->getStopPos(),
                                 isCloseRecord);
            if(isCloseRecord){
                for(i=0; i<nbDoubloon; i++){
                    if(f1->getChunkNb()==chunk1List[i]-1 &&
                       f2->getChunkNb()==chunk2List[i]-1){
                        coupleIsOver[i] = true;
                    }
                }
            }
                        
            return true;
        }
    }
    return false;
}



/*****************************************************************************
 * correctBorders: ajdusts borders of frontiers if another chunk was
 *                 present between it and another one.
 * 
*****************************************************************************/
bool BDRSfrontierParser::correctBorders(pBDRSfrontier f){
    int i, j;
    pBDRSfrontier f1 = NULL;
    pBDRSfrontier f2 = NULL;
    FrontierBorder f1Border, f2Border;
    bool changesHappened = false;
    
    if(f->getClosestFrontier() != NULL){
        if(f->getSide() == bdrsTop){
            f1 = f;
            f2 = f->getClosestFrontier();
        }
        else if(f->getSide() == bdrsBottom){
            f2 = f;
            f1 = f->getClosestFrontier();
        }
        //check whether both are minimum dist to each other
        if(f1->getClosestFrontier() == f2 && f2->getClosestFrontier() == f1){
            //check if border limits are correct (start<stop)
            f1Border = f1->getBorder();
            f2Border = f2->getBorder();
            if(f1Border.start >= f1Border.stop ||
               f2Border.start >= f2Border.stop){
                return false;
            }
            
            //check if border length are big enough
            if(f1Border.stop - f1Border.start < bdrsMIN_BORDER_SPACE){
                changeBorders(f1, f1Border.start, f1Border.stop);
                f1Border.start = f1Border.stop;
                f1->setBorder(f1Border);
                changesHappened = true;
            }
            if(f2Border.stop - f2Border.start < bdrsMIN_BORDER_SPACE){
                changeBorders(f2, f2Border.start, f2Border.stop);
                f2Border.start = f2Border.stop;
                f2->setBorder(f2Border);
                changesHappened = true;
            }
            if(changesHappened){
                return true;
            }
            
            //reach first idx of top frontier
            i=0;
            while(f1->getXTime(i) < f1->getStartPos()){i++;}
            //reach first idx of bottom frontier
            j=0;
            while(f2->getXTime(j) < f2->getStartPos()){j++;}
            //calculate the mean spacing
            if(f1->getXTime(i)<=f1->getStopPos() &&
               f2->getXTime(j)<=f2->getStopPos() &&
               !thereIsNoOtherChunkBetween(f1, f2, i, j)){
                //change borders into f1 and f2
                if(f1Border.start < f2Border.start){
                    if(f1Border.start+bdrsINC_FOR_BORDER_MODIFICATION >
                       f1Border.stop){
                        changeBorders(f1, f1Border.start, f1Border.stop);
                        f1Border.start = f1Border.stop;
                    }
                    else{
                        changeBorders(f1, f1Border.start, f1Border.start + 
                                          bdrsINC_FOR_BORDER_MODIFICATION);
                        f1Border.start += bdrsINC_FOR_BORDER_MODIFICATION;
                    }
                    f1->setBorder(f1Border);
                }
                else{
                    if(f2Border.start+bdrsINC_FOR_BORDER_MODIFICATION >
                       f2Border.stop){
                        changeBorders(f2, f2Border.start, f2Border.stop);
                        f2Border.start = f2Border.stop;
                    }
                    else{
                        changeBorders(f2, f2Border.start, f2Border.start + 
                                          bdrsINC_FOR_BORDER_MODIFICATION);
                        f2Border.start += bdrsINC_FOR_BORDER_MODIFICATION;
                    }
                    f2->setBorder(f2Border);
                }
                return true;
            }
        }
    }
    return false;
}



/*****************************************************************************
 * sortAccordingToCommonLength: condition used in STD stable_sort() method
 *                              to sort the frontier from the most promising
*****************************************************************************/
bool sortAccordingToCommonLength(
                                    pFrontierCouple obj1, pFrontierCouple obj2){
    return (obj1->commonLength > obj2->commonLength);
}

/*****************************************************************************
 * sortAccordingToInvCommonLength: condition used in STD stable_sort() method
 *                              to sort the frontier from the most promising
*****************************************************************************/
bool sortAccordingToInvCommonLength(
                                    pFrontierCouple obj1, pFrontierCouple obj2){
    return (obj1->commonLength < obj2->commonLength);
}

/*****************************************************************************
 * sortAccordingToReliability: condition used in STD stable_sort() method
 *                              to sort the frontier from the most promising
*****************************************************************************/
bool sortAccordingToReliability(
                                    pFrontierCouple obj1, pFrontierCouple obj2){
    return (obj1->reliability > obj2->reliability);
}





/*****************************************************************************
 * createFrontierCouplee: create the new couple object
 *                        update the border to be tested
 * 
*****************************************************************************/
FrontierCouple* BDRSfrontierParser::createFrontierCouple(pBDRSfrontier f1,
                                                         pBDRSfrontier f2,
                                                         int f1startIdx,
                                                         int f1stopIdx,
                                                         int f2startIdx,
                                                         int f2stopIdx,
                                                         int startPos,
                                                         int stopPos,
                                                         bool isTopBottom){
    
    if(f1->getNbOfBorders() < 1 || f2->getNbOfBorders() < 1){
        return NULL;
    }
    
    printf("--- top frontier of chunk %i and bottom frontier of chunk %i\n", 
                                                           f1->getChunkNb(),
                                                           f2->getChunkNb());
    printf("--- top with %i traces and bottom with %i traces\n", 
                                                           f1->getNbOfTraces(),
                                                           f2->getNbOfTraces());
    pFrontierCouple newCouple;
    
    newCouple = new FrontierCouple;
    newCouple->bottomFrontier = f1;
    newCouple->topFrontier = f2;
    newCouple->bottomStartIdx = f1startIdx;
    newCouple->bottomStopIdx = f1stopIdx;
    newCouple->topStartIdx = f2startIdx;
    newCouple->topStopIdx = f2stopIdx;
    newCouple->commonLength = stopPos-startPos;
    newCouple->isTopBottomFrontier = isTopBottom;
    frontiersToLink.push_back(newCouple);
    f1->setAsCombined();
    f2->setAsCombined();
    
    
    f1->addChunkLink(newCouple, startPos);
    f2->addChunkLink(newCouple, startPos);

    //change borders into f1 and f2
    changeBorders(f1, startPos, stopPos);
    changeBorders(f2, startPos, stopPos);
    
    nbOfCouples++;
    
    return newCouple;
}



/*****************************************************************************
 * thereIsNoOtherChunkBetween: check if a chunk exists between two frontiers
 * 
*****************************************************************************/
bool BDRSfrontierParser::thereIsNoOtherChunkBetween(pBDRSfrontier f1,
                                                    pBDRSfrontier f2,
                                                    int i, int j){
    bool overFlow;
    int decimationFactor, nbCol, chunk1, chunk2, inc;
    int xStart, xStop, yStart, yStop, x, y;
    double a, b;
    unsigned char chunk;
    
    if(i >= f1->getNbOfTraces() || j >= f2->getNbOfTraces()){
        return false;
    }
    
    //find coordinates
    decimationFactor = vaParameters.getDecimationFactor();
    nbCol = vaParameters.getCracksNbCol();
    chunk1 = f1->getChunkNb() + 1;
    chunk2 = f2->getChunkNb() + 1;
    xStart = (int)(f2->getXTime(j) / decimationFactor);
    xStop = (int) (f1->getXTime(i) / decimationFactor);
    yStart = (int)(f2->getYTime(j) / decimationFactor);
    yStop = (int) (f1->getYTime(i) / decimationFactor);
    
    if(yStop  < yStart)
        return false;
    if(xStop < xStart){
        inc = -1;
    }
    else{
        inc = 1;
    }
    
    //calculate line equation
    if(xStop-xStart == 0){
        overFlow = true;
    }
    else{
        overFlow = false;
        a = (double)(yStop-yStart)/(double)(xStop-xStart); //  dy/dx
        b = (double)yStart-(a*xStart);           // we know y = ax+b
    }
    
    //test all pixels along the line
    if((xStop-xStart) < (yStop-yStart)){
        for(y=yStart; y < yStop; y++){
            if(overFlow)
                x=xStart;
            else
                x=(int)((y-b)/a);
            chunk = bdrsAttr.cracksDefinition->data.ptr[y*nbCol+x];
            if(chunk != MINPIXELVALUE && chunk != MAXPIXELVALUE &&
               chunk != chunk1 && chunk != chunk2){ //test chunk nb
                return false;
            }
        }
    }
    else{
        for(x=xStart; x != xStop; x+=inc){
            y=(int)(a*x+b);
            chunk = bdrsAttr.cracksDefinition->data.ptr[y*nbCol+x];
            if(chunk != MINPIXELVALUE && chunk != MAXPIXELVALUE &&
               chunk != chunk1 && chunk != chunk2){ //test chunk nb
                return false;
            }
        }
    }
    
    return true;
}



/*****************************************************************************
 * changeBorders: update the border to be tested
 * 
*****************************************************************************/
void BDRSfrontierParser::changeBorders(pBDRSfrontier f, int startPos, 
                                       int stopPos){
    FrontierBorderListIteratorType itr, endOfList;
    FrontierBorderList *borders;
    bool lastBorderHasBeenProcessed;
    
    borders = f->getBorders();
    itr = borders->begin();
    endOfList = borders->end(); endOfList--;
    lastBorderHasBeenProcessed = false;
    while(!lastBorderHasBeenProcessed){
        if(itr == endOfList){
            lastBorderHasBeenProcessed = true;
        }
        //find the border into frontier that should be processed
        if(startPos >=(*itr)->start && stopPos <=(*itr)->stop){
            if(startPos==(*itr)->start){
                if(stopPos==(*itr)->stop){
                    f->decNbOfBorders();
                    itr = borders->erase(itr);
                }
                else{
                    if(stopPos < (*itr)->stop){
                        f->addBorders(stopPos, (*itr)->stop);
                        itr = borders->erase(itr);
                    }
                    else{
                        f->decNbOfBorders();
                        itr = borders->erase(itr);
                    }
                }
            }
            else{
                if(stopPos==(*itr)->stop){
                    f->addBorders((*itr)->start, startPos);
                    itr = borders->erase(itr);
                }
                else{
                    f->addBorders((*itr)->start, startPos);
                    f->addBorders(stopPos, (*itr)->stop);
                    f->incNbOfBorders();
                    itr = borders->erase(itr);
                }
            }
            itr--; //needed because of erasing
        }
        itr++;
    }
}



/*****************************************************************************
 * closeRing: link traces between top and bottom of the record
 * 
*****************************************************************************/
void BDRSfrontierParser::closeRecord()
{
    FrontierListIteratorType itr, itrB, itrT;
    FrontierListIteratorType firstBitr, firstTitr, lastBitr, lastTitr;
    pBDRStrace   topTrace, bottomTrace;
    pBDRSfrontier topFrontier = NULL;
    pBDRSfrontier bottomFrontier = NULL;
    FrontierBorderListIteratorType f1_itr, f2_itr;
    int i, j, k;
    double dist, minDist, offset;
    double lowLimit, highLimit;
    double minLowLimit = 0;
    double minHighLimit = 0;
    int f1startIdx, f2startIdx, f1stopIdx, f2stopIdx;
    int shift = 0;
    FrontierCouple* couple;
    
    findSimilarTopBottomChunks();

    offset = (double)vaParameters.getLinesPerRing();

    //combine frontiers
    for(k = 0; k < nbDoubloon; k++)
    {
        firstBitr = (FrontierListIteratorType)NULL; firstTitr = (FrontierListIteratorType)NULL;  //BAPST casting
        lastBitr = (FrontierListIteratorType)NULL; lastTitr = (FrontierListIteratorType)NULL;

        //find first and last frontiers of the chunks number
        findFrontiersFromChunk(chunk1List[k]-1, bdrsTop, &firstTitr, &lastTitr);

        if(lastTitr != (FrontierListIteratorType)NULL)
            lastTitr++;

        findFrontiersFromChunk(chunk2List[k]-1, bdrsBottom, &firstBitr, &lastBitr);

        if(lastBitr != (FrontierListIteratorType)NULL)
            lastBitr++;
        
        //parses all the frontiers
        itrT = firstTitr;
        while(itrT != lastTitr)
        {
            itrB = firstBitr;
            while(itrB != lastBitr)
            {
                minDist = DBL_MAX;
                lowLimit = max((*itrT)->getXTime(0), (*itrB)->getXTime(0));
                highLimit = min((*itrT)->getXTime((*itrT)->getNbOfTraces()-1),
                                (*itrB)->getXTime((*itrB)->getNbOfTraces()-1));
                
                //parses all the trace and calculates min distance
                for(i=0; i<(*itrB)->getNbOfTraces(); i++){
                    topTrace = (*itrB)->getTrace(i);
                    for(j=0; j<(*itrT)->getNbOfTraces(); j++){
                        bottomTrace = (*itrT)->getTrace(j);
                        dist = pow(offset - topTrace->getStopTime() +
                                   bottomTrace->getStartTime(),2) +
                               pow(topTrace->getMean(bdrsBottom) -
                                   bottomTrace->getMean(bdrsTop),2);
                        if(dist < minDist){
                            if(topTrace->getMean(bdrsBottom) >= lowLimit  &&
                               topTrace->getMean(bdrsBottom) <= highLimit &&
                               bottomTrace->getMean(bdrsTop) >= lowLimit  &&
                               bottomTrace->getMean(bdrsTop) <= highLimit){
                                minDist = dist;
                                topFrontier = (*itrT);
                                bottomFrontier = (*itrB);
                                shift = j-i;
                                minLowLimit = lowLimit;
                                minHighLimit = highLimit;
                            }
                        }
                    }
                }
                
                
                //test if two consecutive traces are found
                if(minDist < MAX_TOP_BOTTOM_DIST_POW2){
                    //reach first idx of top frontier
                    i=0;
                    while(topFrontier->getXTime(i) <= minLowLimit){i++;}
                    //reach first idx of bottom frontier
                    f1startIdx = i; j=0;
                    while(bottomFrontier->getXTime(j) <= minLowLimit){j++;}
                    //calculate the mean spacing
                    f2startIdx = j;
                    while(i < topFrontier->getNbOfTraces() && 
                          j < bottomFrontier->getNbOfTraces() &&
                          topFrontier->getXTime(i) <= minHighLimit && 
                          bottomFrontier->getXTime(j) <= minHighLimit){
                        i++; j++;
                    }
                    f1stopIdx = i-1; f2stopIdx = j-1;
            
                    couple = createFrontierCouple(topFrontier, bottomFrontier,
                                                  f1startIdx, f1stopIdx,
                                                  f2startIdx, f2stopIdx,
                                                  (int)minLowLimit,
                                                  (int)minHighLimit, true);
                    couple->reliability = DBL_MAX; 
                    couple->absShifting = shift;
                    couple->relShifting = shift - f1startIdx + f2startIdx;
                    linkTheChunks(couple, shift);
                }
                
                
                
                itrB++;
            }
            itrT++;
        }
        
    }
}



/*****************************************************************************
 * findSimilarTopBottomChunks: find IDs of same chunks bewtween top and
 *                             bottom of record
 * 
*****************************************************************************/
void BDRSfrontierParser::findSimilarTopBottomChunks(){
    int firstLineNb, lastLineNb, nbCol;//, nbDoubloon;
    unsigned char *firstLine, *lastLine, lastChunk1, lastChunk2;
    int i;
    
    //init variables to parse cracks image
    nbCol = vaParameters.getCracksNbCol();
    
    firstLineNb = 19;  //magic number. lionel
    lastLineNb = vaParameters.getCracksNbLines() - 20;
    firstLine = &(bdrsAttr.cracksDefinition->data.ptr[firstLineNb*nbCol]);
    lastLine = &(bdrsAttr.cracksDefinition->data.ptr[lastLineNb*nbCol]);
        
    //find couples
    i=0;
    lastChunk1 = 0;
    lastChunk2 = 0;
    nbDoubloon = 0;
    while(i<nbCol){
        while(i<nbCol && ((firstLine[i]==lastChunk1 && lastLine[i]==lastChunk2) 
                          || firstLine[i]==MINPIXELVALUE
                          || lastLine[i]==MINPIXELVALUE
                          || firstLine[i]==MAXPIXELVALUE
                          || lastLine[i]==MAXPIXELVALUE)){i++;}
        if(i<nbCol){
            lastChunk1 = firstLine[i];
            lastChunk2 = lastLine[i];
            chunk1List[nbDoubloon] = lastChunk1;
            chunk2List[nbDoubloon] = lastChunk2;
            //lowLimit[nbDoubloon] = i*vaParameters.getDecimationFactor();
            //if(nbDoubloon>0){
            //    highLimit[nbDoubloon-1] = i*vaParameters.getDecimationFactor();
            //}
            nbDoubloon++;
        }
    }
    //if(nbDoubloon>0){
    //    highLimit[nbDoubloon-1] = nbCol*vaParameters.getDecimationFactor();
    //}
}



/*****************************************************************************
 * findFrontiersFromChunk: find frontiers of a given chunk ID and return them
 *                         as iterators
 * 
*****************************************************************************/
int BDRSfrontierParser::findFrontiersFromChunk(int chunkNb, TraceSide side,
                                                FrontierListIteratorType *Fitr,
                                                FrontierListIteratorType *Litr){
    FrontierListIteratorType itr;
    bool isFirst;
    int nb;
    
    nb = 0;
    isFirst = true;
    itr=frontierList[side].begin();
    while(itr != frontierList[side].end()){
        if((*itr)->getChunkNb() == chunkNb){
            if(isFirst){
                (*Fitr) = itr;
                (*Litr) = itr;
                isFirst = false;
            }
            else{
                (*Litr) = itr;
            }
            nb++;
        }
        itr++;
    }
    
    return nb;
}



/*****************************************************************************
 * linkTheFrontiers: find best matching between zone
 *                   fill out shifting table
 *                   call manuel linkings GUI if needed
 *                   links traces together
*****************************************************************************/
bool BDRSfrontierParser::linkTheFrontiers(){
    FrontierCoupleListIteratorType frontiersItr;
    pFrontierCouple currentFrontier;
    bool soundWillBeProcessed, changesHappened, isFirst;
    FILE *shiftTable, *shiftData;
    char pcFilePath[vaPATHLENGTH+vaNAMELENGTH];
    char key;
    int i, j, testShift;
    int shifting = 0;
    Zone zone1, zone2;
    int nbZoneT, nbZoneB;
    
    shiftingTable = new BDRSshiftingTable(lastZone.zoneNb);

    //try to link frontiers and calculate reliability
    for(frontiersItr = frontiersToLink.begin(); frontiersItr != frontiersToLink.end(); frontiersItr++)
    {
        //best matching
        bestMatching(*frontiersItr);
        // fill shifting table with offsets inside a zone itself
        j = (*frontiersItr)->topFrontier->getNbOfZones();

        for(i=0; i<j; i++)
        {
            shiftingTable->setOffsetIntoZone((*frontiersItr)->topFrontier->getZone(i));
        }
        j = (*frontiersItr)->bottomFrontier->getNbOfZones();

        for(i=0; i<j; i++){
            shiftingTable->setOffsetIntoZone((*frontiersItr)->bottomFrontier->getZone(i));
        }
    }
    
    stable_sort(frontiersToLink.begin(), frontiersToLink.end(), sortAccordingToReliability);

    // fill shifting table with shifts between zone
    shiftingTable->fillShiftingTable(&frontiersToLink);
    
    //Test GUI files. should be modified
    sprintf(pcFilePath, "%s%s%s", vaParameters.projectPath(), bdrsGUIPATH,
                                  bdrsSHIFTINGDATA);
    if((shiftData = fopen(pcFilePath,"r")) == NULL)
    {
        printf("--- saving files needed for GUI\n"); fflush(stdout);
        saveDataForGUI(pcFilePath, shiftingTable);
        if((shiftData = fopen(pcFilePath,"r")) == NULL)
        {
            soundWillBeProcessed = true;
            noGUIneed = true;
        }
        else
            soundWillBeProcessed = false;
    }
    else
    {
        sprintf(pcFilePath, "%s%s%s", vaParameters.projectPath(), bdrsGUIPATH,
                              bdrsSHIFTINGTABLE);
        if((shiftTable = fopen(pcFilePath,"r")) == NULL){
            soundWillBeProcessed = callGUI();
        }
        else
        {
            if(vaParameters.overwriteShiftTable()){
                soundWillBeProcessed = callGUI();
            }
            else
            {
                //Ask for the next step
                printf("--- Overwrite existing shiftingTable ?\n");
                printf("--- Press Y(yes) or N(no).\n"); fflush(stdout);
                key=getchar();
                while(key!='Y' && key!='y' && key!='N' && key!='n'){
                    key=getchar();
                }
                if(key=='Y' || key=='y'){
                    soundWillBeProcessed = callGUI();
                }
                else{
                    soundWillBeProcessed = true;
                }
            }
        }
    }
    
    //check if sound file must be created
    if(soundWillBeProcessed)
    {
        if(!noGUIneed)
        {
            //Load shifting table from GUI folder and modify shiftingTable
            sprintf(pcFilePath, "%s%s%s", vaParameters.projectPath(),
                    bdrsGUIPATH, bdrsSHIFTINGTABLE);
            shiftTable = fopen(pcFilePath,"r");
            shiftingTable->modifyShiftingTable(shiftTable);
            fclose(shiftTable);
        }
        
        //apply the linking
        changesHappened = true;
        while(changesHappened)
        {
            //parses all frontiers couples
            changesHappened = false;

            for(frontiersItr = frontiersToLink.begin(); frontiersItr != frontiersToLink.end(); frontiersItr++)
            {
                currentFrontier = (*frontiersItr);
                nbZoneT = currentFrontier->topFrontier->getNbOfZones();
                nbZoneB = currentFrontier->bottomFrontier->getNbOfZones();
                isFirst = true;

                for(i = 0; i < nbZoneT; i++)
                {
                    for(j = 0; j < nbZoneB; j++)
                    {
                        zone1 = currentFrontier->topFrontier->getZone(i);
                        
                        if(zone1.zoneNb == 71){
                            i++;i--;
                        }
                        
                        zone2 = currentFrontier->bottomFrontier->getZone(j);
                        shiftingTable->resetPathControl(zone2.zoneNb);
                        // fetch shifting from table
                        if(isFirst)
                        {
                            shifting = shiftingTable->shiftingBetweenZones(
                                                                  zone1.zoneNb,
                                                                  zone2.zoneNb);
                            isFirst = false;
                        }
                        else{
                            // check shifting if another path exist
                            testShift = shiftingTable->shiftingBetweenZones(
                                                                  zone1.zoneNb,
                                                                  zone2.zoneNb);
                            if(shifting != testShift){
                                vaLog.Print(vaError, "link between chunks %i and %i is corrupted\n",
                                currentFrontier->topFrontier->getChunkNb(),
                                currentFrontier->bottomFrontier->getChunkNb());
                                vaLog.CloseLogFile();
                                exit(EXIT_FAILURE);
                            }
                        }
                    }
                }
                // test is couple is top bottom record (links already done).
                // for them
                if(!(currentFrontier->isTopBottomFrontier)){
                    if(!changesHappened){
                        changesHappened = linkTheChunks(currentFrontier,
                                                        shifting);
                    }
                    else{
                        linkTheChunks(currentFrontier, shifting);
                    }
                }
            }
        }
        //correct missing sound pieces
        detectAndCorrectMissingSoundPieces();
    }
    
    
    //DEBUG functions
    /*for (i=0; i<5; i++){
        displayConnections(i);     fflush(stdout);
    }*/
    /*for (i=28; i<30; i++){
        displayConnections(i);    fflush(stdout);
    }*/
    /*for (i=0; i<20; i++){
        displayConnections(i);    fflush(stdout);
    }*/
    /*for (i=0; i<20; i++){
        displayConnections(i);    fflush(stdout);
    }*/
    
    //free memory
    delete shiftingTable;
    return soundWillBeProcessed;
}



/*****************************************************************************
 * detectWayOfReading: plain enough
 * 
 * Should check mathematical validity
*****************************************************************************/
void BDRSfrontierParser::detectWayOfReading(){
    int i;
    double startX, stopX;
    BDRStraceIterator   itr;

    startX = 0; stopX = 0;
    for(i=0; i<nbOfChunks; i++){
        for(itr = tracesList[i].begin(); itr != tracesList[i].end(); itr++){
            startX += (*itr)->getMean(bdrsTop);
            stopX  += (*itr)->getMean(bdrsBottom);
        }
    }

    if(startX > stopX){
        vaParameters.setReadFromCenterToBorder(true);
    }
    else{
        vaParameters.setReadFromCenterToBorder(false);
    }
}



/*****************************************************************************
 * callGUI: plain enough
 * 
*****************************************************************************/
bool BDRSfrontierParser::callGUI(){
    char pcCmd[2*(vaPATHLENGTH+vaNAMELENGTH)];
    char key;
    
    //launch GUI
    sprintf(pcCmd, "%s%s%s%s%s", bdrsJAVACALL, vaParameters.exePath(),
                               bdrsGUICALL, vaParameters.projectPath(),
                               bdrsGUIPATH);
    printf("%s\n", pcCmd);
    system(pcCmd);
    //Ask for the next step
    printf("--- Continue with sound processing or Exit ?\n");
    printf("--- Press C(continue) or E(exit).\n");  fflush(stdout);
    key=getchar();
    while(key!='C' && key!='c' && key!='E' && key!='e'){
        key=getchar();
    }
    return (key=='C' || key=='c');
}



/*****************************************************************************
 * saveDataForGUI: save images and data the manual linking GUI needs
 * 
*****************************************************************************/
void BDRSfrontierParser::saveDataForGUI(char *filename,
                                        BDRSshiftingTable *shiftingTable){
    int i, j, k, nbOfTraces, nbTracesToSkip, topStartIdx, bottomStartIdx;
    int minX, maxX, minY, maxY, tmp, chunk1, chunk2;
    int nbZoneT, nbZoneB, nbOfZones;
    Zone zone1, zone2;
    FrontierCoupleListIteratorType frontiersItr;
    pBDRSfrontier topFrontier, bottomFrontier;
    FILE *shiftData;
    char imageName[vaPATHLENGTH+vaNAMELENGTH];
    char imagePath[vaPATHLENGTH+vaNAMELENGTH];
    char nbManualLinks[6] = {' ',' ',' ',' ',' ',0};
    bool isTopBottom, aPathExists;
    
    i=0;
    frontiersItr = frontiersToLink.begin();
    while(frontiersItr != frontiersToLink.end() &&
          (*frontiersItr)->reliability > vaParameters.getReliabilityLimit()){
        i++;
        frontiersItr++;
    }
    
    if(frontiersItr != frontiersToLink.end()){
        shiftData = fopen(filename,"w");
        //print the number of frontiers to be written
        fprintf(shiftData, "%s\n\n", nbManualLinks);
        k=0;
        //print the very frontiers
        while(frontiersItr != frontiersToLink.end()){
            topFrontier = (*frontiersItr)->topFrontier;
            bottomFrontier = (*frontiersItr)->bottomFrontier;
            chunk1 = topFrontier->getChunkNb();
            chunk2 = bottomFrontier->getChunkNb();
            nbZoneT = topFrontier->getNbOfZones();
            nbZoneB = bottomFrontier->getNbOfZones();
            aPathExists = true;
            for(i=0; i<nbZoneT; i++){
                for(j=0; j<nbZoneB; j++){
                    zone1 = topFrontier->getZone(i);
                    zone2 = bottomFrontier->getZone(j);
                    shiftingTable->resetPathControl(zone2.zoneNb);
                    if(!(shiftingTable->pathExists(zone1.zoneNb,
                                                   zone2.zoneNb))){
                        aPathExists = false;
                    }
                }
            }
            
            if(!aPathExists){
            
            isTopBottom = (*frontiersItr)->isTopBottomFrontier;
            fprintf(shiftData, "%i\n", (*frontiersItr)->absShifting);
            fprintf(shiftData, "%i\n", (*frontiersItr)->relShifting);
            fprintf(shiftData, "%f\n", (*frontiersItr)->reliability);
            fprintf(shiftData, "%i\n", chunk1);
            fprintf(shiftData, "%i\n", chunk2);
            if((*frontiersItr)->isTopBottomFrontier){
                fprintf(shiftData, "1\n");
            }
            else{
                fprintf(shiftData, "0\n");
            }
            nbOfZones = topFrontier->getNbOfZones();
            fprintf(shiftData, "%i\n", nbOfZones);
            for(j=0; j<nbOfZones; j++){
                fprintf(shiftData, "%i\n", topFrontier->getZone(j).zoneNb);  //BAPST: added .zoneNb
            }
            nbOfZones = bottomFrontier->getNbOfZones();
            fprintf(shiftData, "%i\n", nbOfZones);
            for(j=0; j<nbOfZones; j++){
                fprintf(shiftData, "%i\n", bottomFrontier->getZone(j).zoneNb);   //BAPST: added .zoneNb
            }
            sprintf(imageName, "image%i_%i_%i.raw", k, chunk1 + 1, chunk2 + 1);
            fprintf(shiftData, "%s\n", imageName);
            sprintf(imagePath, "%s%s%s", 
                               vaParameters.projectPath(), bdrsGUIPATH, 
                               imageName);
            nbOfTraces = (*frontiersItr)->topStopIdx -
                         (*frontiersItr)->topStartIdx +1;
            if(nbOfTraces > vaParameters.getMaxNbLinksToDisplay()){
                nbTracesToSkip = (int)((nbOfTraces -
                                        vaParameters.getMaxNbLinksToDisplay()) /
                                        2);
                topStartIdx = (*frontiersItr)->topStartIdx +
                               nbTracesToSkip;
                bottomStartIdx = (*frontiersItr)->bottomStartIdx +
                                  nbTracesToSkip;
                nbOfTraces = vaParameters.getMaxNbLinksToDisplay();
            }
            else{
                topStartIdx = (*frontiersItr)->topStartIdx;
                bottomStartIdx = (*frontiersItr)->bottomStartIdx;
            }
            fprintf(shiftData, "%i\n", nbOfTraces);
            for(j=0; j<nbOfTraces; j++){
                fprintf(shiftData, "%i\n",topFrontier->getXTime(j+topStartIdx));
            }
            minY = INT_MAX;
            for(j=0; j<nbOfTraces; j++){
                tmp = topFrontier->getYTime(j+topStartIdx);
                if(!isTopBottom){
                    fprintf(shiftData, "%i\n", tmp);
                    if(tmp < minY){
                        minY = tmp;
                    }
                }
                else{
                    minY = vaParameters.getVerticalMarginForGUI();
                    fprintf(shiftData, "%i\n", minY);
                }
            }
            for(j=0; j<nbOfTraces; j++){
                fprintf(shiftData, "%i\n", bottomFrontier->getXTime(j +
                                                               bottomStartIdx));
            }
            maxY = 0;
            for(j=0; j<nbOfTraces; j++){
                tmp = bottomFrontier->getYTime(j+bottomStartIdx);
                if(!isTopBottom){
                    fprintf(shiftData, "%i\n", tmp);
                    if(tmp > maxY){
                        maxY = tmp;
                    }
                }
                else{
                    maxY = vaParameters.getVerticalMarginForGUI() +
                           bdrsSPACE_FOR_TOPBOTTOM;
                    fprintf(shiftData, "%i\n", maxY);
                }
            }
            minX = min(topFrontier->getXTime(topStartIdx),
                       bottomFrontier->getXTime(bottomStartIdx));
            maxX = max(topFrontier->getXTime(topStartIdx+nbOfTraces-1),
                       bottomFrontier->getXTime(bottomStartIdx+nbOfTraces-1));
            
            saveImageForGUI(&minX, maxX, &minY, maxY, imagePath, isTopBottom);
            fprintf(shiftData, "%i\n%i\n", minX, minY);
            fprintf(shiftData, "\n");
            k++;
        }
        frontiersItr++;
        }
        fseek(shiftData, 0, SEEK_SET);
        
        //magic numbers
        nbManualLinks[0] = (k/10000);
        nbManualLinks[1] = (k/1000) - nbManualLinks[0]*10;
        nbManualLinks[2] = (k/100)  - nbManualLinks[0]*100
                                    - nbManualLinks[1]*10;
        nbManualLinks[3] = (k/10)   - nbManualLinks[0]*1000
                                    - nbManualLinks[1]*100
                                    - nbManualLinks[2]*10;
        nbManualLinks[4] = (k%10);
        for(i=0; i<5; i++){
            nbManualLinks[i] += 48;
        }       
        
        nbManualLinks[5] = '\n';
        fwrite(nbManualLinks, 1, 6, shiftData);
        fclose(shiftData);
        if(k==0){
            remove(filename);
        }
    }
}
    
    
    
/*****************************************************************************
 * saveDataForGUI: save images the manual linking GUI needs
 * 
*****************************************************************************/
void BDRSfrontierParser::saveImageForGUI(int *minX, int maxX,
                                         int *minY, int maxY,
                                         char *imageName, bool isTopBottom){
    int i, j, firstRing, lastRing, nb, ring;
    int *lineLength, *lim, *skip;
    FILE **file, *output;
    char pFileName[vaPATHLENGTH+vaNAMELENGTH];
    vaRingDataHeader header;
    char *buffer, zero;
    
    //add a margin around the the raster
    *minX -= vaParameters.getHorizontalMarginForGUI();
    maxX += vaParameters.getHorizontalMarginForGUI();
    *minY -= vaParameters.getVerticalMarginForGUI();
    maxY += vaParameters.getVerticalMarginForGUI();
    
    //correct out of bounds values
    if(*minX < 0){*minX = 0;}
    if(*minY < 0){*minY = 0;}
    
    //find first and last rings
    i=0;
    while(i<nbOfRings && (*minX) >= (int)vaParameters.getRingLeftBorder(i)){
        i++;
    }
    firstRing = i-1;
    while(i<nbOfRings && maxX > (int)vaParameters.getRingLeftBorder(i)){
        i++;
    }
    lastRing = i-1;
    
    //correct out of bounds values
    if(i==nbOfRings){
        maxX = vaParameters.getRingLeftBorder(lastRing) +
               vaParameters.getPxlPerLine() - 1;
    }
    if(maxY >= vaParameters.getLinesPerRing()){
        maxY = vaParameters.getLinesPerRing() - 1;
    }
    
    nb = lastRing - firstRing + 1;
    lineLength = new int[nb];
    lim = new int[nb];
    skip = new int[nb];
    buffer = new char[vaParameters.getPxlPerLine()];
    
    //Open the source files
    file = new FILE*[nb];
    for(i=firstRing; i<=lastRing; i++){
        sprintf(pFileName, "%s%s%s%i.raw", vaParameters.projectPath(),
                                            vaRINGDATAPATH,vaRINGFILENAME,i);
        if ((file[i-firstRing]=fopen(pFileName,"rb"))==NULL){
            printf("!!! ERROR opening file: %s\n",pFileName);fflush(stdout);
            vaLog.Print(vaError, "opening file: %s\n",pFileName);
            vaLog.CloseLogFile();
            exit(EXIT_FAILURE);
        }
    }
    output = fopen(imageName,"wb");
    
    lim[0] = *minX;
    ring = firstRing+1;
    while(ring <= lastRing){
        lim[ring-firstRing] = (int)((vaParameters.getRingLeftBorder(ring) +
                                      vaParameters.getRingLeftBorder(ring-1) +
                                      vaParameters.getPxlPerLine()) * 0.5);
        ring++;
    }
    
    i=nb-1;
    while(lim[i] > maxX){i--; lastRing--; nb--;}
    
    ring = lastRing;
    lineLength[ring-firstRing] = maxX - lim[ring-firstRing];
    ring--;
    while(ring >= firstRing){
        lineLength[ring-firstRing] = lim[ring-firstRing+1] -
                                     lim[ring-firstRing];
        ring--;
    }
    for(ring=firstRing; ring<=lastRing; ring++){
        lim[ring-firstRing] -= vaParameters.getRingLeftBorder(ring);
        skip[ring-firstRing] = vaParameters.getPxlPerLine() -
                               lineLength[ring-firstRing];
    }
    
    //test if frontier is at the begginning-end of ring
    if(isTopBottom){
        header.uiLinesPerRing = vaParameters.getVerticalMarginForGUI() * 2 +
                                bdrsSPACE_FOR_TOPBOTTOM;
        (*minY) = vaParameters.getLinesPerRing() -
                  vaParameters.getVerticalMarginForGUI();
        maxY = vaParameters.getVerticalMarginForGUI();
    }
    else{
        header.uiLinesPerRing = maxY - (*minY);
    }
    
    //write header
    header.usPxlPerLine = maxX - (*minX);
    header.ucBitsPerPxl = 8;
    fwrite(&header, 1, sizeof(vaRingDataHeader), output);
    
    //reach start point of all ring files
    for(i=0; i<nb; i++){
        fseek (file[i], sizeof(vaRingDataHeader) + lim[i] + 
               (*minY)*vaParameters.getPxlPerLine(), SEEK_SET);
    }
    
    //test again if frontier is at the begginning-end of ring
    if(isTopBottom){
        zero = 0;
        for(j=*minY; j<vaParameters.getLinesPerRing(); j++){
            for(i=0; i<nb; i++){
                fread(buffer, lineLength[i], 1, file[i]);
                fwrite(buffer, lineLength[i], 1, output);
                fread(buffer, skip[i], 1, file[i]);
            }
        }
        for(j=0; j<bdrsSPACE_FOR_TOPBOTTOM * header.usPxlPerLine; j++){
                fwrite(&zero, 1, 1, output);
        }
        for(i=0; i<nb; i++){
            fseek (file[i], sizeof(vaRingDataHeader) + lim[i], SEEK_SET);
        }
        for(j=0; j<maxY; j++){
            for(i=0; i<nb; i++){
                fread(buffer, lineLength[i], 1, file[i]);
                fwrite(buffer, lineLength[i], 1, output);
                fread(buffer, skip[i], 1, file[i]);
            }
        }
        *minY = 0;
    }
    
    //normal case
    else{
        for(j=*minY; j<maxY; j++){
            for(i=0; i<nb; i++){
                fread(buffer, lineLength[i], 1, file[i]);
                fwrite(buffer, lineLength[i], 1, output);
                fread(buffer, skip[i], 1, file[i]);
            }
        }
    }
    
    //free memory
    fclose(output);
    for(i=0; i<nb; i++){fclose(file[i]);}
    delete[] buffer;
    delete[] file;
    delete[] lim;
    delete[] skip;
    delete[] lineLength;
}



/*****************************************************************************
 * bestMatching: test many shifting between two frontiers and return the
 *               best one
 * 
*****************************************************************************/
int BDRSfrontierParser::bestMatching(pFrontierCouple couple) {

    // Known top-bottom shift has not to be calculated
    if (couple->isTopBottomFrontier)
        return (couple->relShifting);

    // variable that contains reliability
    double goodness = 0.0;
    // maximal shift defined in project.ini
    int maxShifting = vaParameters.getMaxShiftingBetweenChunks();
    // number of traces in frontier couple
    int nbTraces = couple->topStopIdx - couple->topStartIdx + 1;
    // prepare table for the match calculations
    int tableLength = 2 * maxShifting + 1;
    Matching *match = new Matching[tableLength];

    // Define which chunk is bigger. The smaller will be shifted
    TraceSide topOrBottom = defineFrontierToShift(couple, maxShifting);

    // initialize the scores to a minimal value
    for (int i = 0; i < tableLength; i++)
        match[i].score = -DBL_MAX;

    // shift the defined frontier and calcualte the score for each shift
    if (topOrBottom == bdrsTop) {
        shiftTopFrontier(couple, match, nbTraces, maxShifting);
    } else {
        shiftBottomFrontier(couple, match, nbTraces, maxShifting);
    }

    // sort the table accorting to the score value
    stable_sort(match, match + tableLength, sortAccordingToScore);

    // 2nd score must be calculated and the number of traces larger than 2
    if (match[1].score > 0.0 && nbTraces >= bdrsMIN_TRACES_FOR_SCORE) {
        goodness = match[0].score / match[1].score
                * (match[0].score - match[1].score);
        // weight the result with a function
        goodness = sqrt(0.5 * (nbTraces - 2)) * goodness;

    } else {
        goodness = 0.0;
    }

    // storing calculated reliability and shift to the couple
    couple->reliability = goodness;
    couple->relShifting = match[0].shifting;
    couple->absShifting = (couple->relShifting - couple->topStartIdx
            + couple->bottomStartIdx);

    // no further need for match
    delete[] match;

    // return the shift of the calculated match
    return (couple->relShifting);
}

/*****************************************************************************
 * shiftBottomFrontier:     calculate the scores for a frontier couple
 *                          that contains a bigger TOP than BOTTOM chunk.
 *                          Include additional traces (not in frontier)
 *                          from the TOP chunk.
 *                          Store score and shift results into match table.
 *                          Do shifts from -maxShift until +maxShift
 *****************************************************************************/
void BDRSfrontierParser::shiftBottomFrontier(pFrontierCouple couple,
        Matching *match, int nbTraces, int maxShift) {

    int index = 0; // position in the match table
    int negExtra = 0; // Considered additional traces for negative shift
    int posExtra = 0; // Considered additional traces for positive shift
    int topStartIdx = 0; // Start position on top chunk
    int topStopIdx = 0; // Stop position on top chunk
    int bottomStartIdx = 0; // Start position on bottom chunk
    int consideredTraces = 0; // number of traces including the additional

    // Determine maximal additional traces for positive shifts (from 0 to startIdx - 1)
    int maxPosExtra = couple->topStartIdx;
    // Determine maximal additional traces (from stopIdx to nbOfTraces - 1)
    int maxNegExtra = (couple->topFrontier->getNbOfTraces() - 1)
            - couple->topStopIdx;

    // frontiers below 3 traces are forced to match manually any
    if (nbTraces < bdrsMIN_TRACES_FOR_SCORE) {
        match[index].score = -1.0;
        match[index].shifting = 0;
        return;
    }

    // ------------------
    // Negative shifts
    // ------------------
    // Calculate  score until less than 3 traces considered or the shift is maximal
    for (int negShift = 1;
            (nbTraces - negShift + maxNegExtra >= bdrsMIN_TRACES_FOR_SCORE)
                    && (negShift <= maxShift); negShift++) {

        // Determine number of considered extra traces
        if (negShift < maxNegExtra)
            negExtra = negShift;
        else
            negExtra = maxNegExtra;

        // Calculate start and end position for score calculation
        topStartIdx = couple->topStartIdx + negShift;
        topStopIdx = couple->topStopIdx + negExtra;
        bottomStartIdx = couple->bottomStartIdx;
        match[index].score = 0;

        // Sum the results of the resemblance calculation
        for (int topIdx = topStartIdx; topIdx <= topStopIdx; topIdx++) {
            match[index].score += calculateScore(
                    couple->topFrontier->getStdDev(topIdx),
                    couple->bottomFrontier->getStdDev(bottomStartIdx));
            bottomStartIdx++;
        }
        // store the current shift value
        match[index].shifting = -negShift;

        // determine the number of considered traces for the sum
        consideredTraces = topStopIdx - topStartIdx + 1;
        // normalize the calculated sum
        match[index].score = match[index].score / consideredTraces;

        index++;
    }

    // ------------------
    // Positive shifts
    // ------------------
    // Calculate  score until less than 3 traces considered or the shift is maximal
    for (int posShift = 0;
            (nbTraces - posShift + maxPosExtra >= bdrsMIN_TRACES_FOR_SCORE)
                    && (posShift <= maxShift); posShift++) {

        // Determine number of considered extra traces
        if (posShift < maxPosExtra)
            posExtra = posShift;
        else
            posExtra = maxPosExtra;

        // Calculate start and end position for score calculation
        topStartIdx = couple->topStartIdx - posExtra;
        topStopIdx = couple->topStopIdx - posShift;
        bottomStartIdx = couple->bottomStartIdx + (posShift - posExtra);
        match[index].score = 0;

        // Sum the results of the resemblance calculation
        for (int topIdx = topStartIdx; topIdx <= topStopIdx; topIdx++) {
            match[index].score += calculateScore(
                    couple->topFrontier->getStdDev(topIdx),
                    couple->bottomFrontier->getStdDev(bottomStartIdx));
            bottomStartIdx++;
        }
        // store the current shift value
        match[index].shifting = posShift;

        // determine the number of considered traces for the sum
        consideredTraces = topStopIdx - topStartIdx + 1;
        // normalize the calculated sum
        match[index].score = match[index].score / consideredTraces;

        index++;
    }

    return;
}

/*****************************************************************************
 * shiftTopFrontier:        calculate the scores for a frontier couple
 *                          that contains a bigger BOTTOM than TOP chunk.
 *                          Include additional traces (not in frontier)
 *                          from the BOTTOM chunk.
 *                          Store score and shift results into match table.
 *                          Do shifts from -maxShift until +maxShift
 *****************************************************************************/
void BDRSfrontierParser::shiftTopFrontier(pFrontierCouple couple,
        Matching *match, int nbTraces, int maxShift) {

    int index = 0; // position in the match table
    int negExtra = 0; // Considered additional traces for negative shift
    int posExtra = 0; // Considered additional traces for positive shift
    int bottomStartIdx = 0; // Start position on top chunk
    int bottomStopIdx = 0; // Stop position on top chunk
    int topStartIdx = 0; // Start position on bottom chunk
    int consideredTraces = 0; // number of traces including the additional

    // Determine maximal additional traces for positive shifts (from 0 to startIdx - 1)
    int maxPosExtra = (couple->bottomFrontier->getNbOfTraces() - 1)
            - couple->bottomStopIdx;
    // Determine maximal additional traces (from stopIdx to nbOfTraces - 1)
    int maxNegExtra = couple->bottomStartIdx;

    // frontiers below 3 traces are forced to match manually any
    if (nbTraces < bdrsMIN_TRACES_FOR_SCORE) {
        match[index].score = -1.0;
        match[index].shifting = 0;
        return;
    }

    // ------------------
    // Negative shifts
    // ------------------
    // Calculate  score until less than 3 traces considered or the shift is maximal
    for (int negShift = 1;
            (nbTraces - negShift + maxNegExtra >= bdrsMIN_TRACES_FOR_SCORE)
                    && (negShift <= maxShift); negShift++) {

        // Determine number of considered extra traces
        if (negShift < maxNegExtra)
            negExtra = negShift;
        else
            negExtra = maxNegExtra;

        // Calculate start and end position for score calculation
        bottomStartIdx = couple->bottomStartIdx - negExtra;
        bottomStopIdx = couple->bottomStopIdx - negShift;
        topStartIdx = couple->topStartIdx + (negShift - negExtra);
        match[index].score = 0;

        // Sum the results of the resemblance calculation
        for (int bottomIdx = bottomStartIdx; bottomIdx <= bottomStopIdx;
                bottomIdx++) {
            match[index].score += calculateScore(
                    couple->topFrontier->getStdDev(topStartIdx),
                    couple->bottomFrontier->getStdDev(bottomIdx));
            topStartIdx++;
        }
        // store the current shift value
        match[index].shifting = -negShift;

        // determine the number of considered traces for the sum
        consideredTraces = bottomStopIdx - bottomStartIdx + 1;
        // normalize the calculated sum
        match[index].score = match[index].score / consideredTraces;

        index++;
    }

    //positive shift
    for (int posShift = 0;
            (nbTraces - posShift + maxPosExtra >= bdrsMIN_TRACES_FOR_SCORE)
                    && (posShift <= maxShift); posShift++) {

        // Determine number of considered extra traces
        if (posShift < maxPosExtra)
            posExtra = posShift;
        else
            posExtra = maxPosExtra;

        // Calculate start and end position for score calculation
        bottomStartIdx = couple->bottomStartIdx + posShift;
        bottomStopIdx = couple->bottomStopIdx + posExtra;
        topStartIdx = couple->topStartIdx;
        match[index].score = 0;

        // Sum the results of the resemblance calculation
        for (int bottomIdx = bottomStartIdx; bottomIdx <= bottomStopIdx;
                bottomIdx++) {
            match[index].score += calculateScore(
                    couple->topFrontier->getStdDev(topStartIdx),
                    couple->bottomFrontier->getStdDev(bottomIdx));
            topStartIdx++;
        }
        // store the current shift value
        match[index].shifting = posShift;

        // determine the number of considered traces for the sum
        consideredTraces = bottomStopIdx - bottomStartIdx + 1;
        // normalize the calculated sum
        match[index].score = match[index].score / consideredTraces;

        index++;
    }

    return;
}

/*****************************************************************************
 * defineFrontierToShift:       Defines if the top or bottom chunk has less
 *                              available additional traces for the score
 *                              calculation and has therefore to be shifted
 *****************************************************************************/
TraceSide BDRSfrontierParser::defineFrontierToShift(pFrontierCouple couple,
        int maxShift) {

    // Determine the available extra traces on both sides
    int topExtraLeft = couple->topStartIdx;
    int topExtraRight = (couple->topFrontier->getNbOfTraces() - 1)
            - couple->topStopIdx;
    int bottomExtraLeft = couple->bottomStartIdx;
    int bottomExtraRight = (couple->bottomFrontier->getNbOfTraces() - 1)
            - couple->bottomStopIdx;

    // Set to max if more extra traces than maxShift
    if (topExtraLeft > maxShift)
        topExtraLeft = maxShift;
    if (topExtraRight > maxShift)
        topExtraRight = maxShift;
    if (bottomExtraLeft > maxShift)
        bottomExtraLeft = maxShift;
    if (bottomExtraRight > maxShift)
        bottomExtraRight = maxShift;

    // return the chunk having less extra traces (this one will be shifted)
    if ((topExtraLeft + topExtraRight) > (bottomExtraLeft + bottomExtraRight))
        return bdrsBottom;
    else
        return bdrsTop;
}




/*****************************************************************************
 * sortAccordingToScore: condition used in STD stable_sort() method
 *                       to sort the matchings from the most promising
*****************************************************************************/
bool sortAccordingToScore(Matching obj1, Matching obj2){
    return (obj1.score > obj2.score);
}



/*****************************************************************************
 * calculateScore: calculate a score according to two variances
 * 
*****************************************************************************/
double BDRSfrontierParser::calculateScore(double sigma1, double sigma2){

    double sigmaRatio;
    
    if(sigma1<0.0001 || sigma2<0.0001){
        sigmaRatio = 0;
    }
    else{
        if(sigma1<sigma2)
            sigmaRatio = sigma1/sigma2;
        else
            sigmaRatio = sigma2/sigma1;
        
    }

    return (sigmaRatio)*(sigma1+sigma2)*0.5;
}



/*****************************************************************************
 * linkTheChunks: at last, link traces together. create a chained list
 *                of all pieces of sound
 * 
*****************************************************************************/
bool BDRSfrontierParser::linkTheChunks(pFrontierCouple couple, int shift){
    
    int topIdx, bottomIdx, topStartIdx, bottomStartIdx;
    pBDRSfrontier topFrontier, bottomFrontier;
    //pBDRScompleteTrace lastCompleteTopTrace, lastCompleteBottomTrace;
    pBDRStrace topTrace, bottomTrace;
    bool changesHappened = false;
    bool isTopBottom;
    
    topFrontier = couple->topFrontier;
    bottomFrontier = couple->bottomFrontier;
    isTopBottom = couple->isTopBottomFrontier;
    
    if(topFrontier->isLinkable(couple) || bottomFrontier->isLinkable(couple)){
        //init shifting according to 
        topIdx = (int)((couple->topStartIdx + couple->topStopIdx)*0.5);
        bottomIdx = (int)((couple->bottomStartIdx + couple->bottomStopIdx)*0.5);
        while(topIdx+shift < bottomIdx){topIdx++;}
        topStartIdx = topIdx;
        bottomIdx = topIdx+shift;
        bottomStartIdx = bottomIdx;

        //start linking inward
        while(topIdx < topFrontier->getNbOfTraces() &&
              bottomIdx < bottomFrontier->getNbOfTraces() &&
              (isTopBottom || thereIsNoOtherChunkBetween(bottomFrontier,
                                                         topFrontier,
                                                         bottomIdx,
                                                         topIdx)) &&
              !topFrontier->isAlreadyLinked(topIdx) &&
              !bottomFrontier->isAlreadyLinked(bottomIdx)){              
        
            changesHappened = true;
            topTrace = topFrontier->getTrace(topIdx);
            bottomTrace = bottomFrontier->getTrace(bottomIdx);
            createNewCompleteTrace(topTrace, bottomTrace);
            //lastCompleteTopTrace = topTrace->getCompleteTraceAddress();
            //lastCompleteBottomTrace = bottomTrace->getCompleteTraceAddress();
            topFrontier->setAsLinked(topIdx);
            bottomFrontier->setAsLinked(bottomIdx);
            topIdx++; bottomIdx++;
        }
        
        topIdx = topStartIdx - 1;
        bottomIdx = bottomStartIdx - 1;
        //continue linking outward
        while(topIdx >= 0 && bottomIdx >= 0 &&
              (isTopBottom || thereIsNoOtherChunkBetween(bottomFrontier,
                                                         topFrontier,
                                                         bottomIdx,
                                                         topIdx)) &&  
              !topFrontier->isAlreadyLinked(topIdx) &&
              !bottomFrontier->isAlreadyLinked(bottomIdx)){              
        
            changesHappened = true;
            topTrace = topFrontier->getTrace(topIdx);
            bottomTrace = bottomFrontier->getTrace(bottomIdx);
            createNewCompleteTrace(topTrace, bottomTrace);
            //lastCompleteTopTrace = topTrace->getCompleteTraceAddress();
            //lastCompleteBottomTrace = bottomTrace->getCompleteTraceAddress();
            topFrontier->setAsLinked(topIdx);
            bottomFrontier->setAsLinked(bottomIdx);
            topIdx--; bottomIdx--;
        }
        
        topFrontier->setLinkAsOver(couple);
        bottomFrontier->setLinkAsOver(couple);
    }
    
    return changesHappened;
}



/*****************************************************************************
 * createNewCompleteTrace: at last, link two traces together.
 * 
*****************************************************************************/
void BDRSfrontierParser::createNewCompleteTrace(pBDRStrace topTrace,
                                                pBDRStrace bottomTrace){
    pBDRScompleteTrace temp1, temp2;
    
    if(topTrace->getCompleteTraceAddress() == NULL){
        temp1 = new BDRScompleteTrace();
        completeTracesList.push_back(temp1);
        nbOfCompleteTrace++;
    }
    else{
        temp1 = topTrace->getCompleteTraceAddress();
    }
    if(bottomTrace->getCompleteTraceAddress() == NULL){
        temp2 = new BDRScompleteTrace();
        completeTracesList.push_back(temp2);
        nbOfCompleteTrace++;
    }
    else{
        temp2 = bottomTrace->getCompleteTraceAddress();
    }    
    temp1->setTrace(topTrace);
    temp2->setTrace(bottomTrace);
    
    topTrace->setCompleteTraceAddress(temp1);
    bottomTrace->setCompleteTraceAddress(temp2);
    temp1->setNextTrace(temp2);
    temp2->setPrevTrace(temp1);
}



/*****************************************************************************
 * detectAndCorrectMissingSoundPieces: detect traces that are still unlinked
 * 
*****************************************************************************/
void BDRSfrontierParser::detectAndCorrectMissingSoundPieces(){
    FrontierListIteratorType itr;
    bool changesHappend;
    int i, limit, count, nb;
    RemainingLinksList topList, bottomList;
    RemainingLinksListIterator remainItr;
    RemainingLinks *temp;
    //FILE  *lio;
    
    //load missing sound pieces 
    changesHappend = true;
    while(changesHappend){
        count = 0;
        changesHappend = false;
        //lio = fopen("c:\\lio.txt","w");
        for(itr = frontierList[bdrsTop].begin();
            itr != frontierList[bdrsTop].end();
            itr++){
            //load top frontiers pieces 
            limit = (*itr)->getNbOfTraces();
            for(i=0; i < limit; i++){
                if(!(*itr)->isAlreadyLinked(i)){
                    temp = new RemainingLinks();
                    nb = 1;
                    temp->setStartIdx(i);
                    temp->setFrontier(*itr);
                    temp->setTracesPtr((*itr)->getTraceAddress(i));
                    while(i<limit-1 && !(*itr)->isAlreadyLinked(i+1)){
                        i++;
                        nb++;
                    }
                    temp->setNb(nb);
                    topList.push_back(temp);
                    //fprintf(lio, "top: %d  %d  %d\n",(int)temp->getNb(),
                    //(int)temp->getTrace(0)->getRingNb(),
                    //(int)temp->getTrace(0)->getStartTime());
                    count += nb;
                }
            }
        }
        for(itr = frontierList[bdrsBottom].begin(); itr != frontierList[bdrsBottom].end(); itr++){
            //load bottom frontiers pieces 
            limit = (*itr)->getNbOfTraces();
            for(i=0; i < limit; i++){
                if(!(*itr)->isAlreadyLinked(i)){
                    temp = new RemainingLinks;
                    nb = 1;
                    temp->setStartIdx(i);
                    temp->setFrontier(*itr);
                    temp->setTracesPtr((*itr)->getTraceAddress(i));
                    while(i<limit-1 && !(*itr)->isAlreadyLinked(i+1)){
                        i++;
                        nb++;
                    }
                    temp->setNb(nb);
                    bottomList.push_back(temp);
                    //fprintf(lio, "bottom: %d  %d %d\n",(int)temp->getNb(),
                    //(int)temp->getTrace(0)->getRingNb(),
                    //(int)temp->getTrace(0)->getStopTime());
                    count += nb;
                }
            }
        }
        //fclose(lio);
        
        printf("--- %i complete traces are still not linked\n", count);
        findMinDistancesBetweenMissingSoundPieces(&topList, &bottomList);
        changesHappend = correctMissingSoundPieces(&topList, &bottomList);
        
        //free lists
        for(remainItr=topList.begin();
            remainItr!=topList.end();
            remainItr++){
            delete (*remainItr);
        }
        topList.clear();
        for(remainItr=bottomList.begin();
            remainItr!=bottomList.end();
            remainItr++){
            delete (*remainItr);
        }
        bottomList.clear();
    }
}



/*****************************************************************************
 * findMinDistancesBetweenMissingSoundPieces: find mutual distances between
 *                                            unlinked traces
 * 
*****************************************************************************/
void BDRSfrontierParser::findMinDistancesBetweenMissingSoundPieces(
                                                RemainingLinksList *topList,
                                                RemainingLinksList *bottomList){
    RemainingLinksListIterator itrB, itrT;
    double distY, distX, dist, minDist, offset;
    int i, j;
    
    offset = (double)vaParameters.getLinesPerRing();
    for(itrB=bottomList->begin(); itrB!=bottomList->end(); itrB++){
        for(itrT=topList->begin(); itrT!=topList->end(); itrT++){
            minDist = DBL_MAX;
            for(i=0; i<(*itrB)->getNb(); i++){
                for(j=0; j<(*itrT)->getNb(); j++){
                    distY = (*itrT)->getTrace(j)->getStartTime() -
                            (*itrB)->getTrace(i)->getStopTime();
                    if(distY <= 0){
                        distY += offset;
                    }
                    distX = (*itrT)->getTrace(j)->getMean(bdrsTop) -
                            (*itrB)->getTrace(i)->getMean(bdrsBottom);
                    dist = pow(distX, 2) + pow(distY, 2);
                    if(dist < minDist){
                        minDist = dist;
                        if(minDist < (*itrT)->getMinDist()){
                            (*itrT)->setMinDist(minDist);
                            (*itrT)->setClosestRemainingLink(*itrB);
                        }
                        if(minDist < (*itrB)->getMinDist()){
                            (*itrB)->setMinDist(minDist);
                            (*itrB)->setClosestRemainingLink(*itrT);
                        }
                    }
                }
            }
        }
    }
    
}



/*****************************************************************************
 * correctMissingSoundPieces: link traces that are still unlinked
 * 
*****************************************************************************/
bool BDRSfrontierParser::correctMissingSoundPieces(RemainingLinksList *topList,
                                                RemainingLinksList *bottomList){
    RemainingLinksListIterator itrB, itrT;
    RemainingLinks *topLink;
    //pBDRStrace lNb, rNb;
    //pBDRScompleteTrace leftNb, rightNb;
    bool isTopBottom, anyChanges;
    int zone1, zone2, shift, startIdx1, startIdx2;//, nb, nb2;
    int i, j;
    
    
    anyChanges = false;
    //for all bottom frontier pieces
    for(itrB=bottomList->begin(); itrB!=bottomList->end(); itrB++){
        //nb = (*itrB)->getNb();
        topLink = (*itrB)->getClosestRemainingLink();
        if(topLink->getClosestRemainingLink() == (*itrB)){
            //nb2 = topLink->getNb();
            zone1 = (*itrB)->getTrace(0)->getZone();
            zone2 = topLink->getTrace(0)->getZone();
            //if (zone1==INT_MAX || zone2==INT_MAX) continue;  // BAPST
            shiftingTable->resetPathControl(zone2);
            if(shiftingTable->pathExists(zone1, zone2)){
                shiftingTable->resetPathControl(zone2);
                /*if(zone2==93){
                    i++;i--;
                }*/
                shift = shiftingTable->shiftingBetweenZones(zone1, zone2);
                isTopBottom = true;
                for(i=0; i<(*itrB)->getNb(); i++){
                    for(j=0; j<topLink->getNb(); j++){
                        if((*itrB)->getTrace(i)->getStopTime() <
                           topLink->getTrace(j)->getStartTime()){
                            isTopBottom = false;
                        }
                    }
                }
                if(isTopBottom){   
                    shift = shiftingTable->correctShift(zone1, zone2, shift);
                } 
                
                startIdx1 = (*itrB)->getStartIdx();
                startIdx2 = topLink->getStartIdx();
                for(i=0; i<(*itrB)->getNb(); i++){
                    j = i+startIdx1-startIdx2+shift;
                    if(j>=0 && j<topLink->getNb()){
                        createNewCompleteTrace((*itrB)->getTrace(i),
                                               topLink->getTrace(j));
                        (*itrB)->getFrontier()->setAsLinked(i+startIdx1);
                        topLink->getFrontier()->setAsLinked(j+startIdx2);
                        anyChanges = true;
                    }
                }                
            }
        }
    }
    return anyChanges;
}



/*****************************************************************************
 * initSoundProcessing: pasrse complete traces, detect al the songs, reorder
 *                      them and link them.
 *                      prepare the chained list for the sound processing
 * 
 * **************************************************************************/
bool BDRSfrontierParser::initSoundProcessing(vaSoundTable *pSoundData,
                                             bool otherWayAlreadyTested){
    int                     i, nbOfFirstTraces;
    int                     nbOfTraces[bdrsMAX_SONGS_NUMBER];
    int                     nbOfSamples[bdrsMAX_SONGS_NUMBER];
    pBDRScompleteTrace      firstTraces[bdrsMAX_SONGS_NUMBER];
    pBDRScompleteTrace      lastTraces[bdrsMAX_SONGS_NUMBER];
    PieceOfSong*            pieceOfSong[bdrsMAX_SONGS_NUMBER];

    printf("----- Looking for first pieces of sound (%i found)\n",
           nbOfCompleteTrace); fflush(stdout);    
    
    lookForFirstAndLastTraces(firstTraces, lastTraces, nbOfTraces,
                              nbOfSamples, &nbOfFirstTraces);

    //check way of reading
    if(!wayOfReadingIsCorrect(nbOfFirstTraces, firstTraces)){
        if(otherWayAlreadyTested){
            vaLog.Print(vaError, "Invalid chained sound pieces: check if linking correct\n");
            vaLog.CloseLogFile();
            exit(EXIT_FAILURE);
        }
        return false;
    }
    
    //look for borders of pieces of song
    for(i=0; i<nbOfFirstTraces; i++){
        pieceOfSong[i] = new PieceOfSong;
        pieceOfSong[i]->isValid = true;
        loadStartBorder(pieceOfSong[i], firstTraces[i]);
        loadStopBorder(pieceOfSong[i], lastTraces[i]);
    }
    nbOfFirstTraces = removeInvalidPiecesOfSong(pieceOfSong, nbOfFirstTraces);
    reorderPiecesOfSong(pieceOfSong, nbOfFirstTraces);
    
    lookForFirstAndLastTraces(firstTraces, lastTraces, nbOfTraces,
                              nbOfSamples, &nbOfFirstTraces);
    
    //sound processing
    //pSoundData = allocateSoundTable();
    pSoundData->rHeader.uiNbOfSamples = nbOfSamples[0];
    pSoundData->rHeader.uiSampFreq= (int)(vaParameters.getLinesPerRing()*
                                          vaParameters.getRPM()/60.0);
    pSoundData->rHeader.uiNbOfChannels = 1; //always mono because 78rpm
    printf("----- Stats for song: %d samples and %d traces\n", nbOfSamples[0],
                                                               nbOfTraces[0]);
    fflush(stdout);
    
    return true; //way of reading correct
}




/*****************************************************************************
 * wayOfReadingIsCorrect: tests whether the way of reading is correct
 * 
 * **************************************************************************/
bool BDRSfrontierParser::wayOfReadingIsCorrect(int nbOfFirstTraces,
                                               pBDRScompleteTrace *firstTraces){
    int i, j, k, zone;
    pBDRStrace *oldTrace;
    bool wayIsCorrect, readFromInnerToOuter, neighbourOK;
    pBDRScompleteTrace completeTrace;
    pBDRStrace trace;
    
    wayIsCorrect = true;
    oldTrace = new pBDRStrace[lastZone.zoneNb];
    readFromInnerToOuter = vaParameters.readFromInnerToOuter();

    for(i=0; wayIsCorrect && i<nbOfFirstTraces; i++){
        for(j=0; j<lastZone.zoneNb; j++){
            oldTrace[j] = NULL;
        }
        completeTrace = firstTraces[i];
        
        while(wayIsCorrect && completeTrace != NULL){
            trace = completeTrace->getTrace();
            zone = trace->getZone();
            if(oldTrace[zone] != NULL){
                neighbourOK = false;
                if(readFromInnerToOuter){
                    for(k=0; k<trace->getNbInnerNeighbours(); k++){
                        if(trace->getInnerNeighbour(k) == oldTrace[zone]){
                            neighbourOK = true;
                        }
                    }
                }
                else{
                    for(k=0; k<trace->getNbOutterNeighbours(); k++){
                        if(trace->getOutterNeighbour(k) == oldTrace[zone]){
                            neighbourOK = true;
                        }
                    }
                }
                if(k>0){
                    wayIsCorrect = neighbourOK;
                }
            }
            
            oldTrace[zone] = trace;
            completeTrace = completeTrace->getNextTrace();
        }
    }


    delete[] oldTrace;  // BAPST - was delete oldTrace;
    
    return wayIsCorrect;
}



/*****************************************************************************
 * lookForFirstAndLastTraces: parse all the complete traces element and
 *                            the one having no previous or next trace
 * 
 * **************************************************************************/
void BDRSfrontierParser::lookForFirstAndLastTraces(
                                               pBDRScompleteTrace *firstTraces,
                                               pBDRScompleteTrace *lastTraces,
                                               int *nbOfTraces,
                                               int *nbOfSamples,
                                               int *nbOfFirstTraces){
    int i;
    CompleteTraceIteratorType   completeIterator;
    bool                   allRecordHasBeenParsed;
    pBDRScompleteTrace     firstTrace;
    
    //reset parsing flag
    completeIterator = completeTracesList.begin();
    while(completeIterator != completeTracesList.end()){
        (*completeIterator)->setTraceAsParsed(false);
        completeIterator++;
    }
    
    allRecordHasBeenParsed = false;
    (*nbOfFirstTraces) = 0;
    i=0;
    while(!allRecordHasBeenParsed){
        completeIterator = completeTracesList.begin();
        while(completeIterator != completeTracesList.end() &&
              (*completeIterator)->traceHasBeenParsed()){
            completeIterator++;
        }
        if(completeIterator == completeTracesList.end()){
            allRecordHasBeenParsed = true;
            break;
        }
        
        firstTrace = (*completeIterator);
        //go back to first trace
        while(firstTrace->getPrevTrace() != NULL){
            firstTrace->setTraceAsParsed(true);            
            firstTrace = firstTrace->getPrevTrace();
            //check if no loop
            if(firstTrace->traceHasBeenParsed()){
                vaLog.Print(vaError,"infinite loop!!!\ncheck debug ring %i\n",
                            firstTrace->getTrace()->getRingNb());
                vaLog.CloseLogFile();
                displayFrontiers(firstTrace->getTrace()->getRingNb(),
                                 bdrsTop);
                displayFrontiers(firstTrace->getTrace()->getRingNb(),
                                 bdrsBottom);
                displayConnections(firstTrace->getTrace()->getRingNb());
                exit(EXIT_FAILURE);
            }
        }
        
        startOfSong = firstTrace;
        firstTraces[i] = firstTrace;
        lastTraces[i] = firstTrace;
        (*nbOfFirstTraces)++;
        firstTrace->setTraceAsParsed(true);
        nbOfTraces[i] = 1;
        nbOfSamples[i] = firstTrace->getTrace()->getTraceLength();
        
        while(firstTrace->getNextTrace() != NULL){
            firstTrace = firstTrace->getNextTrace();
            firstTrace->setTraceAsParsed(true);
            nbOfTraces[i]++;
            nbOfSamples[i] += firstTrace->getTrace()->getTraceLength();
            lastTraces[i] = firstTrace;
        }
        i++;
        if(i >= bdrsMAX_SONGS_NUMBER){
            vaLog.Print(vaError,"a frontier has not been linked!!!\n");
            vaLog.CloseLogFile();
            exit(EXIT_FAILURE);
        }
    }    
}



/*****************************************************************************
 * removeInvalidPiecesOfSong: 
 * 
 * **************************************************************************/
int BDRSfrontierParser::removeInvalidPiecesOfSong(PieceOfSong **p, int nb){
    int i, j, k, n, m, /*maxBorderLength,*/ idToRemove, newNb;
    int startIdx, stopIdx;
    bool isOK, secondPieceIsToBeRemoved, isAlreadyRemoved[nb];
    pBDRScompleteTrace trace, nextTrace;
    PieceOfSong *tmp;
    
    //maxBorderLength = vaParameters.getTheoreticalLinesPerRing();
    for(i=0; i<nb; i++){
        isAlreadyRemoved[i] = false;
    }
    newNb = nb;
        
    for(i=0; i<nb; i++){
        for(j=0; j<nb; j++){
            if(i < j && (!isAlreadyRemoved[i]) && (!isAlreadyRemoved[j])){//a couple appears only once
                isOK = true;
                for(n=0; n<p[i]->nbSegments; n++){
                    for(m=0; m<p[j]->nbSegments; m++){
                        startIdx = max(p[i]->startIdx[n], p[j]->startIdx[m]);
                        stopIdx  = min(p[i]->stopIdx[n], p[j]->stopIdx[m]);
                        for(k=startIdx; isOK && k<=stopIdx; k++){
                            if(p[i]->leftBorder[k] > p[j]->leftBorder[k] &&
                               p[i]->rightBorder[k] < p[j]->rightBorder[k]){
                                isOK = false;
                                secondPieceIsToBeRemoved = false;
                            }
                            else if(p[i]->leftBorder[k] < p[j]->leftBorder[k] &&
                                    p[i]->rightBorder[k] >p[j]->rightBorder[k]){
                                isOK = false;
                                secondPieceIsToBeRemoved = true;
                            }
                        }
                    }
                }
                if(!isOK){
                    if(secondPieceIsToBeRemoved){
                        idToRemove = j;
                    }
                    else{
                        idToRemove = i;
                    }
                    trace = p[idToRemove]->firstTrace;
                    p[idToRemove]->isValid = false;

                    if(!isAlreadyRemoved[idToRemove]){
                        newNb--;
                        while(trace != NULL){
                            nextTrace = trace->getNextTrace();
                            completeTracesList.remove(trace);
                            delete trace;
                            trace = nextTrace;
                        }
                        isAlreadyRemoved[idToRemove] = true;
                    }
                }
            }
        }
    }
    
    for(i=0; i<nb; i++){
        if(isAlreadyRemoved[i]){
            j=i+1;
            while(j<nb && isAlreadyRemoved[j]){
                j++;
            }
            if(j<nb){
                tmp = p[i];
                p[i] = p[j];
                p[j] = tmp;
                isAlreadyRemoved[i] = false;
                isAlreadyRemoved[j] = true;
            }
        }
    }
    
    return newNb;
}



/*****************************************************************************
 * reorderPiecesOfSong: 
 * 
 * **************************************************************************/
void BDRSfrontierParser::reorderPiecesOfSong(PieceOfSong **p, int nb){
    int i, nbOfInvalid;
    double tmp;
    
    nbOfInvalid = 0;
    for(i=0; i<nb; i++){
        tmp = p[i]->firstTrace->getTrace()->getMean(bdrsTop) +
              p[i]->lastTrace->getTrace()->getMean(bdrsBottom);
        if(p[i]->isValid){
            p[i]->meanXCoord = tmp/2;
        }
        else{
            p[i]->meanXCoord = DBL_MAX;
            nbOfInvalid++;
        }
    }
    nb -= nbOfInvalid;
    
    stable_sort(p, p+nb, sortAccordingToXcoordinate);
    
    for(i=0; i<nb-1; i++){
        if(!vaParameters.readFromInnerToOuter()){
            createNewCompleteTrace(p[i]->lastTrace->getTrace(),
                                   p[i+1]->firstTrace->getTrace());
        }
        else{
            createNewCompleteTrace(p[i+1]->lastTrace->getTrace(),
                                   p[i]->firstTrace->getTrace());
        }
        
    }
}



/*****************************************************************************
 * sortAccordingToXcoordinate:  
 * **************************************************************************/
bool sortAccordingToXcoordinate(PieceOfSong *obj1, PieceOfSong *obj2){
    return (obj1->meanXCoord < obj2->meanXCoord);
}




/*****************************************************************************
 * loadStartBorder:  
 * **************************************************************************/
void BDRSfrontierParser::loadStartBorder(PieceOfSong* p, pBDRScompleteTrace trace){
    int i, y, yStart, yStop, startIdx, lastIdx;
    long maxBorderLength;
    bool alreadyPassedTopBottomFrontier, overFlow, isOver;
    double a, b, xStart, xStop, *border;
    double lastX = 0;
    
    //init
    maxBorderLength = vaParameters.getTheoreticalLinesPerRing();
    p->firstTrace = trace;

    if(vaParameters.readFromInnerToOuter())
    {
        p->rightBorder = new double[maxBorderLength];
        border = p->rightBorder;
    }
    else
    {
        p->leftBorder = new double[maxBorderLength];
        border = p->leftBorder;
    }

    startIdx = trace->getTrace()->getStartTime();
    lastIdx = INT_MAX;
    i=0;
    isOver = false;
    alreadyPassedTopBottomFrontier = false;

    while(trace!=NULL && !isOver)
    {
        yStart = trace->getTrace()->getStartTime();
        yStop  = trace->getTrace()->getStopTime();
        xStart = trace->getTrace()->getMean(bdrsTop);
        xStop  = trace->getTrace()->getMean(bdrsBottom);
        
        if(yStart<lastIdx && lastIdx!=INT_MAX)
        {
            alreadyPassedTopBottomFrontier = true;
            for(y=lastIdx; y<maxBorderLength; y++)
            {
                border[y] = border[y-1];
                i++;
            }
            lastIdx = 0;
        }
        if(alreadyPassedTopBottomFrontier)
        {
            if(yStart >= startIdx)
            {
                yStart = startIdx;
                isOver = true;
            }
        }        
        
        if(yStart-lastIdx > 0){
            overFlow = initFunction(lastX, xStart, (double)lastIdx, (double)yStart, &a, &b);
            applyFunction(lastIdx, yStart, lastX, a, b, overFlow, border);
            i += (yStart-lastIdx+1);
        }
        
        if(isOver)
            break;
    
        overFlow = initFunction(xStart, xStop, (double)yStart, (double)yStop, &a, &b);
        
        if(alreadyPassedTopBottomFrontier)
        {
            if(yStop >= startIdx)
            {
                yStop = startIdx-1;
                isOver = true;
            }
        }
        
        applyFunction(yStart, yStop, xStart, a, b, overFlow, border);
        i += (yStop-yStart+1);

        lastIdx = yStop+1;
        lastX = xStop;
        trace = trace->getNextTrace();
    }

    if(i == maxBorderLength)
    {
        p->startIdx[0] = 0;
        p->stopIdx[0] = maxBorderLength-1;
        p->nbSegments = 1;
    }
    else
    {
        p->startIdx[0] = startIdx;
        p->stopIdx[0] = (startIdx+i-1)%maxBorderLength;

        if(p->startIdx[0] < p->stopIdx[0])
            p->nbSegments = 1;
        else
        {
            p->startIdx[0] = 0;
            p->startIdx[1] = startIdx;
            p->stopIdx[1] = maxBorderLength-1;
            p->nbSegments = 2;
        }
    }
}


/*****************************************************************************
 * loadStopBorder:  
 * **************************************************************************/
void BDRSfrontierParser::loadStopBorder(PieceOfSong* p,
                                        pBDRScompleteTrace trace){
    int i, y, yStart, yStop, startIdx, lastIdx;
    long maxBorderLength;
    bool alreadyPassedTopBottomFrontier, overFlow, isOver;
    double a, b, xStart, xStop, *border;
    double lastX = 0;
    
    //init
    maxBorderLength = vaParameters.getTheoreticalLinesPerRing();
    p->lastTrace = trace;
    if(vaParameters.readFromInnerToOuter()){
        p->leftBorder = new double[maxBorderLength];
        border = p->leftBorder;
    }
    else{
        p->rightBorder = new double[maxBorderLength];
        border = p->rightBorder;
    }
    startIdx = trace->getTrace()->getStopTime();
    lastIdx = -INT_MAX;
    
    i=0;
    isOver = false;
    alreadyPassedTopBottomFrontier = false;
    while(trace!=NULL && !isOver){
        yStart = trace->getTrace()->getStartTime();
        yStop  = trace->getTrace()->getStopTime();
        xStart = trace->getTrace()->getMean(bdrsTop);
        xStop  = trace->getTrace()->getMean(bdrsBottom);
        
        if(yStop>lastIdx && lastIdx!=-INT_MAX){
            alreadyPassedTopBottomFrontier = true;
            for(y=lastIdx; y>=0; y--){
                border[y] = border[y+1];
                i++;
            }
            lastIdx = maxBorderLength-1;
        }        
        
        
        if(yStop-lastIdx < 0){
            overFlow = initFunction(xStop, lastX, (double)yStop+1, (double)lastIdx, &a, &b);
            applyFunction(yStop+1, lastIdx, xStop, a, b, overFlow, border);
            i += (lastIdx-yStop);
        }
        
        /*for(y=lastIdx; y>yStop; y--){
            border[y] = xStop;
            i++;
        }*/
        
        /*if(xStop-xStart == 0){
            overFlow = true;
        }
        else{
            overFlow = false;
            a = (double)(yStop-yStart)/(double)(xStop-xStart); //  dy/dx
            b = (double)yStart-(a*xStart);          // we know y = ax+b
        }*/
        overFlow = initFunction(xStart, xStop, (double)yStart, (double)yStop, &a, &b);
        
        if(alreadyPassedTopBottomFrontier){
            if(yStart <= startIdx){
                yStart = startIdx+1;
                isOver = true;
            }
        }
        /*for(y=yStart; y <= yStop; y++){
            if(overFlow)
                x=xStart;
            else
                x=((y-b)/a);
            border[y] = x;
            i++;
        }        */
        applyFunction(yStart, yStop, xStart, a, b, overFlow, border);
        i += (yStop-yStart+1);
        
        
        
        lastIdx = yStart-1;
        lastX = xStart;
        trace = trace->getPrevTrace();
    }
}




bool BDRSfrontierParser::initFunction(double xStart, double xStop,
                                      double yStart, double yStop,
                                      double *a, double *b){
    bool overFlow;
    
    if(xStop-xStart == 0){
        overFlow = true;
    }
    else{
        overFlow = false;
        *a = (double)((yStop-yStart)/(xStop-xStart)); //  dy/dx
        *b = (double)(yStart-((*a)*xStart));          // we know y = ax+b
    }
    
    return overFlow;
}

void BDRSfrontierParser::applyFunction(int yStart, int yStop, double xIfOverflow,
                                       double a, double b, bool overFlow,
                                       double *buf){
    int y;
    double x;
    
    for(y=yStart; y<=yStop; y++){
        if(overFlow){
            x=xIfOverflow;
        }
        else{
            x=((y-b)/a);
        }
        buf[y] = x;
    }
}














///////////////////////////////////////////////////////////////////////////////
// BDRSshiftingTable class
///////////////////////////////////////////////////////////////////////////////

/****************************************************************
 * Constructor
 * *************************************************************/
BDRSshiftingTable::BDRSshiftingTable(int nb){
    int i;

    length          = nb;
    size            = length*length;
    table           = new ChunkLinking[size];
    hasBeenChecked  = new bool[length];
    for(i=0; i<size; i++){
        table[i].exists = false;
        table[i].isNotTopBottomLimit = true;
    }
    resetPathControl(0);
}
/****************************************************************
 * Destructor
 * *************************************************************/
BDRSshiftingTable::~BDRSshiftingTable(){
    delete[] table;
    delete[] hasBeenChecked;
}



/****************************************************************
 * resetPathControl:
 * 
 * *************************************************************/
void BDRSshiftingTable::resetPathControl(int toZone){
    for(int i=0; i<length; i++){
        hasBeenChecked[i] = false;
    }
    shiftingIsFound = false;
    //lowestReliability = DBL_MAX;
    finalZone = toZone;
}



/****************************************************************
 * pathExists: find a path between two zones
 * 
 * *************************************************************/
bool BDRSshiftingTable::pathExists(int fromZone, int toZone){
    int i, fromTimesnbOfZones;
    bool pathFound = false;
    
    if (fromZone==INT_MAX || toZone==INT_MAX) return false;

    fromTimesnbOfZones = fromZone*length;
    //check if direct connection exists
    if (table[fromTimesnbOfZones+toZone].exists && !hasBeenChecked[toZone]){
        pathFound = true;
    }
    //check check if a routed connection exists
    else{
        hasBeenChecked[fromZone] = true;
        for(i=0; i<length && !pathFound; i++){
            if(table[fromTimesnbOfZones+i].exists && !hasBeenChecked[i]){
                pathFound = pathExists(i, toZone);
            }
        }
    }
    return pathFound;
}



/****************************************************************
 * shiftingBetweenZones: find a the shifting between two zones
 *                       public method
 * 
 * *************************************************************/
int BDRSshiftingTable::shiftingBetweenZones(int fromZone, int toZone){
    int retVal;
    
    //debug = false;
    
    retVal = shiftingBetweenZones(fromZone, toZone, 0, false, true);
    
    return retVal;
}



/****************************************************************
 * shiftingBetweenZones: find a the shifting between two zones
 *                       private method
 * 
 * *************************************************************/
int BDRSshiftingTable::shiftingBetweenZones(int fromZone, int toZone,
                                            int offset, bool cameFromTop,
                                            bool isFirst){
    int i, fromTimesnbOfZones;
    int retVal = 0;
    bool goToBottom;
    
    fromTimesnbOfZones = fromZone*length;
    //check if direct connection exists
    if (table[fromTimesnbOfZones+toZone].exists && !hasBeenChecked[toZone]){
        retVal = (table[fromZone*length+toZone].shifting + offset);
        goToBottom = (table[fromTimesnbOfZones+toZone].moreOnTheTopZone != toZone);
        if(!table[fromTimesnbOfZones+toZone].isNotTopBottomLimit){
            goToBottom = !goToBottom;
            retVal = correctShift(fromZone, toZone, retVal);
        }
        if(!isFirst){
            if(cameFromTop && goToBottom){
                retVal += table[fromTimesnbOfZones+toZone].offsetIntoZone;
            }
            else if(!cameFromTop && !goToBottom){
                retVal -= table[fromTimesnbOfZones+toZone].offsetIntoZone;
            }
        }
        
        if(toZone == finalZone){
            shiftingIsFound = true;
            //compensate offsetIntoZone of last zone if needed
            //the final Zone MUST be reached from the top. otherwise, it MUST be compensated.
            cameFromTop = goToBottom;
            if(!cameFromTop && !isFirst){
                retVal -= table[toZone*length+toZone].offsetIntoZone;
            }
        }
    }
    
    //check if a routed connection exists
     else{
        for(i=0; i<length && !shiftingIsFound; i++){
            hasBeenChecked[fromZone] = true;
            if(table[fromTimesnbOfZones+i].exists && !hasBeenChecked[i]){
                goToBottom = (table[fromTimesnbOfZones+i].moreOnTheTopZone != i);
                if(!table[fromTimesnbOfZones+i].isNotTopBottomLimit){
                    goToBottom = !goToBottom;
                }
                if(!isFirst){
                    if(cameFromTop && goToBottom){
                        offset += table[fromTimesnbOfZones+toZone].offsetIntoZone;
                    }
                    else if(!cameFromTop && !goToBottom){
                        offset -= table[fromTimesnbOfZones+toZone].offsetIntoZone;
                    }
                }
                else{
                    if(!goToBottom){
                        offset -= table[fromTimesnbOfZones+toZone].offsetIntoZone;
                    }
                }
                retVal = shiftingBetweenZones(i, toZone,
                                 table[fromTimesnbOfZones+i].shifting + offset,
                                 goToBottom, false);
                if(!table[fromTimesnbOfZones+i].isNotTopBottomLimit){
                    retVal = correctShift(fromZone, i, retVal);
                }
            }
        }
    }
    
    return (retVal);
}



/****************************************************************
 * correctShift: increment or decrement shifting if path went
 *               by a top-bottom of record frontier
 * 
 * *************************************************************/
int BDRSshiftingTable::correctShift(int fromZone, int toZone, int offset){
    int inc, fromTimesnbOfZones;
    
    fromTimesnbOfZones = fromZone*length;
    
    if(vaParameters.readFromInnerToOuter()){
        if(table[fromTimesnbOfZones+toZone].moreOnTheTopZone == toZone){
            inc = +1;
        }
        else{
            inc = -1;
        }
    }
    else{
        if(table[fromTimesnbOfZones+toZone].moreOnTheTopZone == toZone){
            inc = -1;
        }
        else{
            inc = +1;
        }
    }
    
    return (inc+offset);
}



/****************************************************************
 * setLinking: fill table with data
 * 
 * *************************************************************/
void BDRSshiftingTable::setLinking(int fromZone, int toZone, 
                                   int shift, double reliable,
                                   bool isTopBottomLimit){
    int moreOnTheTopZone;
    
    if(isTopBottomLimit){
        moreOnTheTopZone = toZone;
    }
    else{
        moreOnTheTopZone = fromZone;
    }
    
    //direct path
    table[fromZone*length+toZone].shifting = shift;
    table[fromZone*length+toZone].reliability = reliable;
    table[fromZone*length+toZone].exists = true;
    table[fromZone*length+toZone].isNotTopBottomLimit = !isTopBottomLimit;
    table[fromZone*length+toZone].moreOnTheTopZone = moreOnTheTopZone;
    //inverse path
    table[toZone*length+fromZone].shifting = -shift;
    table[toZone*length+fromZone].reliability = reliable;
    table[toZone*length+fromZone].exists = true;
    table[toZone*length+fromZone].isNotTopBottomLimit = !isTopBottomLimit;
    table[toZone*length+fromZone].moreOnTheTopZone = moreOnTheTopZone;
}



/****************************************************************
 * setOffsetIntoZone: fill table with data
 * 
 * *************************************************************/
void BDRSshiftingTable::setOffsetIntoZone(Zone z){
    int i;
    
    for(i=0; i<length; i++){
        table[z.zoneNb*length+i].offsetIntoZone = z.topToBottomShift;
    }
}



/****************************************************************
 * fillShiftingTable: fill table with data
 * 
 * *************************************************************/
void BDRSshiftingTable::fillShiftingTable(FrontierCoupleListType *couplesList){
    int i, j, nbZoneT, nbZoneB;
    Zone zone1, zone2;
    pFrontierCouple currentFrontier;
    FrontierCoupleListIteratorType frontiersItr;
    
    for(frontiersItr = couplesList->begin();
        frontiersItr != couplesList->end();
        frontiersItr++){
        if(frontiersItr != couplesList->end() &&
          (*frontiersItr)->reliability > vaParameters.getReliabilityLimit()){
            currentFrontier = (*frontiersItr);
            nbZoneT = currentFrontier->topFrontier->getNbOfZones();
            nbZoneB = currentFrontier->bottomFrontier->getNbOfZones();
            for(i=0; i<nbZoneT; i++){
                for(j=0; j<nbZoneB; j++){
                    zone1 = currentFrontier->topFrontier->getZone(i);
                    zone2 = currentFrontier->bottomFrontier->getZone(j);
                    resetPathControl(zone2.zoneNb);
                    setLinking(zone1.zoneNb, zone2.zoneNb,
                               currentFrontier->absShifting,
                               currentFrontier->reliability,
                               currentFrontier->isTopBottomFrontier);
                }
            }
        }
    }
}



/**********************************************************************
 * fillShiftingTable: fill table with data from manual linking GUI
 * 
 * *******************************************************************/
void BDRSshiftingTable::modifyShiftingTable(FILE *file){
    int i, nbOfLinks, zone1, zone2, shift, tmp;
    bool isTopBottomFrontier;
    
    fscanf(file, "%i", &nbOfLinks);
    
    for(i=0; i<nbOfLinks; i++){
        fscanf(file, "%i", &zone1);
        fscanf(file, "%i", &zone2);
        fscanf(file, "%i", &shift);
        fscanf(file, "%i", &tmp);
        if(tmp==0){
            isTopBottomFrontier = false;
        }
        else{
            isTopBottomFrontier = true;
        }
        
        resetPathControl(zone2);
        setLinking(zone1, zone2, shift, DBL_MAX, isTopBottomFrontier);
    }
}











///////////////////////////////////////////////////////////////////////////////
// RemainingLinks class
///////////////////////////////////////////////////////////////////////////////

/****************************************************************
 * Constructor
 * *************************************************************/
RemainingLinks::RemainingLinks(){
    nb = 0;
    traces = NULL;
    //leftNeighbour = NULL;
    //rightNeighbour = NULL;
    startIdx = 0;
    frontier = NULL;
    closestRemainingLink = NULL;
    minDist = DBL_MAX;
}
/****************************************************************
 * Destructor
 * *************************************************************/
RemainingLinks::~RemainingLinks(){
    
}
















/*******************************************************************
 * DEBUGGING FUNCTION
 * ****************************************************************/
void BDRSfrontierParser::displayFrontiers(int ringNb, TraceSide side){
    char pcFile1[vaNAMELENGTH];
    char pcFile2[vaNAMELENGTH];
    char pcCmd[2*(vaPATHLENGTH+vaNAMELENGTH)]; 
    FILE *output;
    unsigned char RGB[3];
    int i, xStart, xStop, yStart, yStop, xLimLeft, xLimRight;
    double a = 0;
    double b = 0;
    double x, y;
    pBDRSfrontier frontier;
    FrontierListIteratorType itr;
    bool overFlow;
    
    //open files
    sprintf(pcFile1, "%s%s%s%i.raw", vaParameters.projectPath(), vaRINGDATAPATH,
                                     vaRINGANDEDGESFILENAME, ringNb);
    sprintf(pcFile2, "%s_debug.raw", pcFile1);
    sprintf(pcCmd, "copy /VY %s  /B %s /B", pcFile1, pcFile2);

    //execute batch cmd: "copy file1 file2" if necessary
    output = fopen(pcFile2, "rb+");
    if(output==NULL){
        printf("copying %s\n", pcFile1);
        system(pcCmd);
        output = fopen(pcFile2, "rb+");
        if(output==NULL){
            vaLog.Print(vaError, "opening file: %s\n",pcFile2);
            vaLog.CloseLogFile();
            exit(EXIT_FAILURE);
        }
    } 
    
    //init variable according to top-bottom parameter
    if(side == bdrsTop){
        printf("---DEBUG: displaying top frontiers on ring %i\n", ringNb);
        fflush(stdout);
        
        RGB[0]=150; RGB[1]=120; RGB[2]=80;    //brown
    }
    else if(side == bdrsBottom){

        RGB[0]=255; RGB[1]=128; RGB[2]=0; //orange
    }

    xLimLeft = vaParameters.getRingLeftBorder(ringNb);
    xLimRight = xLimLeft+vaParameters.getPxlPerLine(); 
    for(itr = frontierList[side].begin(); 
        itr != frontierList[side].end(); itr++){
        frontier = *itr;
        for(i=0; i<frontier->getNbOfTraces()-1; i++){
            xStart = frontier->getXTime(i);
            xStop = frontier->getXTime(i+1);
            yStart = frontier->getYTime(i);
            yStop = frontier->getYTime(i+1);
            if(frontier->getSide() == bdrsBottom){
                yStart = (int)frontier->getTrace(i)->getStopTime();
                yStop = (int)frontier->getTrace(i+1)->getStopTime();
            }
            if(xStop-xStart == 0){
                    overFlow = true;
            }
            else{
                overFlow = false;
                a = (double)(yStop-yStart)/(double)(xStop-xStart); //  dy/dx
                b = (double)yStart-(a*xStart);           // we know y = ax+b
            }
            if((xStop-xStart) < (yStop-yStart)){
                for(y=yStart; y <= yStop; y++){
                    if(overFlow)
                        x=xStart;
                    else
                        x=(int)((y-b)/a);
                    if(x>xLimLeft && x<xLimRight){
                        fseek (output, (int)(y*vaParameters.getPxlPerLine()+
                           (x-xLimLeft))*3+sizeof(vaDataHeader), 
                                                                      SEEK_SET);
                        fwrite(RGB,1,3,output);
                    }
                }
            }
            else{
                for(x=xStart; x <= xStop; x++){
                    y=(int)(a*x+b);
                    if(x>xLimLeft && x<xLimRight){
                        fseek (output, (int)(y*vaParameters.getPxlPerLine()+
                           (x-xLimLeft))*3+sizeof(vaDataHeader), 
                                                                      SEEK_SET);
                        fwrite(RGB,1,3,output);
                    }
                }
            }
            
        }
        if(frontier->getNbOfTraces() == 1){
            //??? no idea how to
        }
    }
    
    fclose(output);
}

//void BDRSfrontierParser::displayBottomFrontiers(int ringNb){
//    //char pcFilePath[vaPATHLENGTH+vaNAMELENGTH];
//    char pcFile1[vaNAMELENGTH];
//    char pcFile2[vaNAMELENGTH];
//    char pcCmd[2*(vaPATHLENGTH+vaNAMELENGTH)]; 
//    //char pcSeqNum[vaCHARNUMLENGTH*2]; 
//    FILE *output;
//    unsigned char RGBtop[3];
//    unsigned char RGBbottom[3];
//    int i, xStart, xStop, yStart, yStop, xLimLeft, xLimRight;
//    double a, b, x, y;
//    pBDRSfrontier frontier;
//    FrontierListIteratorType itr;
//    bool overFlow;
//    
//    //open files
//    sprintf(pcFile1, "%s%s%s%i.raw", vaParameters.projectPath(), vaRINGDATAPATH,
//                                     vaRINGANDEDGESFILENAME, ringNb);
//    sprintf(pcFile2, "%s_debug.raw", pcFile1);
//    sprintf(pcCmd, "copy /VY %s  /B %s /B", pcFile1, pcFile2);
//
//    //execute batch cmd: "copy file1 file2" if necessary
//    output = fopen(pcFile2, "rb+");
//    if(output==NULL){
//        printf("copying %s\n", pcFile1);
//        system(pcCmd);
//        output = fopen(pcFile2, "rb+");
//        if(output==NULL){
//            vaLog.Print(vaError, "opening file: %s\n",pcFile2);
//            vaLog.CloseLogFile();
//            exit(EXIT_FAILURE);
//        }
//    }    
//    
//    printf("---DEBUG: displaying bottom frontiers on ring %i\n", ringNb);
//    fflush(stdout);
//    //open output file (new created file)
//    RGBtop[0]=150; RGBtop[1]=120; RGBtop[2]=80;    //brown
//    RGBbottom[0]=255; RGBbottom[1]=128; RGBbottom[2]=0; //orange
//
//    xLimLeft = vaParameters.getRingLeftBorder(ringNb);
//    xLimRight = xLimLeft+vaParameters.getPxlPerLine(); 
//    for(itr = frontierList[bdrsBottom].begin(); 
//        itr != frontierList[bdrsBottom].end(); itr++){
//        frontier = *itr;
//        for(i=0; i<frontier->getNbOfTraces()-1; i++){
//            xStart = frontier->getXTime(i);
//            xStop = frontier->getXTime(i+1);
//            yStart = frontier->getYTime(i);
//            yStop = frontier->getYTime(i+1);
//            if(frontier->getSide() == bdrsBottom){
//                yStart = (int)frontier->getTrace(i)->getStopTime();
//                yStop = (int)frontier->getTrace(i+1)->getStopTime();
//            }
//            if(xStop-xStart == 0){
//                    overFlow = true;
//            }
//            else{
//                overFlow = false;
//                a = (double)(yStop-yStart)/(double)(xStop-xStart); //  dy/dx
//                b = (double)yStart-(a*xStart);           // we know y = ax+b
//            }
//            if((xStop-xStart) < (yStop-yStart)){
//                for(y=yStart; y <= yStop; y++){
//                    if(overFlow)
//                        x=xStart;
//                    else
//                        x=(int)((y-b)/a);
//                    if(x>xLimLeft && x<xLimRight){
//                        fseek (output, (int)(y*vaParameters.getPxlPerLine()+
//                           (x-vaParameters.getRingLeftBorder(ringNb)))*3, 
//                                                                      SEEK_SET);
//                        fwrite(RGBbottom,1,3,output);
//                    }
//                }
//            }
//            else{
//                for(x=xStart; x <= xStop; x++){
//                    y=(int)(a*x+b);
//                    if(x>xLimLeft && x<xLimRight){
//                        fseek (output, (int)(y*vaParameters.getPxlPerLine()+
//                           (x-vaParameters.getRingLeftBorder(ringNb)))*3, 
//                                                                      SEEK_SET);
//                        fwrite(RGBbottom,1,3,output);
//                    }
//                }
//            }
//            
//        }
//        if(frontier->getNbOfTraces() == 1){
//            
//        }
//    }
//    
//    fclose(output);
//}

void BDRSfrontierParser::displayConnections(int ringNb){
    //char pcFilePath[vaPATHLENGTH+vaNAMELENGTH];
    char pcFile1[vaNAMELENGTH];
    char pcFile2[vaNAMELENGTH];
    char pcCmd[2*(vaPATHLENGTH+vaNAMELENGTH)]; 
    //char pcSeqNum[vaCHARNUMLENGTH*2]; 
    FILE *output;
    unsigned char RGBinner[3];
    unsigned char RGBoutter[3];
    int xStart, xStop, yStart, yStop, xLimLeft, xLimRight, x, y;
    double a, b;
    pBDRScompleteTrace currentTrace;
    bool overFlow;
    CompleteTraceIteratorType   completeIterator;
    
    //open files
    sprintf(pcFile1, "%s%s%s%i.raw", vaParameters.projectPath(), vaRINGDATAPATH,
                                     vaRINGANDEDGESFILENAME, ringNb);
    sprintf(pcFile2, "%s_debug.raw", pcFile1);
    sprintf(pcCmd, "copy /VY %s  /B %s /B", pcFile1, pcFile2);

    //execute batch cmd: "copy file1 file2" if necessary
    output = fopen(pcFile2, "rb+");
    if(output==NULL){
        printf("copying %s\n", pcFile1);
        system(pcCmd);
        output = fopen(pcFile2, "rb+");
        if(output==NULL){
            vaLog.Print(vaError, "opening file: %s\n",pcFile2);
            vaLog.CloseLogFile();
            exit(EXIT_FAILURE);
        }
    }
    
    //open output file (new created file)
    RGBinner[0]=255; RGBinner[1]=0; RGBinner[2]=0;          //red
    RGBoutter[0]=255; RGBoutter[1]=255; RGBoutter[2]=0;     //yellow
    
    xLimLeft = vaParameters.getRingLeftBorder(ringNb);
    xLimRight = xLimLeft+vaParameters.getPxlPerLine(); 
    completeIterator = completeTracesList.begin();
    while(completeIterator != completeTracesList.end()){
        currentTrace = (*completeIterator);
        if(currentTrace->getNextTrace() != NULL){
            if(currentTrace->getTrace()->getInnerTrace() != NULL &&
               currentTrace->getNextTrace()->getTrace()->getInnerTrace() != NULL){   
                xStop = (int)(currentTrace->getNextTrace()->getTrace()->getInnerTrace()->getFirstRaisingPos());
                yStop = currentTrace->getNextTrace()->getTrace()->getInnerTrace()->getStartIndex();
                xStart = (int)(currentTrace->getTrace()->getInnerTrace()->getLastRaisingPos());
                yStart = currentTrace->getTrace()->getInnerTrace()->getTraceLength() +
                         currentTrace->getTrace()->getInnerTrace()->getStartIndex()-1;
                if(xStop-xStart == 0){
                    overFlow = true;
                }
                else{
                    overFlow = false;
                    a = (double)(yStop-yStart)/(double)(xStop-xStart); //  dy/dx
                    b = (double)yStart-(a*xStart);           // we know y = ax+b
                }
                for(y=yStart; y <= yStop; y++){
                    if(overFlow)
                        x=xStart;
                    else
                        x=(int)((y-b)/a);
                        
                    /*if(x==791 && y==18903){
                        x++; x--;
                    }*/
                    if(x>xLimLeft && x<xLimRight){
                        fseek (output, (int)(y*vaParameters.getPxlPerLine()+(x-xLimLeft))*3+sizeof(vaDataHeader), SEEK_SET);
                        fwrite(RGBinner,1,3,output);
                    }
                }
            }
            if(currentTrace->getTrace()->getOuterTrace() != NULL &&
               currentTrace->getNextTrace()->getTrace()->getOuterTrace() != NULL){
                xStop = (int)(currentTrace->getNextTrace()->getTrace()->getOuterTrace()->getFirstRaisingPos());
                yStop = currentTrace->getNextTrace()->getTrace()->getOuterTrace()->getStartIndex();
                xStart = (int)(currentTrace->getTrace()->getOuterTrace()->getLastRaisingPos());
                yStart = currentTrace->getTrace()->getOuterTrace()->getTraceLength() +
                         currentTrace->getTrace()->getOuterTrace()->getStartIndex()-1;
                if(xStop-xStart == 0){
                    overFlow = true;
                }
                else{
                    overFlow = false;
                    a = (double)(yStop-yStart)/(double)(xStop-xStart); //  dy/dx
                    b = (double)yStart-(a*xStart);          // we know y = ax+b
                }
                for(y=yStart; y <= yStop; y++){
                    if(overFlow)
                        x=xStart;
                    else
                        x=(int)((y-b)/a);
                    /*if(x==791 && y==18903){
                        x++; x--;
                    }*/
                    if(x>xLimLeft && x<xLimRight){
                        fseek (output, (int)(y*vaParameters.getPxlPerLine()+(x-xLimLeft))*3+sizeof(vaDataHeader), SEEK_SET);
                        fwrite(RGBoutter,1,3,output);
                    }
                }
            }
        }       
        completeIterator++; 
    }
    
    fclose(output);
}

