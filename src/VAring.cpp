/*-----------------------------------------------------------------------------
 VAring.cpp

 Lionel Seydoux
 Version 1.0
 created: 2007 Fribourg
 last modified: 30.01.08

 Functions: main module to extract traces.
------------------------------------------------------------------------------*/

#include "VAring.h"
#include "wavAccess.h"
#include "corruptedPixelMap.h"
#include "VAtrace.h"
#include <opencv/cv.h>
#include <opencv/cxcore.h>
#include "va_last_h.h"  //BAPST
#include <math.h> //MARIOTTI: for pow
#include <iostream>

#define vaBINPATH "RingProcessing/Images/Binarized"

static const int bdrsMAXINTERSECTION=500;
static const int bdrsMINSPACING=3;
static const int bdrsSPACING=3;
static const int bdrsINITBACKUPDIST=-1;
static const int bdrsNB_FIRSTLINE_TO_TEST=30;
//static const int bdrsNB_NB_BINS = 51;
static const double BDRS_SMALL_MARGIN = 48;
static const double BDRS_BIG_MARGIN = 100;

edgePosition_t  VA_ring::endOfLastRing[4];

static vaCameraImageTyp bufferColor[402700000]; //magic number

/******************************************************************************
 * Constructor:
 *****************************************************************************/
VA_ring::VA_ring(void)
{
    prForwInformation = new vaForwardInfo();
    //lionel removed because not used any longer
    if(vaParameters.getDiscMayBeCut() && !vaParameters.getDiscIsShrunk()){
        traceSaver[0].initTraceFile("Trace saver test");    // DEBUG!!!!
    }

    VA_ring::endOfLastRing[topExternEdge]=0;    
    VA_ring::endOfLastRing[topInternEdge]=0;    
    VA_ring::endOfLastRing[bottomExternEdge]=0; 
    VA_ring::endOfLastRing[bottomInternEdge]=0;
}

//TODO: memory leak because of initVars call
VA_ring::VA_ring(acquiredRing *acquiredData)
{
	prForwInformation = new vaForwardInfo();
	//lionel removed because not used any longer
	if(vaParameters.getDiscMayBeCut() && !vaParameters.getDiscIsShrunk()){
		traceSaver[0].initTraceFile("Trace saver test");    // DEBUG!!!!
	}

	VA_ring::endOfLastRing[topExternEdge]=0;
	VA_ring::endOfLastRing[topInternEdge]=0;
	VA_ring::endOfLastRing[bottomExternEdge]=0;
	VA_ring::endOfLastRing[bottomInternEdge]=0;

	initVars(acquiredData);
}

/******************************************************************************
 * Destructor:
 *****************************************************************************/
VA_ring::~VA_ring(void)
{
    if(vaParameters.getDiscIsCut()){        // DEBUG!!!!
        if(vaParameters.getDiscIsShrunk()){
            for(int i=0; i<vaParameters.getNbOfChunks(); i++){
                traceSaver[i].loadTraceFile();      // DEBUG!!!!
            }
        }
        else
            traceSaver[0].loadTraceFile();      // DEBUG!!!!
    }

    delete prForwInformation;
}





/****************************************************************************
* function setprForwInformation()
* defines the "prForwInformation" var with the one given in parameter
* 
*****************************************************************************/
void VA_ring::setprForwInformation(vaForwardInfo* newForwInformation){
    memcpy(prForwInformation, newForwInformation, sizeof(vaForwardInfo));
}

/*************************************************************
* function extractSound()
* extracts the sound from a ring
* 
**************************************************************/
bool VA_ring::extractSound(acquiredRing *acquiredData){
    bool foundTraces=false;
    acquiredRing* secondPassAcquiredRing=NULL;
    //lionel added for compatibility with BDRS.
    //All "traceCollection" became "traceCollection[0]"
    traceCollection = new VA_traceCollection[1];
    traceSaver = new VA_traceInOut[1];
    
    if(vaParameters.UseSecondPassBinarization())
    {
        secondPassAcquiredRing=acquiredData->get2ndPassRing();
        segment2ndPass=initSegmentTool(secondPassAcquiredRing,
                                       vaParameters.getSegmentationMode());
    }
    acquiredData->init();

    traceCollection[0].initRing();
    initVars(acquiredData);
    
    printf("\r\t\t\t\t\t\t\r--- Ring %i ---\n", vaParameters.getRingNumber());
    fflush(stdout);

    vaLog.PrintTitleWithRingNo("Processing");
    vaLog.PrintEmptyLine();

    if(vaParameters.UseSecondPassBinarization())
    {
        parseImageIn2passes();
    }
    else
        parseImage();

    // close ring
    traceCollection[0].closeRing();
    copima.freeMemory();

    large_index_t nb_samples=0;
    if(vaParameters.getDiscIsCut()){
        traceCollection[0].removeShortCutTraces();
        int nbOfSavedTraces=traceCollection[0].saveTraces(traceSaver[0]);
        vaLog.PrintMsgWithID(Warning_RingIsCutID_6, nbOfSavedTraces);
        printf("Ring is cut: %i traces saved\n", nbOfSavedTraces);
        fflush(stdout);
        if((vaParameters.saveRingsWithEdges()==alwaysSaveRingsWithEdges ||
              (vaParameters.saveRingsWithEdges()==saveRingsWithEdgesWhenErrors 
                    && vaLog.getTotalErrorsPerRing()>0))){
            if(vaParameters.UseSecondPassBinarization()){
                secondPassAcquiredRing->saveRingWithEdges(traceCollection[0]);
            }
            else{
                acquiredData->saveRingWithEdges(traceCollection[0]);
            }
        }
    }
    else{
        if (traceCollection[0].getNumberOfUsableTraces()<1){
            setFwdInfo(false);
            vaLog.PrintMsgWithID(Warning_NoTraceFoundID_7);
        }
        else{
            if(vaParameters.isStartRing()){
                vaLog.PrintEmptyLine();
                vaLog.PrintTitle("Initialize way of reading and traces");
                setWayOfReading();
                if(vaParameters.automaticallyDetectNbOfTraces()){
                    setNbOfTracesPerGroove();
                }
                vaLog.PrintEmptyLine();
            }

            if(vaParameters.automaticallyDetectNbOfTraces()){
                traceCollection[0].LinkageOf2TracesGroove_UseWholeFile();
            }
            // remove cut, invalid and single traces from the valid trace list
            traceCollection[0].removeUnusableTraces();
            if (traceCollection[0].getNumberOfUsableTraces()<1){
                setFwdInfo(false);
                vaLog.PrintMsgWithID(Warning_NoTraceFoundID_7);
            }
            else{
                nb_samples=nb_line*traceCollection[0].getNumberOfUsableTraces();
                if(!vaParameters.hasOneTracePerGroove())
                    nb_samples=nb_samples/2;

                PutTracesTogether(nb_samples);

                if(!vaParameters.hasOneTracePerGroove() && 
                vaParameters.useOnlyBottomEdges()){
                    traceCorrector.traceCorrection(edge_bottomExtern, 
                                                edge_bottomIntern,
                                                nb_samples);
                }
                else{
                    if(!vaParameters.hasOneTracePerGroove() &&
                       !vaParameters.useOnlyTopEdges()){                
                        traceCorrector.traceCorrection(edge_topExtern, 
                                                edge_topIntern,
                                                edge_bottomExtern, 
                                                edge_bottomIntern,
                                                nb_samples);                    
                    }
                    else{
                        traceCorrector.traceCorrection(edge_topExtern, 
                                                edge_topIntern,
                                                nb_samples);
                    }
                }

                if(vaParameters.isStereo())
                    extract_val=new edgePosition_t[2*nb_samples];
                else
                    extract_val=new edgePosition_t[nb_samples];
                computeMeanTrace(nb_samples);
                if(vaParameters.getRunningMode()!=vaProcessDiscFromFiles)
                    setFwdInfo(true);
                defineEndOfRingValues(nb_samples);
                foundTraces=true;
            }
        }
        writeWav();
    }

    if(nb_samples>0 &&
       (vaParameters.saveRingsWithEdges() == alwaysSaveRingsWithEdges ||
       (vaParameters.saveRingsWithEdges() == saveRingsWithEdgesWhenErrors &&
        vaLog.getTotalErrorsPerRing()>0)))
    {
        if(traceCollection[0].getNumberOfUsableTraces()>0)
        {
            if(vaParameters.UseSecondPassBinarization())
            {
                secondPassAcquiredRing->saveRingWithEdges(nb_samples,
                                                          extract_val,
                                                          edge_topExtern,
                                                          edge_topIntern,
                                                          edge_bottomExtern,
                                                          edge_bottomIntern);
            }
            else
            {
                acquiredData->saveRingWithEdges(nb_samples,
                                                extract_val,
                                                edge_topExtern,
                                                edge_topIntern,
                                                edge_bottomExtern,
                                                edge_bottomIntern);
            }
        }
    }
        
    if(vaParameters.UseSecondPassBinarization())
    {
        delete(secondPassAcquiredRing);
    }
    freeMemory();

    vaLog.EndRingCounters();
    writeStats(traceCorrector);

    traceCollection[0].closeCollection();
    //lionel added for compatibility with BDRS
    delete [] traceCollection;
    return foundTraces;
}



