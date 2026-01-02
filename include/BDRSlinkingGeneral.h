/*-----------------------------------------------------------------------------
 BDRSlinkingGeneral.cpp

 Lionel Seydoux
 Version 1.0
 created: 2007 Fribourg
 last modified: 31.01.08

 Functions: algorithms of linking
------------------------------------------------------------------------------*/
#ifndef BDRSLINKINGGENERAL_H_
#define BDRSLINKINGGENERAL_H_


#include "BDRSTraceCollection.h"
#include "BDRSsound.h"



static const int bdrsMAX_NBOFTRACES_PER_CHUNK = 1000;   // ~40rings * 22traces
static const int bdrsMAX_NBOFZONES_PER_CHUNK = 100;     // arbitrary
static const int bdrsMAX_CHUNK_LINK_CTRL_NODES = 100;   // arbitrary
static const int bdrsMIN_TRACES_FOR_SCORE = 3;

//declaration of the type FRONTIER
class BDRSfrontier;
typedef BDRSfrontier* pBDRSfrontier;

//declaration of the type FRONTIER LIST
typedef     list <pBDRSfrontier>        FrontierListType;
typedef     FrontierListType::iterator  FrontierListIteratorType;

//declaration of the type FRONTIER QUEUE
typedef     list <pBDRStrace>  FrontierQueueType;
typedef     FrontierQueueType::iterator FrontierQueueIteratorType;

//declaration of the type FRONTIER BORDER
typedef struct{
    int start;
    int stop;
} FrontierBorder;
typedef     FrontierBorder* pFrontierBorder;

//declaration of the type FRONTIER BORDER LIST
typedef     list <pFrontierBorder>   FrontierBorderList;
typedef     FrontierBorderList::iterator FrontierBorderListIteratorType;

//declaration of the type CHUNKLINKING
typedef struct{
    bool    exists;
    int     shifting;
    double  reliability;
    bool    isNotTopBottomLimit;
    int     moreOnTheTopZone;
    int     offsetIntoZone;
} ChunkLinking;

typedef struct{
    int zoneNb;
    int topToBottomShift;
} Zone;


//declaration of the type FRONTIER COUPLE
typedef struct{
    pBDRSfrontier   topFrontier;
    pBDRSfrontier   bottomFrontier;
    double          reliability;
    int             relShifting;
    int             absShifting;
    int             commonLength;
    int             bottomStartIdx;
    int             bottomStopIdx;
    int             topStartIdx;
    int             topStopIdx;
    bool            isTopBottomFrontier;
} FrontierCouple;
typedef     FrontierCouple* pFrontierCouple;

//declaration of the type FRONTIER COUPE LIST
typedef     vector <pFrontierCouple>   FrontierCoupleListType;
typedef     FrontierCoupleListType::iterator FrontierCoupleListIteratorType;

typedef struct{
    double score;
    int shifting;
} Matching;

typedef struct{
    int                 startPos;
    pFrontierCouple     couple;
    bool                isOver;
} ChunkLinkCtrl;

typedef list <ChunkLinkCtrl*> ChunkLinkCtrlList;
typedef ChunkLinkCtrlList::iterator ChunkLinkCtrlListIterator;


typedef struct{
    pBDRScompleteTrace  firstTrace;
    pBDRScompleteTrace  lastTrace;
    int                 startIdx[2];
    int                 stopIdx[2];
    int                 nbSegments;
    double              *leftBorder;
    double              *rightBorder;
    double              meanXCoord;
    bool                isValid;
} PieceOfSong;





///////////////////////////////////////////////////////////////////////////////
// RemainingLinks class
///////////////////////////////////////////////////////////////////////////////
class RemainingLinks{
private:
    int                 nb;
    pBDRStrace          *traces;
    int                 startIdx;
    pBDRSfrontier       frontier;
    RemainingLinks      *closestRemainingLink;
    double              minDist;
    
public:
//constructor - destructor
    RemainingLinks();
    ~RemainingLinks();
    
//methods
int             getNb(){return nb;};
pBDRStrace      getTrace(int i){return traces[i];};
int             getStartIdx(){return startIdx;};
pBDRSfrontier   getFrontier(){return frontier;};
RemainingLinks* getClosestRemainingLink(){return closestRemainingLink;};
double          getMinDist(){return minDist;};

void            setNb(int n){nb = n;};
void            setTracesPtr(pBDRStrace *ptr){traces = ptr;};
void            setStartIdx(int i){startIdx = i;};
void            setFrontier(pBDRSfrontier f){frontier = f;};
void            setClosestRemainingLink(RemainingLinks* l)
                                                    {closestRemainingLink = l;};
void            setMinDist(double d){minDist = d;};

};


