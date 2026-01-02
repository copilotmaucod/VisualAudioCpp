/*-----------------------------------------------------------------------------
 BDRSsound.h

 Lionel Seydoux
 Version 1.0
 created: 2007 Fribourg
 last modified: 30.01.08

 Functions: contain the chained object for final sound and the final sound
            loading and interpolation before wav file creation.
------------------------------------------------------------------------------*/

#ifndef BDRSSOUND_H_
#define BDRSSOUND_H_

#include "BDRSTraceCollection.h"




class       BDRScompleteTrace;                      
typedef     BDRScompleteTrace* pBDRScompleteTrace;
typedef     list <pBDRScompleteTrace>        CompleteTraceListType;
typedef     CompleteTraceListType::iterator  CompleteTraceIteratorType;


class bdrsSound;
typedef bdrsSound* pBDRSsound;


class BDRScompleteTrace{
private:
    //parms
    pBDRStrace          trace;    
    pBDRScompleteTrace  prevTrace;      //pointer to previous trace
    pBDRScompleteTrace  nextTrace;      //pointer to next trace
    //int                 hushToPrev;   //nb of hush sample to add to Prev trace
    //int                 hushToNext;   //nb of hush sample to add to Next trace
    
    bool                hasBeenParsed;               //when object is complete
    
public:
    //constructor / destructor
    BDRScompleteTrace();
    ~BDRScompleteTrace();
    
    //methods
    pBDRStrace         getTrace()                  {return trace;};
    void               setTrace(pBDRStrace t)  {trace = t;};
    pBDRScompleteTrace getPrevTrace()                   {return prevTrace;};
    void               setPrevTrace(pBDRScompleteTrace trace)
                                                        {prevTrace = trace;};
    pBDRScompleteTrace getNextTrace()                   {return nextTrace;};
    void               setNextTrace(pBDRScompleteTrace trace)
                                                        {nextTrace = trace;};
    bool               traceHasBeenParsed(){return hasBeenParsed;};
    void               setTraceAsParsed(bool b){hasBeenParsed = b;};
};



class bdrsSound{
private:
    int nbOfSamples;
    int songNb;
    double meanTraceWidth;
    //control parms
    double offsetCompensation;
    double lastInnerStopPos;
    double lastOuterStopPos;
    //sound storage
    edgePosition_t*     extract_val;        //  extracted edges combination
    edgePosition_t*     edge_topExtern;     //  extracted extern edge 
    edgePosition_t*     edge_topIntern;     //  extracted top intern edge 
    edgePosition_t*     edge_bottomExtern;  //  extracted bottom extern edge 
    edgePosition_t*     edge_bottomIntern;  //  extracted bottom intern edge
    
public:   
    bdrsSound();
    bdrsSound(int _nbOfSamples, double _meanTraceWidth, int _songNb);
    ~bdrsSound();
    void    freeEdges();
    void    putTracesTogether(pBDRScompleteTrace firstTrace,
                              vaSoundTable *pSoundData);
    void    extractSound(pBDRScompleteTrace firstTrace);
    int     loadBinaryTraces(pBDRScompleteTrace trace, int bufferIdx);
    void    loadBinaryTrace(int bufferIdx, int count, FILE *traceFile1,
                            TraceSide side, int ringNb);
    FILE*   openFile(int traceID, TraceSide side);
    void            interpolate();
    int             getNbOfSamples(){return nbOfSamples;};
    edgePosition_t* getExtractedValues(){return extract_val;};
    edgePosition_t* getTopExtern(){return edge_topExtern;};
    edgePosition_t* getTopIntern(){return edge_topIntern;};
    edgePosition_t* getBottomExtern(){return edge_bottomExtern;};
    edgePosition_t* getBottomIntern(){return edge_bottomIntern;};
};









#endif /*BDRSSOUND_H_*/