/*****************************************************
* DefineEndOfRingValues: keeps the previous end of ring 
* for possible correction at the beginning of the next ring
*
* Must be called after setFwdInfo in order to have a value 
* defined for prForwInformation->uiPxlForward
*
* Must be called after the correction in order to have a value 
* defined at each sampling time
* The way of reading must be already defined!
* 
****************************************************/
void VA_ring::defineEndOfRingValues(large_index_t nb_samples)
{
    large_index_t endOfRingIndex=nb_samples-1;
    int iIncrementValue=-prForwInformation->uiPxlForward;

    if(vaParameters.readFromInnerToOuter())
        endOfRingIndex=0;

    if(traceCollection[0].getNumberOfTraces()>0 && !vaParameters.getDiscIsCut())
    {
        VA_ring::endOfLastRing[topExternEdge] = edge_topExtern[endOfRingIndex] +
                                                iIncrementValue;
        VA_ring::endOfLastRing[topInternEdge] = edge_topIntern[endOfRingIndex] +
                                                iIncrementValue;
        if(!vaParameters.hasOneTracePerGroove())
        {
            VA_ring::endOfLastRing[bottomExternEdge] =
                                              edge_bottomExtern[endOfRingIndex]+
                                              iIncrementValue;  
            VA_ring::endOfLastRing[bottomInternEdge] =
                                              edge_bottomIntern[endOfRingIndex]+
                                              iIncrementValue;
        }
        //  check values
        if(VA_ring::endOfLastRing[topExternEdge]<0 ||
           VA_ring::endOfLastRing[topInternEdge]<0 ||
           (!vaParameters.hasOneTracePerGroove() &&
           (VA_ring::endOfLastRing[bottomExternEdge]<0 ||
           VA_ring::endOfLastRing[bottomInternEdge]<0)))
            vaLog.PrintMsgWithID(Error_BadRingOffsetID_162,
                                 prForwInformation->uiPxlForward, 
                                 vaParameters.getRingNumber()-1,
                                 vaParameters.getRingNumber());
    }
}

edgePosition_t VA_ring::getLastRingValue(vaTypeOfEdge indexValue)
{
    return VA_ring::endOfLastRing[indexValue];
}



/*************************************************************
* function initVars()
* Initialization of the variables for image processing
* 
**************************************************************/

void VA_ring::initVars(acquiredRing *acquiredData)
{
    tab_segmented_line = allocateSt_line_info();

    start = clock();

    nb_line =(large_index_t) acquiredData->getNbOfLines();
    nb_Col = (small_index_t) acquiredData->getNbOfColumns();

    // sampling frequency 
    f_echant = (large_index_t)(acquiredData->getNbOfLines()*
                               vaParameters.getRPM()/60.0);

    // access path
    strcpy(bin_im_path,vaParameters.projectPath());
    //strcat(bin_im_path,"/");
    strcat(bin_im_path,vaBINPATH);

    segmentTool= initSegmentTool(acquiredData,
                                 vaParameters.getSegmentationMode());
}



/*************************************************************
* function initSegmentTool()
* Initialize the segmentTool for the given AcquiredRing
* 
**************************************************************/
segmentor* VA_ring::initSegmentTool(acquiredRing *acquiredData,
                                    vaSegmentationModes localSegmentMode)
{
    // create the correct segmentTool object
    vaLog.Print(vaDebug, "Edge Detection Method: %i\n", localSegmentMode);
    switch(localSegmentMode)
    {
        case vaSeuilLocal01:
                return new segment_seuilLocal(acquiredData, 0.1f);
                break;

        case vaSeuilLocal03: 
                return new segment_seuilLocal(acquiredData, 0.3f);
                break;

        case vaSeuilLocal04: 
                return new segment_seuilLocal(acquiredData, 0.4f);
                break;

        case vaGrooveModelLSQMiddleDeriv5: 
                return new segment_grooveModelLSQ(acquiredData,5,10,0.8f,true);
                break;

        case vaGrooveModelLSQMiddleDeriv10: 
                return new segment_grooveModelLSQ(acquiredData,10,10,0.9f,true);
                break;

        case vaGrooveModelAdaptive01: 
                return new segment_grooveModelLocalThreshold(acquiredData,0.1f);
                break;
        
        //default
        case vaGrooveModelAdaptive02: 
                return new segment_grooveModelLocalThreshold(acquiredData,0.2f);
                break;

        case vaGrooveModelAdaptive03: 
                return new segment_grooveModelLocalThreshold(acquiredData,0.3f);
                break;

        case vaGrooveModelAdaptive04: 
                return new segment_grooveModelLocalThreshold(acquiredData,0.4f);
                break;

        case vaBox20Pix:        // 20 pixel width
                return new segment_adaptive(acquiredData,20);
                break;

        case vaBox50Pix:        // 50 pixel width
                return new segment_adaptive(acquiredData,80);
                break;

        case vaBox50Percent:        // 50% of average trace size
                return new segment_adaptive(acquiredData,0.5f);
                break;

        case vaBox80Percent:        // 80% of average trace size
                return new segment_adaptive(acquiredData,0.8f);
                break;
                
        case vaSeuilLocal02: 
        default:    // local threshold
                return new segment_seuilLocal(acquiredData, 0.2f);
    }
}

/*************************************************************************************
* Reconstruct the traces positions line by line.
*
* MARIOTTI: When trace finder centering mode is onBestLine the parsing begins from the
* best line found and goes back to line 0. The traces positions reconstructed at
* line 0 are then used as initialization for the "real parsing".
**************************************************************************************/
void VA_ring::parseImage()
{   
    vaLog.Print(vaDebug, "¦[    Edge Detection                           ]¦\n");

    short sNbOfEmptyLines = 0;
    short sNum_traces = 0;
    int maxStepNo=10;       // used to display percentage
    large_index_t bestLine;
    large_index_t current_line=0;
    large_index_t stepSize=vaParameters.getTheoreticalLinesPerRing()/maxStepNo;
    large_index_t nextStep=vaParameters.getLinesPerRing()-maxStepNo*stepSize;
    // do not init nextStep with 0, otherwise, we may loose lines due to the
    //rounding of stepSize
    int stepNo;

    switch(vaParameters.getTraceFinderCenteringMode()) {
    case onLineZero:
        segmentTool->segmentInitialLine(*tab_segmented_line,0,
                                     vaParameters.getNbOfLinesForTraceFinder());
        break;
    case onLineNbOfLinesForTraceFinder:
        segmentTool->segmentInitialLine(*tab_segmented_line,
                                     vaParameters.getNbOfLinesForTraceFinder(),
                                     vaParameters.getNbOfLinesForTraceFinder());
        break;
    default:
    	bestLine = computeBestInitLine();
    	computeBackwardsSegmentedInitLine(	*tab_segmented_line,
    										bestLine,
    										vaParameters.getNbOfLinesForTraceFinder());
    	break;
    }

    traceCollection[0].initTraces(tab_segmented_line, 0);

    if(traceCollection[0].getNumberOfTraces()<1)
    {       
        vaLog.PrintMsgWithID(Warning_NoTraceFoundID_7);
        return;
    }
    printf("\r  %i traces found\n", traceCollection[0].getNumberOfTraces());
    fflush(stdout);
    printf("----- Edge Detection:  0 %% ");  fflush(stdout);

    // use the steps to check periodically for linkage and to display
    // percentages on the console
    for(stepNo=maxStepNo-1; stepNo>=0; stepNo--)
    {
        nextStep+=stepSize;
        while(current_line<nextStep){
            sNum_traces=segmentTool->segment(current_line, *tab_segmented_line);
            if(sNum_traces>0)
            {
                copima.setLineIndex(current_line);
                traceCollection[0].dispatchTraces(tab_segmented_line);
            }
            else
            {
                sNbOfEmptyLines++;
                traceCollection[0].setNoPointDetected();
            }
            current_line++;
            traceCollection[0].tracesPostProcessing(current_line);
        }
        printf("\b\b\b\b\b\b %i %% ",maxStepNo*(maxStepNo-stepNo));
        fflush(stdout);
        // to update the 78rpm traces linkage
        if(!vaParameters.hasOneTracePerGroove() &&
           !vaParameters.automaticallyDetectNbOfTraces()){
            traceCollection[0].LinkageOf2TracesGroove();
        }
    }

    if(sNbOfEmptyLines>0)
    {
        vaLog.PrintMsgWithID(Warning_LinesWithoutGrooveID_8, sNbOfEmptyLines);
    }
    vaLog.Print(vaDebug, "¦     End of Edge Detection                     ¦\n");
    printf("\r----- End of Edge Detection"); fflush(stdout);
}