typedef list <RemainingLinks*> RemainingLinksList;
typedef RemainingLinksList::iterator RemainingLinksListIterator;















///////////////////////////////////////////////////////////////////////////////
// BDRSfrontier class
///////////////////////////////////////////////////////////////////////////////
class BDRSfrontier{
private:    
    pBDRStrace          traces[bdrsMAX_NBOFTRACES_PER_CHUNK];
    double              stdDev[bdrsMAX_NBOFTRACES_PER_CHUNK];
    int                 xTime[bdrsMAX_NBOFTRACES_PER_CHUNK];
    int                 yTime[bdrsMAX_NBOFTRACES_PER_CHUNK];
    bool                isLinked[bdrsMAX_NBOFTRACES_PER_CHUNK];
    int                 nbOfTraces;
    int                 chunkNb;
    Zone                zones[bdrsMAX_NBOFZONES_PER_CHUNK];
    int                 nbOfZones;
    TraceSide           side;
    
    FrontierBorderList  *bordersToTest;
    int                 nbOfBordersToTest;

    pBDRSfrontier       closestFrontier;
    double              minDist;
    bool                isAlreadyCombined;
    int                 startIdx;
    int                 stopIdx;
    int                 startPos;
    int                 stopPos;
    FrontierBorder      border;
    ChunkLinkCtrlList   chunkLinkCtrl;
    
    
public:    
//Constructor / destructor
    BDRSfrontier(pBDRStrace trace, TraceSide side);
    ~BDRSfrontier();
    
//methods
void                addTraceToFrontier(pBDRStrace trace, TraceSide side);
int                 getNbOfTraces(){return nbOfTraces;};
TraceSide           getSide(){return side;};
pBDRStrace          getTrace(int i){return traces[i];};
pBDRStrace*         getTraceAddress(int i){return &(traces[i]);};
int                 getXTime(int i){return xTime[i];};
int                 getYTime(int i){return yTime[i];};
double              getStdDev(int i){return stdDev[i];};
FrontierBorderList* getBorders(){return bordersToTest;};
void                addBorders(int start, int stop);
int                 getNbOfBorders(){return nbOfBordersToTest;};
void                setNbOfBorders(int val){nbOfBordersToTest = val;};
void                incNbOfBorders(){nbOfBordersToTest++;};
void                decNbOfBorders(){nbOfBordersToTest--;};
int                 getChunkNb(){return chunkNb;};
int                 getNbOfZones(){return nbOfZones;};
void                addZone(Zone z){zones[nbOfZones] = z; nbOfZones++;};
Zone                getZone(int i){return zones[i];};
bool                isAlreadyLinked(int i){return isLinked[i];};
void                setAsLinked(int i){isLinked[i] = true;};
//chunk link control
void                initChunkLinkCtrl();
void                addChunkLink(pFrontierCouple couple, int pos);
void                setLinkAsOver(pFrontierCouple couple);
bool                isLinkable(pFrontierCouple couple);
pBDRSfrontier       getClosestFrontier(){return closestFrontier;};
void                setClosestFrontier(pBDRSfrontier f){closestFrontier = f;}; 
bool                isCombined(){return isAlreadyCombined;};
void                setAsCombined(){isAlreadyCombined = true;};
double              getMinimumDist(){return minDist;};
void                setMinimumDist(double d){minDist = d;};
int                 getStartIdx(){return startIdx;};
void                setStartIdx(int i){startIdx = i;};
int                 getStopIdx(){return stopIdx;};
void                setStopIdx(int i){stopIdx = i;};
int                 getStartPos(){return startPos;};
void                setStartPos(int i){startPos = i;};
int                 getStopPos(){return stopPos;};
void                setStopPos(int i){stopPos = i;};
FrontierBorder      getBorder(){return border;};
void                setBorder(FrontierBorder b){border = b;};
};

class BDRSshiftingTable;