/*************************************************************
* Reconstruct the traces positions line by line.
* The first pass is performed on a mean image.
* The second pass is performed on the acquired image
*
* MARIOTTI: modified parsing order. When trace finder centering mode is onRingCommonBestLine
* the parsing begins from initLine and goes to the final line. When the parsing reaches the
* final line it continues from line 0 and goes to initLine-1.
**************************************************************/
void VA_ring::parseImageIn2passes(){
    vaLog.Print(vaDebug, "¦[    Edge Detection in 2 passes               ]¦\n");

    short sNbOfEmptyLines = 0;
    short sNum_traces = 0;
    int maxStepNo=10;       // used to display percentage
    float fOriginalMemRatio=vaParameters.getTraceMemRatio();
    large_index_t bestLine;
    large_index_t current_line=0;
    large_index_t stepSize=vaParameters.getTheoreticalLinesPerRing()/maxStepNo;
    large_index_t nextStep=vaParameters.getLinesPerRing()-maxStepNo*stepSize;
    int stepNo;
    // do not init nextStep with 0, otherwise, we may loose lines due to the
    // rounding of stepSize

    switch(vaParameters.getTraceFinderCenteringMode()) {
	case onLineZero:
		segmentTool->segmentInitialLine(*tab_segmented_line,0,
									 vaParameters.getNbOfLinesForTraceFinder());
		break;
	case onLineNbOfLinesForTraceFinder:
		segmentTool->segmentInitialLine(*tab_segmented_line,
									 vaParameters.getNbOfLinesForTraceFinder(),
									 vaParameters.getNbOfLinesForTraceFinder());
		break;
	default:
		bestLine = computeBestInitLine();
		computeBackwardsSegmentedInitLine(	*tab_segmented_line,
											bestLine,
											vaParameters.getNbOfLinesForTraceFinder());
		break;
	}

    traceCollection[0].initTraces(tab_segmented_line, 0);

    if(traceCollection[0].getNumberOfTraces()<1)
    {       
        vaLog.PrintMsgWithID(Warning_NoTraceFoundID_7);
        return;
    }
    
    printf("\r  %i traces found\n", traceCollection[0].getNumberOfTraces());
    fflush(stdout);
    printf("----- Edge Detection 1st pass:  0 %% "); fflush(stdout);
    
    // use the steps to check periodically for linkage and to display
    // percentages
    for(stepNo=maxStepNo-1; stepNo>=0; stepNo--){
        nextStep+=stepSize;
        while(current_line<nextStep){
            sNum_traces=segmentTool->segment(current_line, *tab_segmented_line);
            if(sNum_traces>0){
                traceCollection[0].dispatchTraces(tab_segmented_line);
            }
            else{
                sNbOfEmptyLines++;
                traceCollection[0].setNoPointDetected();
            }
            current_line++;
            traceCollection[0].tracesPostProcessing(current_line);
        }
        printf("\b\b\b\b\b\b %i %% ",maxStepNo*(maxStepNo-stepNo));
        fflush(stdout);
        // to update the 78rpm traces linkage
        if(!vaParameters.hasOneTracePerGroove() &&
           !vaParameters.automaticallyDetectNbOfTraces()){  
            traceCollection[0].LinkageOf2TracesGroove();
        }
    }

    // re-initilize before 2nd pass
    printf("\n----- Edge Detection 2nd pass:  0 %% "); fflush(stdout);
    current_line=0;
    sNbOfEmptyLines=0;
    // to use the corresponding parameters and processing
    vaParameters.set2ndPass(true);      
    // to considere only the value extracted in the first pass
    vaParameters.setTraceMemRatio(0);   
    nextStep=vaParameters.getLinesPerRing()-maxStepNo*stepSize;
    traceCollection[0].initRingForSecondPass();

    // use the steps to check periodically for linkage and to display percentage
    for(stepNo=maxStepNo-1; stepNo>=0; stepNo--)
    {
        nextStep+=stepSize;
        while(current_line<nextStep){
            sNum_traces=segment2ndPass->segment(current_line,
                                                *tab_segmented_line);
            if(sNum_traces>0)
            {
                copima.setLineIndex(current_line);
                traceCollection[0].dispatchTraces(tab_segmented_line);
            }
            else
            {
                sNbOfEmptyLines++;
                traceCollection[0].setNoPointDetected();
            }
            current_line++;
            traceCollection[0].tracesPostProcessing(current_line);
        }
        printf("\b\b\b\b\b\b %i %% ",maxStepNo*(maxStepNo-stepNo));
        fflush(stdout);
        // to update the 78rpm traces linkage
        if(!vaParameters.hasOneTracePerGroove() &&
           !vaParameters.automaticallyDetectNbOfTraces()){  
            traceCollection[0].LinkageOf2TracesGroove();
        }
    }
    vaParameters.setTraceMemRatio(fOriginalMemRatio);
    vaParameters.set2ndPass(false);

    if(sNbOfEmptyLines>0)
    {
        vaLog.PrintMsgWithID(Warning_LinesWithoutGrooveID_8, sNbOfEmptyLines);
    }
    vaLog.Print(vaDebug, "¦     End of Edge Detection                     ¦\n");
    printf("\r----- End of Edge Detection"); fflush(stdout);
}

/****************************************************************************
 * MARIOTTI
 * Evaluates all the initialization lines in the first 10% of the ring
 * and returns the best one.
 * The number of initialization lines to be evaluated is defined by the
 * NbOfInitLinesToBeComputed VA parameter.
 *
 * Return:
 * The best initialization line position.
 ****************************************************************************/
large_index_t VA_ring::computeBestInitLine() {
	int i, bestLineIndex=0;
	int nbInitLines = vaParameters.getNbOfInitLinesToBeComputed();
	large_index_t initPositions[nbInitLines];	//Contains the positions around
												//which are computed the
												//initialization lines
	large_index_t linesPerRing = vaParameters.getLinesPerRing();
	double crtEval, minEval=DBL_MAX; //Used to compute best line position

	for(i=0; i<nbInitLines; i++) {	//Initialize initPositions
		initPositions[i] = linesPerRing/(10*nbInitLines)*(i+1);
	}

	for(i=0; i<nbInitLines; i++) {	//Evaluates all the initialization lines positions
		crtEval = getInitLineEvaluation(initPositions[i]);
		if(crtEval < minEval) {	//Update bestLineIndex
			bestLineIndex = i;
			minEval = crtEval;
		}
	}

	printf("--- Best initialization line: %ld\n", initPositions[bestLineIndex]);

	return initPositions[bestLineIndex];
}

/****************************************************************************
 * MARIOTTI
 * Evaluates the initial line computed at the specified index.
 * The evaluation method is the standard deviation.
 *
 * In:
 * position: the position of the initialization line to be evaluated.
 *
 * Return:
 * The initialization line evaluation.
 *
 * 1. computes the initialization line around initLine.
 * 2. Segment the initialization line.
 * 3. Evaluates the obtained initial traces using their standard deviation.
 ****************************************************************************/
double VA_ring::getInitLineEvaluation(int position) {
	int i;
	double avgWidth = 0;
	double widthSdtDev = 0;
	st_white_pixels whitePixels;

	//Get segmented line
	segmentTool->segmentInitialLine(*tab_segmented_line,
										position,
										vaParameters.getNbOfLinesForTraceFinder());

	//Compute traces average width
	for(i=0; i<tab_segmented_line->nb_white_pixels; i++) {
		whitePixels = tab_segmented_line->p_white_pixels[i];
		avgWidth += whitePixels.stop - whitePixels.start;
	}
	avgWidth /= i;

	//Compute traces width standard deviation (without square root)
	for(i=0; i<tab_segmented_line->nb_white_pixels; i++) {
		whitePixels = tab_segmented_line->p_white_pixels[i];
		widthSdtDev +=  pow(whitePixels.stop-whitePixels.start, 2);
	}

	return widthSdtDev;
}

/**************************************************************************
 * MARIOTTI
 * Given an initial line, parses the ring backwards to the line 0 and returns
 * the computed information about the position of the white zones (traces)
 * at the line 0.
 *
 * In parameters:
 * startIndex: index of the ring where the parsing must begin.
 * nbOfLinesForTraceFinder: number of lines to be used to computed the
 * 							average initial line.
 * Out parameters:
 * segmentedLineZero: contains information about the white zones at line 0.
 **************************************************************************/
void VA_ring::computeBackwardsSegmentedInitLine (	st_line_info &result,
													large_index_t startIndex,
													int nbOfLinesForTraceFinder) {
	int i, j, numTraces;
	st_line_info &segmentedLine = *allocateSt_line_info();
	VA_traceCollection traces;
	VA_trace *trace;

	printf("--- Computing initial traces positions:");
	printf(" backwards parsing from line %ld", startIndex);
	fflush(stdout);

	//Segment initial line at index startIndex and initialize trace positions
	segmentTool->segmentInitialLine(	segmentedLine,
										startIndex,
										nbOfLinesForTraceFinder);
	traces.initRing();
	traces.initTraces(&segmentedLine, 0);

	//Parse ring from startIndex to 0
	for(i=startIndex, j=1; i>=0; i--, j++) {
		numTraces = segmentTool->segment(i, segmentedLine);
		if(numTraces > 0) {
			traces.dispatchTraces(&segmentedLine);
		}
		else {
			traces.setNoPointDetected();
		}
		traces.tracesPostProcessing(j);
	}

	//Fill result with traces in the collection
	traces.itrStart();
	for(i=0; traces.itrHasMoreElement(); i++) {
		trace = traces.itrGetNextTrace();
		result.p_white_pixels[i].start = trace->getRaisingEdges()[startIndex];
		result.p_white_pixels[i].stop = trace->getFallingEdges()[startIndex];
	}
	result.nb_white_pixels = i;

	//Free memory
	traces.closeCollection();
	delete &segmentedLine;
}


/**************************************************************************
* setFwdInfo: Defines the information for the radial shift between rings
* 
**************************************************************************/
void VA_ring::setFwdInfo(bool foundTraces){
    prForwInformation->uiRingNumber = vaParameters.getRingNumber();
    prForwInformation->bTracesFound = foundTraces;
    if (foundTraces){
        //Si images utilisables
        prForwInformation->uiPxlForward = (int)vaGetMin()/2;
        vaLog.Print(vaInfo, "¦  Offset for next ring:  %i pixels\n",
                    prForwInformation->uiPxlForward);
        if(prForwInformation->uiPxlForward<=0 ||
           prForwInformation->uiPxlForward>=vaParameters.getPxlPerLine()){
            vaLog.PrintMsgWithID(Error_InvalidForwardValueID_150,
                                 vaParameters.getRingNumber(),
                                 prForwInformation->uiPxlForward);
            prForwInformation->uiPxlForward = 0;
            // condition to end the process
            prForwInformation->bTracesFound=false; 
        }
    }
    else{
        prForwInformation->uiPxlForward = 0;
    }
}



/*****************************************************************************
*   Description: vaGetMin returns the minimum (>=0) value of the most inner 
*   trace of the ring. If no positive value is found function returns 0.
* 
*****************************************************************************/
edgePosition_t  VA_ring::vaGetMin()
{
    large_index_t iOffset;  //index
    int iIncrement=50;      // to optimize the loop

    if(traceCollection[0].getNumberOfUsableTraces() == 0)
        return 0;
    else
    {
        if(vaParameters.readFromInnerToOuter())
            iOffset=nb_line;// the most inner groove is the first one
        else
        {// the most inner groove is the last one
            if(vaParameters.hasOneTracePerGroove()){
                iOffset = (traceCollection[0].getNumberOfUsableTraces() *
                           nb_line);
            }
            else{
                iOffset = ((traceCollection[0].getNumberOfUsableTraces()/2) *
                           nb_line);
            }
        }
    }

    edgePosition_t fTemp = extract_val[iOffset-1];
    int i;

    for( i=iOffset-nb_line+iIncrement;i<iOffset;i+=iIncrement){
        if((extract_val[i]<fTemp)&&(extract_val[i]>=0)){
            fTemp=extract_val[i];
        }
    }
    return fTemp;
}



/***************************************************************
*   freeMemory: free the memory used for the ring processing
* 
****************************************************************/
void VA_ring::freeMemory()
{
    delete[] tab_segmented_line->p_white_pixels;
    delete tab_segmented_line;
    segmentTool->finalize();
    delete segmentTool;
    if(vaParameters.UseSecondPassBinarization()){
        segment2ndPass->finalize();
        delete segment2ndPass;
    }
    if(!vaParameters.getDiscIsShrunk()){
        if(traceCollection[0].getNumberOfTraces()>0 &&
           !vaParameters.getDiscIsCut()){
            delete[] edge_topExtern;
            delete[] edge_topIntern;
            if(!vaParameters.hasOneTracePerGroove()){
                delete[] edge_bottomExtern;
                delete[] edge_bottomIntern;
            }
        }
        if (!vaParameters.getDiscIsCut() && 
            traceCollection[0].getNumberOfUsableTraces()>0){
            delete[] extract_val;
        }
    }
}



/******************************************************************
*   writeWav: write the intermediate tmp audio file for the ring
*            and the intermediate wav files (optional)
* 
******************************************************************/
void VA_ring::writeWav(){
    large_index_t nb_val;
    char wav_name[vaNAMELENGTH];
    char wav_path[vaPATHLENGTH];

    getIntermediateFilePath(wav_path);
    getIntermediateFileName(wav_name);

    if(vaParameters.hasOneTracePerGroove()){
        nb_val=traceCollection[0].getNumberOfUsableTraces()*nb_line;
    }
    else{
        nb_val= (traceCollection[0].getNumberOfUsableTraces()/2)*nb_line;
    }
    
    if(vaParameters.saveIntermediateWavFile()){
        Write_wav(extract_val,nb_val,wav_name,wav_path,f_echant, false);
    }

    writeTmpExtractedFile(extract_val, nb_val, wav_name, wav_path, f_echant);
}



/*********************************************************
*   getPercentageString: format the percentage strings 
*                        for the output statistics
* 
*********************************************************/
char* getPercentageString(double percentageValue, char* outputPercentage){
    //char* outputPercentage=new char[6]; //BAPST Warn : memory leak !
    outputPercentage[2]='.';
    if(percentageValue*10<99){
        outputPercentage[0]='0'+(int)(percentageValue*10);
        outputPercentage[1]='0'+(int)(percentageValue*100)%10;
    }
    else{
        outputPercentage[0]='9';
        outputPercentage[1]='9';
    }
    outputPercentage[3]='0'+(int)(percentageValue*1000)%10;
    outputPercentage[4]='0'+(int)(percentageValue*10000)%10;
    outputPercentage[5]='\0';
    if(outputPercentage[0]=='0'){
        outputPercentage[0]=' ';
    }
        
    return outputPercentage;
}



/*********************************************************
*   writeStats: writes the statistics in the log file
* 
*********************************************************/
void VA_ring::writeStats(VA_TraceCorrection traceCorrector){ 
  char bb[6];
  char *pcPercent;
    //stop the chrono stop and displays the time duration
    clock_t finish = clock();
    double duration=double(finish-start);
    long nbOfSamples = nb_line*traceCollection[0].getNumberOfUsableTraces()*2;
    if(!vaParameters.hasOneTracePerGroove() && ! vaParameters.useOnlyTopEdges() 
                    && ! vaParameters.useOnlyBottomEdges())
        nbOfSamples=nbOfSamples*2;


    vaLog.PrintLine();
    vaLog.PrintTitleWithRingNo("Statistics");

    vaLog.Print(vaInfo, "¦ Usable traces: \t\t%i \n",
                                traceCollection[0].getNumberOfUsableTraces());
    vaLog.Print(vaInfo, "¦ Cut or incomplete traces: \t%i \n",
                                traceCollection[0].getNumberOfBadTraces());
    vaLog.Print(vaInfo, "¦ %i overlapping borders with neighbors\n", traceCollection[0].getNbOfOverlapping());
    vaLog.Print(vaInfo, "¦ %i self overlapping border\n", traceCollection[0].getNbOfSelfOverlappingBorder());
    vaLog.Print(vaInfo, "¦ %i ambiguous detections\n", traceCollection[0].getNbOfAmbiguous());
    vaLog.Print(vaInfo, "¦ %i lost points\n", VA_LostPointsCollection::getNbOfLostPoints());
    vaLog.PrintLine();

    // next lines to be displayed only if we have found usable traces
    if(nbOfSamples>0 && !vaParameters.getDiscIsCut())
    {
        if(vaParameters.useCorruptedPixelMap())
            vaLog.Print(vaInfo, "¦ %i corrupted pixels\n", traceCollection[0].getNbOfCorruptedPixels());
        pcPercent = getPercentageString(1.0*traceCollection[0].getNbOfWrong()/nbOfSamples, bb);
    vaLog.Print(vaInfo, "¦ %i unvalid pixels (during edge reconstruction) (%s%)\n", traceCollection[0].getNbOfWrong(),
                    pcPercent);
        if(vaParameters.useTraceWidthCorrection()) {
      pcPercent = getPercentageString(1.0*traceCollection[0].getNbOfWidthCorrection()/nbOfSamples,bb);
            vaLog.Print(vaInfo, "¦ %i pixels corrected with width (during edge reconstruction) (%s%)\n", traceCollection[0].getNbOfWidthCorrection(),
                    pcPercent);
    }
        vaLog.Print(vaInfo, "¦ %i impulses detected\n",
                    traceCorrector.getNbOfImpuls());
        pcPercent = getPercentageString(1.0*traceCorrector.getNbOfDuplicatedPixels()/nbOfSamples,bb);
    vaLog.Print(vaInfo, "¦ %i pixels duplicated (%s%)\n",
                    traceCorrector.getNbOfDuplicatedPixels(),
                    pcPercent); 
    pcPercent=getPercentageString(1.0*traceCorrector.getNbOfInterpolatedPixels()/nbOfSamples,bb);
        vaLog.Print(vaInfo, "¦ %i pixels interpolated (%s%)\n",
                    traceCorrector.getNbOfInterpolatedPixels(),
                    pcPercent); 
        vaLog.Print(vaInfo, "¦ %i large impuls correction needed\n",
                    traceCorrector.getNbOfLargeImpulsCorrection());

        vaLog.Print(vaInfo, "¦ Duration in sec: %e \n",duration/1000);
        vaLog.PrintLine();

        // check quality: number of wrong pixels
        if(traceCollection[0].getNbOfWrong()*1.0/nbOfSamples>0.15) {
      pcPercent=getPercentageString(traceCollection[0].getNbOfWrong()*1.0/nbOfSamples,bb);
            vaLog.PrintMsgWithID(Warning_TooManyWrongPixelsID_22,
                pcPercent); 
    }

        // check quality: number of interpolated pixels
        if(traceCorrector.getNbOfInterpolatedPixels()*1.0/nbOfSamples>0.2) {
      pcPercent=getPercentageString(traceCorrector.getNbOfInterpolatedPixels()*1.0/nbOfSamples,bb);
            vaLog.PrintMsgWithID(Warning_TooManyInterpolatedPixelsID_23, 
            pcPercent); 
    }
    }
    else
    {
        if(vaParameters.useCorruptedPixelMap())
            vaLog.Print(vaInfo, "¦ %i corrupted pixels\n", traceCollection[0].getNbOfCorruptedPixels());
        vaLog.Print(vaInfo, "¦ %i unvalid pixels (during edge reconstruction)\n", traceCollection[0].getNbOfWrong());
        if(vaParameters.useTraceWidthCorrection())
            vaLog.Print(vaInfo, "¦ %i pixels corrected with width (during edge reconstruction)\n", traceCollection[0].getNbOfWidthCorrection());
    }
}