///////////////////////////////////////////////////////////////////////////////
// BDRSfrontierParser class
///////////////////////////////////////////////////////////////////////////////
class BDRSfrontierParser{
private:  
FrontierListType            *frontierList;
bool                        isFirstTopFrontierOfChunk;
bool                        isFirstBottomFrontierOfChunk;
FrontierListIteratorType    firstTopFrontierOfChunk;
FrontierListIteratorType    lastTopFrontierOfChunk;
FrontierListIteratorType    firstBottomFrontierOfChunk;
FrontierListIteratorType    lastBottomFrontierOfChunk;
Zone                        lastZone;
BDRSshiftingTable           *shiftingTable;

BDRStraceListType           *tracesList;
FrontierCoupleListType      frontiersToLink;
int                         nbOfChunks;
int                         nbOfRings;
int                         nbOfCouples;

CompleteTraceListType       completeTracesList;
pBDRScompleteTrace          startOfSong;
int                         nbOfCompleteTrace;
bool                        noGUIneed;

unsigned char               chunk1List[bdrsMAX_CHUNK_LINK_CTRL_NODES];
unsigned char               chunk2List[bdrsMAX_CHUNK_LINK_CTRL_NODES];
//double                      lowLimit[bdrsMAX_CHUNK_LINK_CTRL_NODES];
//double                      highLimit[bdrsMAX_CHUNK_LINK_CTRL_NODES];
bool                        coupleIsOver[bdrsMAX_CHUNK_LINK_CTRL_NODES];
int                         nbDoubloon;

public:

//Constructor / Destructor
BDRSfrontierParser(BDRStraceListType   *tracesList,   //BAPST: removed BDRSfrontierParser::
                   int nbOfChunks, int nbOfRings);
~BDRSfrontierParser();

//public Methods
void                extractFrontiers();
void                combineFrontiers(bool autoDetectWayOfReading,
                                     bool readFromCenterToBorder);
bool                linkTheFrontiers();
bool                initSoundProcessing(vaSoundTable *pSoundData,
                                        bool otherWayAlreadyTested);
pBDRScompleteTrace  getStartOfSong(){return startOfSong;};

private:
//private Methods
void    findChunkZones();
void    startFrontier(pBDRStrace trace, FrontierListType *list,
                      TraceSide side, FrontierQueueType *frontierQueue);
void    scanTraces(pBDRSfrontier frontier, pBDRStrace trace, 
                   TraceSide side, FrontierQueueType *frontierQueue);
int     findNearestInnerNeighbours(pBDRStrace trace, TraceSide side);
int     findNearestOuterNeighbours(pBDRStrace trace, TraceSide side);
int     findNearestOutterNeighboursOfInnerNeighbour(pBDRStrace trace, 
                                                    TraceSide side);
bool    findMinimumDist(pBDRSfrontier f1, pBDRSfrontier f2, bool allCombined);
bool    findMinimumDist2(pBDRSfrontier f1, pBDRSfrontier f2,bool isCloseRecord);
bool    applyCombining(pBDRSfrontier f, bool allCombined, bool isCloseRecord);
bool    correctBorders(pBDRSfrontier f);
FrontierCouple*   createFrontierCouple(pBDRSfrontier f1, pBDRSfrontier f2,
                                       int f1startIdx, int f1stopIdx,
                                       int f2startIdx, int f2stopIdx,
                                       int startPos, int stopPos,
                                       bool isTopBottom);
bool    thereIsNoOtherChunkBetween(pBDRSfrontier f1, pBDRSfrontier f2,
                                   int i, int j);
void    changeBorders(pBDRSfrontier f, int startPos, int stopPos);
bool    callGUI();
void    saveDataForGUI(char *filename, BDRSshiftingTable *shiftingTable);
void    saveImageForGUI(int *minX, int maxX, int *minY, int maxY, char *imName,
                        bool isTopBottom);
int     bestMatching(pFrontierCouple couple);
void 	shiftTopFrontier(pFrontierCouple couple, Matching *match, int nbTraces, int maxShift);
void 	shiftBottomFrontier(pFrontierCouple couple, Matching *match, int nbTraces, int maxShift);
TraceSide defineFrontierToShift(pFrontierCouple couple, int maxShift);

double  calculateScore(double sigma1, double sigma2);
bool    linkTheChunks(pFrontierCouple couple, int shift);
void    createNewCompleteTrace(pBDRStrace topTrace, pBDRStrace bottomTrace);
void    detectWayOfReading();
void    detectAndCorrectMissingSoundPieces();
void    findMinDistancesBetweenMissingSoundPieces(RemainingLinksList *topList,
                                                RemainingLinksList *bottomList);
bool    correctMissingSoundPieces(RemainingLinksList *topList,
                                  RemainingLinksList *bottomList);
void    closeRecord();
void    findSimilarTopBottomChunks();
int     findFrontiersFromChunk(int chunkNb, TraceSide side,
                               FrontierListIteratorType *Fitr,
                               FrontierListIteratorType *Litr);
bool    wayOfReadingIsCorrect(int nbOfFirstTraces,
                              pBDRScompleteTrace *firstTraces);
void    lookForFirstAndLastTraces(pBDRScompleteTrace *firstTraces,
                                  pBDRScompleteTrace *lastTraces,
                                  int *nbOfTraces, int *nbOfSamples,
                                  int *nbOfFirstTraces);
int     removeInvalidPiecesOfSong(PieceOfSong **p, int nb);
void    reorderPiecesOfSong(PieceOfSong **p, int nb);
void    loadStartBorder(PieceOfSong* p, pBDRScompleteTrace trace);
void    loadStopBorder(PieceOfSong* p, pBDRScompleteTrace trace);

private:
bool    initFunction(double xStart, double xStop,
                     double yStart, double yStop,
                     double *a, double *b);
void    applyFunction(int yStart, int yStop, double xIfOverflow,
                      double a, double b, bool overFlow, double *buf);

void    freeFrontiersList();
void    freeFrontiersCouplesList();
void    freeCompleteTracesList();


//DEBUG method
void    displayFrontiers(int ringNb, TraceSide side);
void    displayConnections(int ringNb);
};