/*************************************************************
* function PutTracesTogether: put the traces in a row
* The traces are ordered according to the readFromInnerToOuter() parameter value.
*
* I: nb_samples: the number of samples in this ring
* I: bChangeWayIfNecessary: change the way of reading (border -> center / center -> border)
*    if most of the joints are bad
*
* O: returns the number of bad joints between traces
*
**************************************************************/
void VA_ring::PutTracesTogether(large_index_t nb_samples){
    pVATrace            currentTrace, otherTrace=NULL;
    pVATrace            previousTrace=NULL, previousOtherTrace=NULL;
    pVATrace            firstTrace, secondTrace;
    large_index_t       lNbOfGroovesProcessed=0;
    large_index_t       lSizeOfTrace=nb_line*sizeof(edgePosition_t);
    large_index_t       index;
    int                 iBadJointCount=0;

    edge_topExtern = new edgePosition_t[nb_samples];
    edge_topIntern = new edgePosition_t[nb_samples];

    if(!vaParameters.hasOneTracePerGroove())
    {   // allocate memory only if used!
        edge_bottomExtern = new edgePosition_t[nb_samples];
        edge_bottomIntern = new edgePosition_t[nb_samples];
    }

    traceCollection[0].itrStart();
    while(traceCollection[0].itrHasMoreElement())
    {
        if(vaParameters.readFromInnerToOuter())
            index=nb_samples-(lNbOfGroovesProcessed+1)*nb_line;
        else
            index=lNbOfGroovesProcessed*nb_line;

        currentTrace=traceCollection[0].itrGetNextTrace();

        if(!vaParameters.hasOneTracePerGroove() &&
           !currentTrace->hasOtherTrace(&otherTrace)){
            vaLog.PrintMsgWithID(Error_NoOtherTraceFoundID_151,
                                 currentTrace->getStringTraceIndex());
            exit(EXIT_FAILURE);
        }

        // Check validity of joints
        if(lNbOfGroovesProcessed>0)
        {
            if(vaParameters.readFromInnerToOuter())
            {
                firstTrace=currentTrace;
                secondTrace=previousTrace;
            }
            else
            {
                firstTrace=previousTrace;
                secondTrace=currentTrace;
            }
            if(!CheckJointBetween(firstTrace, secondTrace))
            {
                iBadJointCount++;
                displayBadJointInfo(firstTrace, secondTrace);
            }
            if(!vaParameters.hasOneTracePerGroove())
            {
                if(vaParameters.readFromInnerToOuter())
                {
                    firstTrace=otherTrace;
                    secondTrace=previousOtherTrace;
                }
                else
                {
                    firstTrace=previousOtherTrace;
                    secondTrace=otherTrace;
                }
                if(!CheckJointBetween(firstTrace, secondTrace))
                {
                    iBadJointCount++;
                    displayBadJointInfo(firstTrace, secondTrace);
                }
            }
        }

        memcpy(&edge_topExtern[index], currentTrace->getRaisingEdges(),
               lSizeOfTrace);
        if(!vaParameters.hasOneTracePerGroove()){
            memcpy(&edge_bottomExtern[index], currentTrace->getFallingEdges(),
                   lSizeOfTrace);
            memcpy(&edge_bottomIntern[index], otherTrace->getRaisingEdges(),
                   lSizeOfTrace);
            memcpy(&edge_topIntern[index], otherTrace->getFallingEdges(),
                   lSizeOfTrace);
        }
        else{
            memcpy(&edge_topIntern[index], currentTrace->getFallingEdges(),
            lSizeOfTrace);
        }

        if(!vaParameters.hasOneTracePerGroove()){
            traceCollection[0].itrGetNextTrace();
            previousOtherTrace=otherTrace;
        }
        previousTrace=currentTrace;
        lNbOfGroovesProcessed++;
    }
    
    if(iBadJointCount>0){
        vaLog.PrintMsgWithID(Error_BadJointsTotalID_153, iBadJointCount,
                             lNbOfGroovesProcessed,
                             vaParameters.getRingNumber());
    }
}



/*********************************
* CheckJointBetween: check the junction between 2 consecutive traces
**********************************/
bool VA_ring::CheckJointBetween(pVATrace firstTrace, pVATrace secondTrace){
    int iStart=0, iStop=0;
    
    // to avoid comparison with a "iWrongPixelValue" pixel
    while(secondTrace->getRaisingEdges()[iStart]==iWrongPixelValue)
        iStart++;
    while(secondTrace->getFallingEdges()[iStop]==iWrongPixelValue)
        iStop++;

    if(!firstTrace->pointIsInsideRaisingBorders(
                                      secondTrace->getRaisingEdges()[iStart]) &&
        !firstTrace->pointIsInsideFallingBorders(
                                      secondTrace->getFallingEdges()[iStop])){
        return false;
    }
    return true;
}



/************************************************************************
* setWayOfReading:
* Automatically detects whether the spiral is going up or down 
* to detect if the record must be read from inside
* or from outside
* 
*************************************************************************/
void VA_ring::setWayOfReading(){
    if(vaParameters.determineWayOfReading()){
        pVATrace currentTrace;
        traceCollection[0].itrStart();
        int fromOutsideProbability=0, iNumberOfTraces=0;

        while(traceCollection[0].itrHasMoreElement()){
            iNumberOfTraces++;
            currentTrace=traceCollection[0].itrGetNextTrace();
            fromOutsideProbability+=readFromOutside(currentTrace);
        }
        bool mustBeReadFromOutside=(fromOutsideProbability>0.5*iNumberOfTraces);
        vaParameters.setReadFromCenterToBorder(!mustBeReadFromOutside);
        vaLog.Print(vaInfo, "Way of reading automatically detected: ");
    }
    else{   // otherwise it is already forced by the user
        vaLog.Print(vaInfo, "Way of reading defined in the ini file: ");
    }
    if(vaParameters.readFromInnerToOuter()){
        vaLog.Print(vaInfo, "Record must be read from inside to outside.\n");
    }
    else{
        vaLog.Print(vaInfo, "Record must be read from outside to inside.\n");
    }
}



/*****************************************************
* setNbOfTracesPerGroove:
* Automatically detects  the number of 
* traces per groove (1 or 2)
* this check is performed at the end of the ring
* processing, when all the traces are available
* 
*****************************************************/
void VA_ring::setNbOfTracesPerGroove(){
    pVATrace currentTrace, nextTrace, overNextTrace;
    edgePosition_t distToNext=0, distToOverNext=0;

    if(traceCollection[0].getNumberOfUsableTraces()>2){
        traceCollection[0].itrStart();

        nextTrace=traceCollection[0].itrGetNextTrace();
        overNextTrace=traceCollection[0].itrGetNextTrace();

        while(traceCollection[0].itrHasMoreElement()){
            currentTrace=nextTrace;
            nextTrace=overNextTrace;
            overNextTrace=traceCollection[0].itrGetNextTrace();

            distToNext += distanceBetweenTracesBeginAndEnd(currentTrace,
                                                           nextTrace);
            distToOverNext += distanceBetweenTracesBeginAndEnd(currentTrace,
                                                               overNextTrace);
        }

        vaLog.Print(vaInfo,
                    "Number of traces per groove automatically detected: ");
        if(fabs(distToNext)>fabs(distToOverNext)){
            vaLog.Print(vaInfo, "Groove shows two traces.\n");
            vaParameters.setNbOfTraces(2);
        }
        else{
            vaLog.Print(vaInfo, "Groove shows one trace.\n");
            vaParameters.setNbOfTraces(1);
        }
    }
}



/*******************************************************
* distanceBetweenTracesBeginAndEnd:
* Computes the distance between the 
* end of a trace and the start of an other trace
* 
********************************************************/
edgePosition_t VA_ring::distanceBetweenTracesBeginAndEnd(pVATrace trace1,
                                                         pVATrace trace2){
    long iStart1, iStart2, iStop1, iStop2;
    int iIncrement1, iIncrement2;

    if(vaParameters.readFromInnerToOuter())
    {   //compare start of trace1 with end of trace2:  "//"
        iStart1=0;
        iStop1=0;
        iIncrement1=1;

        iStart2=trace2->getNumberOfSamples();
        iStop2=trace2->getNumberOfSamples();
        iIncrement2=-1;
    }
    else
    {   //compare start of trace2 with end of trace1: "\\"
        iStart1=trace1->getNumberOfSamples();
        iStop1=trace1->getNumberOfSamples();
        iIncrement1=-1;

        iStart2=0; 
        iStop2=0;
        iIncrement2=1;
    }

    // to avoid comparison with a "iWrongPixelValue" pixel
    while(trace1->getRaisingEdges()[iStart1]==iWrongPixelValue)
        iStart1+=iIncrement1;
    while(trace1->getFallingEdges()[iStop1]==iWrongPixelValue)
        iStop1+=iIncrement1;
    while(trace2->getRaisingEdges()[iStart2]==iWrongPixelValue)
        iStart2+=iIncrement2;
    while(trace2->getFallingEdges()[iStop2]==iWrongPixelValue)
        iStop2+=iIncrement2;

    return (fabs(trace1->getFallingEdges()[iStop1] -
                 trace2->getFallingEdges()[iStop2]) +
            fabs(trace1->getRaisingEdges()[iStart1] -
                 trace2->getRaisingEdges()[iStart2]));
}



/*******************************************************
* readFromOutside:
* 
********************************************************/
bool VA_ring::readFromOutside(pVATrace trace)
{   //  spiral going up => from border to center
    int iStart=0, iStop=0;

    // to avoid comparison with a "iWrongPixelValue" pixel
    while(trace->getRaisingEdges()[iStart]==iWrongPixelValue){
        iStart++;
    }
    while(trace->getFallingEdges()[iStop]==iWrongPixelValue){
        iStop++;
    }

    if(trace->getRaisingEdges()[iStart] <
       trace->getRaisingEdges()[trace->getLastValidSampleRaising()] &&
       trace->getFallingEdges()[iStop] <
       trace->getFallingEdges()[trace->getLastValidSampleFalling()]){
        return true;
    }
    
    return false;
}