bool    sortAccordingToCommonLength(pFrontierCouple obj1, pFrontierCouple obj2);
bool    sortAccordingToReliability(pFrontierCouple obj1, pFrontierCouple obj2);
bool    sortAccordingToScore(Matching obj1, Matching obj2);
bool    sortAccordingToXcoordinate(PieceOfSong *obj1, PieceOfSong *obj2);






///////////////////////////////////////////////////////////////////////////////
// BDRSshiftingTable class
///////////////////////////////////////////////////////////////////////////////
/*****************************************************************************
                     

                toZone nb
                    |
                    V
  fromZone nb -->    ¦ 0 ¦ 1 ¦ 2 ¦ 3 ¦...¦ n 
                   ---------------------------
                    0 ¦   ¦   ¦   ¦   ¦   ¦   
                   ---------------------------
                    1 ¦   ¦   ¦   ¦   ¦   ¦   
                   ---------------------------
                    2 ¦   ¦   ¦   ¦   ¦   ¦   
                   ---------------------------
                    3 ¦   ¦   ¦   ¦   ¦   ¦   
                   ---------------------------
                   ...¦   ¦   ¦   ¦   ¦   ¦   
                   ---------------------------
                    n ¦   ¦   ¦   ¦   ¦   ¦   
                   ---------------------------


******************************************************************************/

class BDRSshiftingTable{
private:  
ChunkLinking            *table;
int                     size;
int                     length;

//path control parms
bool                    *hasBeenChecked;
bool                    shiftingIsFound;
int                     finalZone;

//bool                    debug;

public:

//Constructor / Destructor
BDRSshiftingTable(int nb);  //BAPST: removed BDRSshiftingTable::
~BDRSshiftingTable();

//public methods
bool    pathExists(int fromChunk, int toChunk);
int     shiftingBetweenZones(int fromChunk, int toChunk);
int     correctShift(int fromZone, int toZone, int offset);
void    setOffsetIntoZone(Zone z);
void    resetPathControl(int toZone);
void    fillShiftingTable(FrontierCoupleListType *couplesList);
void    modifyShiftingTable(FILE *file);

private:
//private methods
void    setLinking(int fromZone, int toZone, int shift, double reliable,
                   bool isTopBottomLimit);
int     shiftingBetweenZones(int fromZone, int toZone,
                             int offset, bool goToBottom, bool isFirst);
bool    chunkHasBeenChecked(int i){return hasBeenChecked[i];};
};




#endif /*BDRSLINKINGGENERAL_H_*/