/*******************************************************
* displayBadJointInfo:
* 
********************************************************/
void VA_ring::displayBadJointInfo(pVATrace firstTrace, pVATrace secondTrace)
{
    int iStart=0, iStop=0;
    
    // to avoid comparison with a "iWrongPixelValue" pixel
    while(secondTrace->getRaisingEdges()[iStart]==iWrongPixelValue)
        iStart++;
    while(secondTrace->getFallingEdges()[iStop]==iWrongPixelValue)
        iStop++;

    vaLog.PrintMsgWithID(Error_BadJointID_152,
            firstTrace->getTraceIndex(), 
            firstTrace->getPreviousPos().start,
            firstTrace->getPreviousPos().stop,
            secondTrace->getTraceIndex(), 
            secondTrace->getRaisingEdges()[iStart],
            secondTrace->getFallingEdges()[iStop], iStart, iStop);
}
    
    
    
/*************************************************************
* function computeMeanTrace
* combines the (2 or 4)  edges to get the output sound:
* which can be either mon or stereo
* 
**************************************************************/
void VA_ring::computeMeanTrace(large_index_t nb_samples)
{ 
    large_index_t j;
    char wav_path[vaPATHLENGTH];
    getIntermediateFilePath(wav_path);

    if(vaParameters.hasOneTracePerGroove()||vaParameters.useOnlyTopEdges())
    {   // => 1 trace (33 rpm)
        if(vaParameters.isStereo())
        {   // 1 trace stereo
            for(j=0;j<nb_samples;j++)
            {
                // Multi-channel digital audio samples are stored as
                // interlaced wave data 
                extract_val[2*j]=edge_topExtern[j]*2;
                extract_val[2*j+1]=edge_topIntern[j]*2;
            }
                            
            if(vaParameters.saveWavFileForEachChannel())    
            {
                Write_wav(edge_topExtern, nb_samples,
                    "intermediate_extern1",wav_path,f_echant, false);
                Write_wav(edge_topIntern, nb_samples,
                    "intermediate_extern2",wav_path,f_echant, false);
            }
        }
        else
        {   // 1 trace mono (or top traces only)
            large_index_t j;
            for(j=0;j<nb_samples;j++)
            {
                extract_val[j]=edge_topExtern[j]+edge_topIntern[j];
                //lionel added to cheat with vertical grooves
                //extract_val[j]=2*edge_topIntern[j];
                //extract_val[j]=2*edge_topExtern[j];
            }
                            
            if(vaParameters.saveWavFileForEachChannel())    
            {
                Write_wav(edge_topExtern, nb_samples,
                    "intermediate_extern1",wav_path,f_echant, false);
                Write_wav(edge_topIntern, nb_samples,
                    "intermediate_intern1",wav_path,f_echant, false);
            }
        }
    }
    else
    {
        if(vaParameters.useOnlyBottomEdges())
        {   // bottom traces
            large_index_t j;
            for(j=0;j<nb_samples;j++)
            {
                extract_val[j]=edge_bottomExtern[j]+edge_bottomIntern[j];
            }
                            
            if(vaParameters.saveWavFileForEachChannel())    
            {
                Write_wav(edge_bottomExtern, nb_samples,
                    "intermediate_extern1",wav_path,f_echant, false);
                Write_wav(edge_bottomIntern, nb_samples,
                    "intermediate_intern1",wav_path,f_echant, false);
            }
            return;
        }

        // coarse groove => 2 traces (mono)
        for(j=0;j<nb_samples;j++)
        {
            extract_val[j]=(edge_topExtern[j]+edge_topIntern[j]+
                            edge_bottomExtern[j]+edge_bottomIntern[j])*0.5;
            //lionel added to cheat with vertical grooves
            //extract_val[j]=edge_topExtern[j]+edge_bottomExtern[j];
            //extract_val[j]=edge_topIntern[j]+edge_bottomIntern[j];
        }

        if(vaParameters.saveWavFileForEachChannel())
        {
            Write_wav(edge_topExtern,nb_samples,
                    "intermediate_extern1",wav_path,f_echant, false);
            Write_wav(edge_bottomExtern, nb_samples,
                    "intermediate_extern2",wav_path,f_echant, false);
            Write_wav(edge_bottomIntern, nb_samples, 
                    "intermediate_intern1",wav_path,f_echant, false);
            Write_wav(edge_topIntern, nb_samples,
                    "intermediate_intern2",wav_path,f_echant, false);
        }
    }
}


///////////////////////////////////////////////////////////////////////////////
//
// BDRS functions
//
//////////////////////////////////////////////////////////////////////////////



/******************************************************************************
* extractSoundForBDRS: same goal as extractSound, but for shrunk records.
* 
******************************************************************************/
bool VA_ring::extractSoundForBDRS(acquiredRing *acquiredData)
{
    int i, nbOfChunks;
    double mostLeftPos1, mostLeftPos2, mostRightPos1, mostRightPos2;
    double leftMargin, rightMargin;
    BDRSdoubleTraceListIteratorType itr;

    // init variables according to the number of chunks detected
    nbOfChunks = vaParameters.getNbOfChunks();
    traceExtraction = new BDRStraceExtraction[nbOfChunks];
    traceSaver = new VA_traceInOut[nbOfChunks];

    if(vaParameters.isStartRing())
    {
        for(i=0; i<nbOfChunks; i++)
        {
            vaParameters.setCurrentChunkNumber(i);
            traceSaver[i].initTraceFileForBDRS();
        }
    }
    acquiredData->init();
    
    // init histogram
    histogram = new BDRShistogram(vaParameters.getPxlPerLine(), 0, vaParameters.getPxlPerLine() * 4 / vaParameters.getMeanGroovePeriod());
    
    // start processing
    printf("\r\t\t\t\t\t\t\r--- Ring %i ---\n", vaParameters.getRingNumber()); 
    fflush(stdout);
    vaLog.PrintTitleWithRingNo("Processing");
    vaLog.PrintEmptyLine();
    
    // parses ring chunk after chunk
    BDRSdoubleTrace::setNextTraceIndexToStart();

    // carry out the segmentation
    for(i=0; i<nbOfChunks; i++)
    {
        vaParameters.setCurrentChunkNumber(i);
        initVars(acquiredData);
        parseImageForBDRS(i);
        freeMemory();
    }
    
    // correct traces properties & save them on HDD
    leftMargin = BDRS_SMALL_MARGIN;
    rightMargin = vaParameters.getPxlPerLine() - leftMargin;

    for(i=0; i<nbOfChunks; i++)
    {
        vaParameters.setCurrentChunkNumber(i);
        //detect and correct traces to divided
        traceExtraction[i].reorganiseTraces();

        //detect traces too on the left or too on the right and remove them
        for(itr = traceExtraction[i].getDoubleTraceList()->begin(); 
            itr != traceExtraction[i].getDoubleTraceList()->end();
            itr++)
        {
            if((*itr)->getOuterTrace() != NULL){
                mostLeftPos1 =(*itr)->getOuterTrace()->getMostLeftPos();
                mostRightPos1 =(*itr)->getOuterTrace()->getMostRightPos();
            }
            else{
                mostLeftPos1 = DBL_MAX;
                mostRightPos1 = 0;
            }
            if((*itr)->getInnerTrace() != NULL){
                mostLeftPos2 =(*itr)->getInnerTrace()->getMostLeftPos();
                mostRightPos2 =(*itr)->getInnerTrace()->getMostRightPos();
            }
            else{
                mostLeftPos2 = DBL_MAX;
                mostRightPos2 = 0;
            }
            if(min(mostLeftPos1, mostLeftPos2) < leftMargin ||
               max(mostRightPos1, mostRightPos2) > rightMargin){
                (*itr)->setTraceInvalid();
            }
            if((*itr)->traceIsValid()){
				(*itr)->calculateTraceCharacteristics();
            }
            //erase traces being invalid
            else{
                itr = traceExtraction[i].getDoubleTraceList()->erase(itr);
                itr--;
            }          
        }
        traceSaver[i].saveTracesForBDRS(traceExtraction[i].getDoubleTraceList());
    }

    if( (vaParameters.saveRingsWithEdges() == alwaysSaveRingsWithEdges ||
         (vaParameters.saveRingsWithEdges() == saveRingsWithEdgesWhenErrors &&
            vaLog.getTotalErrorsPerRing()>0))) {
        printf("--- Saving ring %i with traces\n", vaParameters.getRingNumber());
        fflush(stdout);
		saveRingWithTraces(acquiredData);
    }
    
    //free memory
    delete[] traceExtraction;
    delete histogram;

    return (true);
}



/*****************************************************************************
* parseImageForBDRS: parse image line after line, extract candidates and
*                    creates double traces
* 
******************************************************************************/

void VA_ring::parseImageForBDRS(int chunkID)
{       
    int i, topChunkBorder, bottomChunkBorder, stepNo, maxStepNo;
    int nbOfTraces, nbOfLinesForHisto, firstLineForHisto;
    short sNbOfEmptyLines, sNum_traces;
    tableType *firstLines;
    large_index_t first_line, current_line, stepSize, nextStep;
    bool chunkHasNotEnoughLines, isFirst;
    st_line_info* tab_segmented_line2;

    vaLog.Print(vaDebug, "¦[    Edge Detection                           ]¦\n");
    
    // analyse chunk geometry and find a line that could contain a max number
    // of traces
    tab_segmented_line2 = allocateSt_line_info(); //used for histogram
    firstLines = findFirstLineToProcess(chunkID, &topChunkBorder, 
                                        &bottomChunkBorder);
    if(firstLines->nbOfValues > 0)
        first_line = findFirstLine(firstLines,topChunkBorder,bottomChunkBorder);
    else
        first_line = 0;
    
    // check if traces exist into chunk
    segmentTool->segmentInitialLine(*tab_segmented_line, first_line, vaParameters.getNbOfLinesForTraceFinder());
    
    // test if no trace found and stop if needed
    if(tab_segmented_line->nb_white_pixels < 1)
    {
        vaLog.PrintMsgWithID(Warning_NoTraceFoundID_7);
        printf("--- no trace found in chunk %i\n", chunkID+1);
        fflush(stdout);
        return;
    }
    
    // traces are found
    printf("--- %i Traces found in chunk %i\n", tab_segmented_line->nb_white_pixels, chunkID+1);
    printf("----- Edge Detection:  0 %% ");
    fflush(stdout);
    
    // init histogram table
    nbOfLinesForHisto = vaParameters.getNbLinesForHistogram();
    chunkHasNotEnoughLines = (bottomChunkBorder - topChunkBorder < nbOfLinesForHisto);

    current_line = topChunkBorder;
    i = 0;

    // test if chunk has more lines than nbOfLinesForHisto and fill
    // histogram table with the first nbOfLinesForHisto lines
    if(chunkHasNotEnoughLines)
    {
        histogram->initHistogram(bottomChunkBorder-topChunkBorder+1);

        while(current_line <= bottomChunkBorder)
        {
            sNum_traces=segmentTool->segment(current_line, *tab_segmented_line);
            histogram->addCandidates(tab_segmented_line, i);
            current_line++; i++;
        }
    }
    else
    {
        histogram->initHistogram(nbOfLinesForHisto);

        while(i < nbOfLinesForHisto)
        {
            sNum_traces=segmentTool->segment(current_line, *tab_segmented_line);
            histogram->addCandidates(tab_segmented_line, i);
            current_line++; i++;
        }
    }

    histogram->calculateHistogram();
    nbOfTraces = histogram->findMax();
    
    //init traces extraction
    sNbOfEmptyLines = 0;
    maxStepNo = 10;       // used to display percentage.
    stepSize = (bottomChunkBorder - topChunkBorder) / maxStepNo;
    nextStep = (bottomChunkBorder - topChunkBorder) - maxStepNo*stepSize;
    current_line = topChunkBorder;
    nextStep += topChunkBorder;
    traceExtraction[chunkID].setCurrentStopTime(bottomChunkBorder);
                                       
    // use the steps to check periodically for linkage and to display percentage
    i = 0;
    isFirst = true;
    firstLineForHisto = vaParameters.getNbLinesForHistogram() / 2;

    for(stepNo = maxStepNo - 1; stepNo >= 0; stepNo--)
    {
        nextStep += stepSize;

        while(current_line <= nextStep)
        {
            // detect candidates of current_line
            sNum_traces=segmentTool->segment(current_line, *tab_segmented_line /*, true*/);

            // histogram operations
            if(!chunkHasNotEnoughLines && current_line >= topChunkBorder + firstLineForHisto && current_line < bottomChunkBorder - firstLineForHisto)
            {
                // update histogram table
                segmentTool->segment(current_line + firstLineForHisto, *tab_segmented_line2);
                histogram->addCandidates(tab_segmented_line2, i);

                // update histogram
                histogram->updateHistogram(i);
                nbOfTraces = histogram->findMax();

                if(traceExtraction[chunkID].getNbOfDoubleTraces() > 0)
                    traceExtraction[chunkID].updateTraces(nbOfTraces, histogram->getMax(), current_line);

                i = (i+1) % nbOfLinesForHisto;
            }            
            
            // if traces are detected
            if(sNum_traces > 0 && nbOfTraces > 0)
            {
                if(isFirst)
                {
                    // candidates are the first detected in this chunk
                    traceExtraction[chunkID].initTraces(histogram->getMax(), nbOfTraces, tab_segmented_line, current_line);
                    isFirst = false;
                }
                else
                {
                    // candidates are not the first detected in this chunk
                    traceExtraction[chunkID].dispatchCandidates(tab_segmented_line, current_line);
                }
            }
            else if(!isFirst)
            {
                sNbOfEmptyLines++;
                traceExtraction[chunkID].setNoPointDetected(current_line);
            }

            current_line++;             
        }

        printf("\b\b\b\b\b\b %i %% ",maxStepNo*(maxStepNo-stepNo));
        fflush(stdout);
    }
    
    //display the results
    if(sNbOfEmptyLines>0)
        vaLog.PrintMsgWithID(Warning_LinesWithoutGrooveID_8, sNbOfEmptyLines);

    vaLog.Print(vaDebug, "¦     End of Edge Detection                     ¦\n");
    printf("\r----- End of Edge Detection\n");
    fflush(stdout);
    
    // free memory
    delete[] firstLines->values;
    delete[] tab_segmented_line2->p_white_pixels;
    delete tab_segmented_line2;
}

/*******************************************************************************
 * findFirstLineToProcess: find an optimal firstline to process in order to get
 *                         the maximum of traces
 * 
 ******************************************************************************/
tableType* VA_ring::findFirstLineToProcess(int currentChunkID,
                                           int *topChunkBorder,
                                           int *bottomChunkBorder){ 
    int leftRingBorder, rightRingBorder, leftChunkBorder, rightChunkBorder;
    int i, j, k, end, testX1, testX2, testY, nbOfIndices, nbOfIndices2;
    int indicesY[bdrsMAXINTERSECTION];
    int indicesY2[bdrsMAXINTERSECTION];
    int decimFact;
    double tempDist, lastDist;
    bool found=false;
    tableType *retVal = new tableType[1];
    int *allPossibilities;
    
    
    // get borders of ring and chunk on the cracks image
    decimFact = vaParameters.getDecimationFactor();
    leftRingBorder = vaParameters.getRingLeftBorder(
                                                  vaParameters.getRingNumber());
    vaParameters.setDecimatedRingLeftBorder((int)(leftRingBorder/decimFact));
    rightRingBorder = leftRingBorder + vaParameters.getPxlPerLine();
    leftChunkBorder = bdrsAttr.chunk[currentChunkID]->boundingBox.x * decimFact;
    rightChunkBorder = leftChunkBorder + 
                       (bdrsAttr.chunk[currentChunkID]->boundingBox.width *
                       decimFact);
    *topChunkBorder = bdrsAttr.chunk[currentChunkID]->boundingBox.y * decimFact;
    *bottomChunkBorder = *topChunkBorder +
                         (bdrsAttr.chunk[currentChunkID]->boundingBox.height *
                         decimFact);
                         
    //Test if chunk is outside the ring
    if((rightChunkBorder < leftRingBorder) ||
       (leftChunkBorder > rightRingBorder)){
        retVal[0].values = new int[1];
        retVal[0].values[0] = 0;
        retVal[0].nbOfValues = 0; 
        (*topChunkBorder)=0; 
        return retVal;
    }   
    
    //look for the X coord that will be used to find intersections with contour
    if(leftChunkBorder < leftRingBorder){
        testX1 = (int)(leftRingBorder / decimFact) + bdrsSPACING;
    }
    else{
        testX1 = (int)(leftChunkBorder / decimFact) + bdrsSPACING;
    }
    if(rightChunkBorder > rightRingBorder){
        testX2 = (int)(rightRingBorder / decimFact) - bdrsSPACING;
    }
    else{
        testX2 = (int)(rightChunkBorder / decimFact) - bdrsSPACING;
    }
    
    //init Y coord  to find intersections with contour on the left
    lastDist = bdrsINITBACKUPDIST;
    testY = (int)((*topChunkBorder) / decimFact);
    end = (int)(((*bottomChunkBorder) - (*topChunkBorder)) / decimFact) - 1;
    j=0;
    
    //find intersection or closest point to the contour on the left
    for(i=0; i<end; i++){
        tempDist = cvPointPolygonTest(bdrsAttr.chunk[currentChunkID]->contour,
                                      cvPointTo32f(cvPoint(testX1,testY)), 1);
        if((tempDist>=0 && lastDist<0) || (tempDist<0 && lastDist>=0)){
                //intersection found
                indicesY[j] = testY;
                j++;
        }
        lastDist = tempDist;
        testY++;
    }
    if(lastDist >= 0){
        indicesY[j] = testY;
        j++;
    }
    nbOfIndices = j;
    
    //reinit Y coord  to find intersections with contour on the right
    lastDist = bdrsINITBACKUPDIST;
    testY = (int)((*topChunkBorder) / decimFact);
    j=0;
    
    //find intersection or closest point to the contour on the right
    for(i=0; i<end; i++){
        tempDist = cvPointPolygonTest(bdrsAttr.chunk[currentChunkID]->contour,
                                      cvPointTo32f(cvPoint(testX2,testY)), 1);
        if((tempDist>=0 && lastDist<0) || (tempDist<0 && lastDist>=0)){
                //intersection found
                indicesY2[j] = testY;
                j++;
        }
        lastDist = tempDist;
        testY++;
    }
    if(lastDist >= 0){
        indicesY2[j] = testY;
        j++;
    }
    nbOfIndices2 = j;
    
    //look for an optimal firstline to process
    allPossibilities = new int[(int)(nbOfIndices * nbOfIndices2 / 2)];
    retVal[0].values = allPossibilities;
    i=0; j=0; k=0;
    while(i<nbOfIndices){
        j=0;
        while(j<nbOfIndices2){
            if(indicesY[i]<indicesY2[j+1] && indicesY[i+1]>indicesY2[j]){
                found = true;
                allPossibilities[k] = computeLineNumber(indicesY, indicesY2, 
                                                        i, j, testX1, testX2);
                k++;
            }
            j+=2;
        }
        i+=2;
    }
    
    
    if(found){
        retVal[0].nbOfValues = k;
        retVal[0].values = allPossibilities;
    }
    else{
        vaLog.Print(vaError, "No line found to init segmentation\n");
        retVal[0].nbOfValues = 0;
    }
    
    return retVal;
}



/**************************************************************************
 * computeLineNumber: find the best first line of a chunk to init the
 *                    traces.
 * 
 * ***********************************************************************/
int VA_ring::computeLineNumber(int *indicesLeft, int *indicesRight, 
                               int leftNb, int rightNb, int testX1, int testX2){
    int retVal, nbCol, i, nbOfZeros, bottomChunkBorder, chunkNb;
    unsigned char *testLine;

    if(indicesLeft[leftNb] < indicesRight[rightNb]){
        retVal = indicesRight[rightNb];
    }
    else{
        retVal = indicesLeft[leftNb];
    }
    
    if(indicesLeft[leftNb+1] < indicesRight[rightNb+1] && 
       (indicesLeft[leftNb+1]-retVal) <= bdrsMINSPACING){
        retVal += indicesLeft[leftNb+1];
        retVal=(int)(retVal/2);
    }
    else if(indicesLeft[leftNb+1] >= indicesRight[rightNb+1] &&
            (indicesRight[rightNb+1]-retVal) <= bdrsMINSPACING){
        retVal += indicesRight[rightNb+1];
        retVal = (int)(retVal/2);
    }
    else{
        retVal += bdrsMINSPACING;
    }
    
    chunkNb = vaParameters.getCurrentChunkNumber();
    bottomChunkBorder = bdrsAttr.chunk[chunkNb]->boundingBox.height + 
                        bdrsAttr.chunk[chunkNb]->boundingBox.y; 
    nbCol = vaParameters.getCracksNbCol();
    testLine = &(bdrsAttr.cracksDefinition->data.ptr[nbCol*retVal]);
    do{
        nbOfZeros = 0;
        for(i=testX1; i<=testX2; i++){
            if(testLine[i]==0)
                nbOfZeros++;
        }
        testLine += nbCol;           //go to next line
        retVal++;
    } while(nbOfZeros > 2 && retVal < bottomChunkBorder);
    
    retVal--;
    return retVal;
}



/*************************************************************************
 * findFirstLine:
 * **********************************************************************/
large_index_t VA_ring::findFirstLine(tableType *firstLines, int topChunkBorder,
                                     int bottomChunkBorder){
    int i, j, k, nbOfTraces, maxNbOfTraces; //, nbOfLinesForTraceFinder;
    large_index_t firstLine = 0;
    large_index_t currentLine, testLine, hLim, lLim;
    list <int> nbOfTracesBackup;
    list <large_index_t> lineNumberBackup;
    list <int>::iterator itr;
    list <large_index_t>::iterator linesItr;
    bool foundFirstLine;
    double leftMargin, rightMargin;
    
    //nbOfLinesForTraceFinder = vaParameters.getNbOfLinesForTraceFinder();
    maxNbOfTraces = 0;
    leftMargin = BDRS_BIG_MARGIN;
    rightMargin = vaParameters.getPxlPerLine() - leftMargin;
    for(i=0; i<firstLines->nbOfValues; i++){
        currentLine = firstLines->values[i] *vaParameters.getDecimationFactor();
        hLim = currentLine+bdrsNB_FIRSTLINE_TO_TEST;
        lLim = currentLine;//-bdrsNB_FIRSTLINE_TO_TEST;
        for(testLine = lLim; testLine<hLim; testLine++){
            if(testLine > 0 && testLine < vaParameters.getLinesPerRing()){
               nbOfTraces = segmentTool->segment(testLine, *tab_segmented_line);
               j=0; k=nbOfTraces-1;
               while(nbOfTraces > 0 &&                           
                     tab_segmented_line->p_white_pixels[j].start < leftMargin){
                   nbOfTraces--; j++;
               }
               while(nbOfTraces > 0 &&                         
                     tab_segmented_line->p_white_pixels[k].stop > rightMargin){
                   nbOfTraces--; k--;
               }
               nbOfTracesBackup.push_back(nbOfTraces);
               lineNumberBackup.push_back(testLine);
               if(nbOfTraces > maxNbOfTraces){
                   maxNbOfTraces = nbOfTraces;
               }
            }
        }
    }
    
    maxNbOfTraces = findMaxInitialLines(&nbOfTracesBackup, maxNbOfTraces);
    foundFirstLine = false;
    itr=nbOfTracesBackup.begin();
    linesItr = lineNumberBackup.begin();

    while(itr!=nbOfTracesBackup.end() && !foundFirstLine)
    {
        nbOfTraces = (*itr);

        if(nbOfTraces == maxNbOfTraces)
        {
            firstLine = (*linesItr);
            if(firstLine > topChunkBorder && firstLine < bottomChunkBorder)
                foundFirstLine = true;
        }

        itr++;
        linesItr++;
    }
    
    printf("--- first line to init traces is: %li\n", firstLine); fflush(stdout);
    nbOfTracesBackup.clear();
    lineNumberBackup.clear();
    return firstLine;
}
    
  
  
/*************************************************************************
 * findMaxInitialLines:
 * **********************************************************************/
int VA_ring::findMaxInitialLines(list <int> *nbOfTracesList, int maxNbOfTraces){
    list <int>::iterator  itr;
    int maxNb, nb, retVal;
    
    
    maxNb = 0;
    retVal = 0;
    while(maxNbOfTraces > 0){
        nb = 0;
        for(itr=nbOfTracesList->begin(); itr!=nbOfTracesList->end(); itr++){
            if((*itr) == maxNbOfTraces){
                nb++;
            }
        }
        if(nb > maxNb){
            printf("--- %i lines have %i traces\n", nb, maxNbOfTraces);
            maxNb = nb;
            retVal = maxNbOfTraces;
        }
        maxNbOfTraces--;
    }
    return retVal;            
}

/**************************************************************************
 * saveRingWithTraces: save ring image with superimposed traces
 *                     not saved if DUMA used
 * 
 * ***********************************************************************/

void VA_ring::saveRingWithTraces(acquiredRing *ring){
    int startIdx, length, xPos, lastRaisPos, lastFallPos, i, j, totIncrement;
    int nbOfLines = ring->getNbOfLines();
    int nbOfCol = ring->getNbOfColumns();
    int nbOfCol3ch = 3*nbOfCol;
    vaCameraImageTyp *srcMat;
    BDRStraceExtractedListIteratorType itr;
    pBDRStraceExtracted tempTrace;
    char pcFileName[vaPATHLENGTH+vaNAMELENGTH];
    vaDataHeader h;
    //int debug = 0;
    
    //store the current ring as a color image
    for(i=0; i<nbOfLines; i++){
        srcMat = ring->getPtrToLine(i);
        for(j=0; j<nbOfCol; j++){
            totIncrement = i*nbOfCol3ch+3*j;
            bufferColor[totIncrement] = srcMat[j];
            bufferColor[totIncrement+1] = srcMat[j];
            bufferColor[totIncrement+2] = srcMat[j];
        }
    }
    
    //go through all the traces
    for(i=0; i<vaParameters.getNbOfChunks(); i++){
        for(itr=traceExtraction[i].getTraceList()->begin();
            itr!=traceExtraction[i].getTraceList()->end();
            itr++){
            tempTrace = *itr;
            if(tempTrace->traceIsValid()){
                //debug++;
                startIdx = tempTrace->getStartIndex();
                length = tempTrace->getTraceLength();
                lastRaisPos = 0; lastFallPos = 0;
                //parses trace x-positions
                for(j=0; j<length; j++){
                    xPos = (int)tempTrace->getRaisingEdge(j);
                    if(xPos != iWrongPixelValue){
                        totIncrement = (startIdx+j)*nbOfCol3ch+(3*xPos);
                        bufferColor[totIncrement] = 0;
                        bufferColor[totIncrement+1] = 255;
                        bufferColor[totIncrement+2] = 0;
                        lastRaisPos = xPos;
                    }   
                    else{
                        totIncrement = (startIdx+j)*nbOfCol3ch+(3*lastRaisPos);
                        bufferColor[totIncrement] = 100;
                        bufferColor[totIncrement+1] = 0;
                        bufferColor[totIncrement+2] = 100;
                    }       
                    //xPos = (int)tempTrace->getFallingEdges()[j];
                    xPos = (int)tempTrace->getFallingEdge(j);
                    if(xPos != iWrongPixelValue){
                        totIncrement = (startIdx+j)*nbOfCol3ch+3*xPos;
                        bufferColor[totIncrement] = 0;
                        bufferColor[totIncrement+1] = 0;
                        bufferColor[totIncrement+2] = 255;
                        lastFallPos = xPos;
                    }   
                    else{
                        totIncrement = (startIdx+j)*nbOfCol3ch+(3*lastFallPos);
                        bufferColor[totIncrement] = 0;
                        bufferColor[totIncrement+1] = 100;
                        bufferColor[totIncrement+2] = 100;
                    }
                }
            }
        }
    }
    //printf("%i traces drawn", debug); //debug
    
    //prepare header
    h.ucBitsPerPxl = vaParameters.getAcqFormat();
    h.uiLinesPerRing = nbOfLines;
    h.usPxlPerLine = nbOfCol;
    h.dummy = 0;
    h.dummy2 = 0;
    h.dummy3 = 0;
    
    //write file
    sprintf(pcFileName, "%s%s%s%i.raw", vaParameters.projectPath(),
                                        vaRINGDATAPATH,
                                        vaRINGANDEDGESFILENAME,
                                        vaParameters.getRingNumber());
    FILE *outputFile = fopen (pcFileName, "wb");
    fwrite(&h, 1, sizeof(vaDataHeader), outputFile);
    fwrite(bufferColor,nbOfLines, nbOfCol3ch, outputFile);
    fclose(outputFile);
    
}
