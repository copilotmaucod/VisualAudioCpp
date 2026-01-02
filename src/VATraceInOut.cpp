#include <stdio.h>
#include "VAtraceInOut.h"
#include "BDRS.h"
#include "BDRStraceExtraction.h"
#include "va_last_h.h"  //BAPST

	
/*******************************************
* Constructor / destructor
********************************************/
VA_traceInOut::VA_traceInOut(){}

VA_traceInOut::~VA_traceInOut(){}


// returns the file path for the traces ouput files
const char* VA_traceInOut::getTraceFilePath()
{
	strcpy(pcTraceFile,vaParameters.projectPath());
  // delete[] pcProjectPath;
	//strcat(pcTraceFile,"/");
	strcat(pcTraceFile,vaTRACESPATH);
	return pcTraceFile;
}

//returns the trace filename for the global trace file
const char* VA_traceInOut::getTraceFileName()
{
	strcpy(pcTraceFile,getTraceFilePath());
	strcat(pcTraceFile,vaTRACEFILENAME);
	return pcTraceFile;
}

/*******************************************
* Save the global caracteristics
********************************************/
void VA_traceInOut::initTraceFile(const char* comment)
{
	FILE *pTraceFile;
	char* charPosition;
	char cFirstLine[vaTRACECOMMENTLENGTH];	

	// Open Trace File for writing
	pTraceFile=fopen(getTraceFileName(),"wt+");
	if(!pTraceFile)
		vaLog.PrintMsgWithID(Error_OpeningFileID_102, getTraceFileName());

	// save tag + version No + comment
	memcpy(cFirstLine, vaTRACEFILETAG, strlen(vaTRACEFILETAG));
	charPosition=cFirstLine+strlen(vaTRACEFILETAG);
	memcpy(charPosition, ",", 1);
	charPosition++;
	memcpy(charPosition, vaTRACEFILEVERSION, strlen(vaTRACEFILEVERSION));
	charPosition+=strlen(vaTRACEFILEVERSION);
	memcpy(charPosition, ",", 1);
	charPosition++;
	int commentSize=min(strlen(comment), vaTRACECOMMENTLENGTH -
                                         strlen(vaTRACEFILETAG) -
                                         strlen(vaTRACEFILEVERSION) - 4);
	memcpy(charPosition, comment, commentSize);
	charPosition+=commentSize;
	memcpy(charPosition, "\n\0",2);
	fputs(cFirstLine, pTraceFile);

	//	nbr of traces, initilized at 0 with blanks to update the value easily
	fputs("0          \n",pTraceFile);

	// nbr of trace/groove
	if(vaParameters.hasOneTracePerGroove())
		fprintf(pTraceFile, "%i\n", 1);
	else
		fprintf(pTraceFile, "%i\n", 2);

	// nbr of samples/ring
	fprintf(pTraceFile, "%li\n", vaParameters.getLinesPerRing());
	if(fclose(pTraceFile))
		vaLog.PrintMsgWithID(Error_ClosingFileID_103, getTraceFileName());
	//delete[] cFirstLine;
}

/*******************************************
* Updates the number of traces at the second
* line of the global trace file.
********************************************/
void VA_traceInOut::updateNumberOfTraces(long nbOfTraces)
{
	FILE *pTraceFile;
	char cCurrentParam[vaTRACECOMMENTLENGTH];
	char stringNbOfTraces[vaTRACECOMMENTLENGTH];	

	sprintf(stringNbOfTraces, "%li", nbOfTraces);

	// Open Trace File in writing mode
	if(!vaParameters.getDiscIsShrunk()) //lionel changed for compat with BDRS
		pTraceFile=fopen(getTraceFileName(),"r+t");
	else
		pTraceFile=fopen(getTraceFileNameForBDRS(),"r+t");
	if(!pTraceFile)
		vaLog.PrintMsgWithID(Error_OpeningFileID_102, getTraceFileName());

	fgets(cCurrentParam,vaTRACECOMMENTLENGTH,pTraceFile);

	// updating the traces nbr
	if(fseek(pTraceFile, strlen(cCurrentParam)+1, SEEK_SET)!=0)
		vaLog.PrintMsgWithID(Error_WritingFileID_105, getTraceFileName());
	if(fputs(stringNbOfTraces, pTraceFile)<0)
		vaLog.PrintMsgWithID(Error_WritingFileID_105, getTraceFileName());

	if(fclose(pTraceFile))
		vaLog.PrintMsgWithID(Error_ClosingFileID_103, getTraceFileName());
	//delete[] stringNbOfTraces;
}

/**************************************************
* Save a trace description in the global trace file
***************************************************/
void VA_traceInOut::saveTrace(pVATrace trace)
{
	FILE *pTraceFile;

	// Open Trace File in append mode
	pTraceFile=fopen(getTraceFileName(),"at");

// save trace informations
	// ID
	fputs(vaTRACEFILETAG, pTraceFile);
	fprintf(pTraceFile, "%s\n",trace->getStringTraceIndex());

	// begin and end of trace
	int iStart=0, iStop=0;
	while(trace->getRaisingEdges()[iStart]==iWrongPixelValue && 
							iStart< trace->lastValidSampleRaisingIndex)
		iStart++;
	while(trace->getFallingEdges()[iStop]==iWrongPixelValue &&
							iStop<trace->lastValidSampleFallingIndex)
		iStop++;

	fprintf(pTraceFile, "%ld,",iStart+trace->lStartTime);
	if(iStart< trace->lastValidSampleRaisingIndex)
		fprintf(pTraceFile, "%f,",trace->getRaisingEdges()[iStart]);
	else
		fprintf(pTraceFile, "%f,",(float)iWrongPixelValue);
	fprintf(pTraceFile, "%ld,",iStop+trace->lStartTime);
	if(iStop<trace->lastValidSampleFallingIndex)
		fprintf(pTraceFile, "%f,",trace->getFallingEdges()[iStop]);
	else
		fprintf(pTraceFile, "%f,",(float)iWrongPixelValue);
	fprintf(pTraceFile, "%ld,",
            trace->lastValidSampleRaisingIndex+trace->lStartTime);
	if(trace->lastValidSampleRaisingIndex!=-1)
		fprintf(pTraceFile, "%f,",
                trace->getRaisingEdges()[trace->lastValidSampleRaisingIndex]);
	else
		fprintf(pTraceFile, "%f,",(float)iWrongPixelValue);
	fprintf(pTraceFile, "%ld,",
            trace->lastValidSampleFallingIndex+trace->lStartTime);
	if(trace->lastValidSampleFallingIndex!=-1)
		fprintf(pTraceFile, "%f\n",
                trace->getFallingEdges()[trace->lastValidSampleFallingIndex]);
	else
		fprintf(pTraceFile, "%f\n",(float)iWrongPixelValue);

	//link on other trace
	fprintf(pTraceFile, "%d\n", trace->linkedTrace);

	// outter neighbors
	tlIteratorType traceIterator=trace->outterNeighborsList.begin();
	while(traceIterator != trace->outterNeighborsList.end())
	{
		if((*traceIterator)->getTraceState()!=vaIncomplete &&
			trace->getTimeOverlapping(*traceIterator)>
            2*vaParameters.getMinCutTraceLength())
		{
			fprintf(pTraceFile, "%s",(*traceIterator)->getStringTraceIndex());
			if(traceIterator != trace->outterNeighborsList.end())
				fprintf(pTraceFile, ",");
		}
		traceIterator++;
	}
	fprintf(pTraceFile, "\n");

	// inner neighbors
	traceIterator=trace->innerNeighborsList.begin();
	while(traceIterator != trace->innerNeighborsList.end())
	{
		if((*traceIterator)->getTraceState()!=vaIncomplete &&
			trace->getTimeOverlapping(*traceIterator)>
            2*vaParameters.getMinCutTraceLength())
		{
			fprintf(pTraceFile, "%s",(*traceIterator)->getStringTraceIndex());
			if(traceIterator != trace->innerNeighborsList.end())
				fprintf(pTraceFile, ",");
		}
		traceIterator++;
	}
	fprintf(pTraceFile, "\n");

	// nbr of samples
	large_index_t nbOfSamples=1+max(trace->lastValidSampleFallingIndex, 
									trace->lastValidSampleFallingIndex) -
                                    min(iStart, iStop);
	fprintf(pTraceFile, "%li\n",nbOfSamples);

	// offset
	fprintf(pTraceFile, "%li\n",vaParameters.getCurrentRingOffset());
	
	fclose(pTraceFile);

	saveTraceBinaryFile(trace);
}

/*******************************************
* save the binary file containing all the 
* edge positions of a trace
********************************************/
void VA_traceInOut::saveTraceBinaryFile(pVATrace trace)
{
	FILE *pTraceBinaryFile;
	long count;

	char pcTraceFile[vaPATHLENGTH+vaNAMELENGTH];

	//opening new binary trace file
	strcpy(pcTraceFile,getTraceFilePath());
	strcat(pcTraceFile,"/");
	strcat(pcTraceFile,trace->getStringTraceIndex());
	strcat(pcTraceFile,".txt");

	pTraceBinaryFile=fopen(pcTraceFile,"wb");
	if(!pTraceBinaryFile)
		vaLog.PrintMsgWithID(Error_CreatingFileID_104, pcTraceFile);

	count=fwrite(trace->p_raisingEdges,sizeof(edgePosition_t),
                 trace->currentPosIndex,pTraceBinaryFile);
	if(count!=trace->currentPosIndex)
		vaLog.PrintMsgWithID(Error_WritingFileID_105, pcTraceFile);
	count=fwrite(trace->p_fallingEdges,sizeof(edgePosition_t), 
                 trace->currentPosIndex,pTraceBinaryFile);
	if(count!=trace->currentPosIndex)
		vaLog.PrintMsgWithID(Error_WritingFileID_105, pcTraceFile);
	fclose(pTraceBinaryFile);
}

/*******************************************
* Load trace: displays the content of 
* the global trace file
********************************************/
void VA_traceInOut::loadTraceFile()
{
	FILE *pTraceFile;
	char cTemp[vaTRACECOMMENTLENGTH];
	int iTemp, iNbOfTraces;

	// Open Trace File for writing
	pTraceFile=fopen(getTraceFileName(),"rt");
	if(!pTraceFile)
		vaLog.PrintMsgWithID(Error_OpeningFileID_102, getTraceFileName());

	// read tag + version No + comment
	fgets(cTemp,vaTRACECOMMENTLENGTH, pTraceFile);
	printf("tag: %s\n", cTemp); fflush(stdout);

	// read nbr of traces
	fscanf(pTraceFile,"%i", &iNbOfTraces);
	printf("Nb of traces: %i\n", iNbOfTraces); fflush(stdout);

	// read nbr of trace/groove
	fscanf(pTraceFile,"%i", &iTemp);
	printf("Nb of traces/groove: %i\n", iTemp); fflush(stdout);

	// raed nbr of samples/ring
	fscanf(pTraceFile,"%i", &iTemp);
	printf("Nb of samples/ring: %i\n", iTemp); fflush(stdout);

	for (int i=0; i< iNbOfTraces; i++)
		loadTrace(pTraceFile);

	fclose(pTraceFile);
	//delete[] cTemp;
}

void VA_traceInOut::loadTrace(FILE *pTraceFile)
{
	char cTemp [vaMAXSTRINGLENGTH];
	int iTemp;
	float dTemp;
	char cNextValueBuffer[vaTRACECOMMENTLENGTH];
  char* cNextValue = cNextValueBuffer;
	char cNextIndex[vaTRACECOMMENTLENGTH];

	fgets(cTemp, vaTRACECOMMENTLENGTH, pTraceFile);
	fgets(cTemp, vaTRACECOMMENTLENGTH, pTraceFile);
	cTemp[strlen(cTemp)-1]='\0';
	printf("\nTrace index: %s\n",&cTemp[strlen(vaTRACEFILETAG)]);fflush(stdout);

	// begin and end of trace
	fgets(cNextValue,vaTRACECOMMENTLENGTH, pTraceFile);
	for(int i=1; i<5; i++)
	{
		cNextValue=getNextInt(cNextValue,&iTemp);
		cNextValue=getNextToken(cNextValue,cNextIndex);
		dTemp=atof(cNextIndex);
		printf("%s (%i, %f)\n", i<3?"Begin":"End", iTemp, dTemp);fflush(stdout);
	}

	//link on other trace
	fscanf(pTraceFile, "%d", &iTemp);
	printf("otherTrace: %i\n", iTemp); fflush(stdout);

	// outter neighbors
	fgets(cTemp,vaTRACECOMMENTLENGTH, pTraceFile);
	fgets(cTemp,vaMAXSTRINGLENGTH, pTraceFile);
	cNextValue=getNextToken(cTemp,cNextIndex);
	while(cNextValue)
	{
		printf("outter neigbhor: %s\n", cNextIndex); fflush(stdout);
		cNextValue=getNextToken(cNextValue,cNextIndex);
	}
	if(strlen(cTemp)>0)
		printf("outter neigbhor: %s\n", cNextIndex); fflush(stdout);

	// inner neighbors
	fgets(cTemp,vaMAXSTRINGLENGTH, pTraceFile);
	cNextValue=getNextToken(cTemp,cNextIndex);
	while(cNextValue)
	{
		printf("inner neigbhor: %s\n", cNextIndex); fflush(stdout);
		cNextValue=getNextToken(cNextValue,cNextIndex);
	}
	if(strlen(cTemp)>0)
		printf("inner neigbhor: %s\n", cNextIndex); fflush(stdout);

	// nbr of samples
	fscanf(pTraceFile, "%d", &iTemp);
	printf("Nb Of samples:: %i\n", iTemp); fflush(stdout);

	// offset
	fscanf(pTraceFile, "%d", &iTemp);
	printf("offset: %i\n", iTemp); fflush(stdout);
	//delete[] cNextIndex; delete[] cTemp;
}

/*****************************************************************
* getNextToken: get the next value as a char pointer in a CSV file
******************************************************************/
char* VA_traceInOut::getNextToken(char* stringValue, char *returnValue)
{
	char* cNextValue=strstr(stringValue,",");
	if(cNextValue)
	{
		strncpy(returnValue, stringValue, cNextValue-stringValue);
		returnValue[cNextValue-stringValue]='\0';
		return cNextValue+1;
	}
	else
	{
		strcpy(returnValue, stringValue);
		returnValue[strlen(stringValue)-1]='\0';
	}
	return NULL;
}

/***********************************************
* getNextInt: get the next value in a CSV file
************************************************/
char* VA_traceInOut::getNextInt(char* stringValue, int* returnValue)
{
	char* cNextValue=strstr(stringValue,",");

	if(cNextValue)
	{
		*returnValue = atoi(stringValue);
		return cNextValue+1;
	}
	else
		*returnValue=atoi(stringValue);
	return NULL;
}



//lionel added for BDRS
/*******************************************************************
* saveTracesForBDRS: save the traces from list doubleTraceCollection 
*******************************************************************/
int VA_traceInOut::saveTracesForBDRS(BDRSdoubleTraceListType *traces){
    FILE *pTraceFile;
    char cTemp [vaTRACECOMMENTLENGTH];
    int counter, iStatus;
    BDRSdoubleTraceListIteratorType traceIterator;

    // Open Trace File for writing
    //printf("opening file\n"); fflush(stdout);
    pTraceFile=fopen(getTraceFileNameForBDRS(),"r");
    //printf("file pointer: %i\n",(int)pTraceFile); fflush(stdout);
    if(!pTraceFile)
        vaLog.PrintMsgWithID(Error_OpeningFileID_102, getTraceFileNameForBDRS());
    // read tag + version No + comment
    fgets(cTemp,vaTRACECOMMENTLENGTH, pTraceFile);
    // read nbr of traces
    fscanf(pTraceFile,"%i", &counter);
    
    iStatus = fclose(pTraceFile);
    if(iStatus)
        printf("error closing file: %s\n", getTraceFileNameForBDRS());

    traceIterator = traces->begin();
    while(traceIterator != traces->end()){
        //printf("counter: %i\n",counter); fflush(stdout);
        if(!((*traceIterator)->getOuterNHood()->empty()  &&
             (*traceIterator)->getInnerNHood()->empty())){   
            //trace is valid and has at least 1 neighbour
            saveTraceForBDRS(*traceIterator);
            counter++;
            updateNumberOfTraces(counter);
        }
        traceIterator++;
    }
    return counter;
    //printf("counter: %i\n",counter); fflush(stdout);
}

/*******************************************
* save the binary file containing all the 
* edge positions of a trace
********************************************/
void VA_traceInOut::saveTraceBinaryFileForBDRS(pBDRSdoubleTrace doubleTrace){
    FILE *pTraceFile;
    pBDRStraceExtracted trace;
    long count;
    int iStatus;

    char pcTraceFile[vaPATHLENGTH+vaNAMELENGTH];

    //outerTrace
    if(doubleTrace->getOuterTrace() != NULL){
        trace = doubleTrace->getOuterTrace();
        strcpy(pcTraceFile, getTraceFilePath());
        strcat(pcTraceFile, "/");
        strcat(pcTraceFile, doubleTrace->getStringTraceIndex());
        strcat(pcTraceFile, "_O.bin");

        pTraceFile = fopen(pcTraceFile,"wb");
        if(!pTraceFile){
            vaLog.PrintMsgWithID(Error_CreatingFileID_104, pcTraceFile);
        }

        count = fwrite(trace->getRaisingEdge(), sizeof(edgePosition_t), 
                       trace->getTraceLength(), pTraceFile);
        if(count != trace->getTraceLength()){
            vaLog.PrintMsgWithID(Error_WritingFileID_105, pcTraceFile);
        }
        count = fwrite(trace->getFallingEdge(), sizeof(edgePosition_t), 
                       trace->getTraceLength(), pTraceFile);
        if(count != trace->getTraceLength()){
            vaLog.PrintMsgWithID(Error_WritingFileID_105, pcTraceFile);
        }
        fclose(pTraceFile);
    }
    
    //innerTrace
    if(doubleTrace->getInnerTrace() != NULL){
        trace = doubleTrace->getInnerTrace();
        strcpy(pcTraceFile, getTraceFilePath());
        strcat(pcTraceFile, "/");
        strcat(pcTraceFile, doubleTrace->getStringTraceIndex());
        strcat(pcTraceFile, "_I.bin");

        pTraceFile = fopen(pcTraceFile,"wb");
        if(!pTraceFile){
            vaLog.PrintMsgWithID(Error_CreatingFileID_104, pcTraceFile);
        }

        count = fwrite(trace->getRaisingEdge(), sizeof(edgePosition_t), 
                       trace->getTraceLength(), pTraceFile);
        if(count != trace->getTraceLength()){
            vaLog.PrintMsgWithID(Error_WritingFileID_105, pcTraceFile);
        }
        count = fwrite(trace->getFallingEdge(), sizeof(edgePosition_t), 
                       trace->getTraceLength(), pTraceFile);
        if(count != trace->getTraceLength()){
            vaLog.PrintMsgWithID(Error_WritingFileID_105, pcTraceFile);
        }

        iStatus = fclose(pTraceFile);
        if(iStatus)
            printf("error closing file: %s\n", pcTraceFile);
    }
}

/**************************************************
* Save a trace description in the global trace file
***************************************************/
void VA_traceInOut::saveTraceForBDRS(pBDRSdoubleTrace doubleTrace){
	FILE *pTraceFile;
	long StartIdx, StopIdx;
	int traceLength, nbOfOutterNeighbours, nbOfInnerNeighbours, iStatus;
	BDRSdoubleTraceListIteratorType itr;
    pBDRStraceExtracted trace;
    double mostLeftPos1, mostLeftPos2, mostRightPos1, mostRightPos2;

	// Open Trace File in append mode
    //printf("opening file\n");
	pTraceFile=fopen(getTraceFileNameForBDRS(),"at");
    //printf("file pointer: %i\n",(int)pTraceFile); fflush(stdout);
// save trace informations

	// Trace ID
	fprintf(pTraceFile, "%s\n", doubleTrace->getStringTraceIndex());
	//start and stop times
	fprintf(pTraceFile, "%d,", doubleTrace->getStartTime());
    fprintf(pTraceFile, "%d\n", doubleTrace->getStopTime());
    //meanWidth
    fprintf(pTraceFile, "%f,", doubleTrace->getMeanSize());
    fprintf(pTraceFile, "%f\n", doubleTrace->getQuality());
    
	// coordinates|  startTime, startRaisingShift, startRaisingPos, startFallingShift, startFallingPos
	// outer      |  stopTime, stopRaisingShift, stopRaisingPos, stopFallingShift, stopFallingPos
	if(doubleTrace->getOuterTrace()==NULL){
        //printf("no outer trace\n");
        fprintf(pTraceFile, "\n");
        mostLeftPos1 = DBL_MAX;
        mostRightPos1 = 0;
    }
    else{
        //printf("outer trace features\n");
        trace = doubleTrace->getOuterTrace();
        trace->reinitLastValidPos();
        traceLength = trace->getTraceLength();
        StartIdx = trace->getStartIndex();
        StopIdx = StartIdx+ traceLength -1;
        fprintf(pTraceFile, "%ld,", StartIdx);
        //fprintf(pTraceFile, "%f,", trace->getRaisingEdge(0));
        //fprintf(pTraceFile, "%f,", trace->getFallingEdge(0));
        fprintf(pTraceFile, "%f,", trace->getFirstRaisingPos());
        fprintf(pTraceFile, "%f,", trace->getFirstFallingPos());
        fprintf(pTraceFile, "%ld,", StopIdx);
        fprintf(pTraceFile, "%f,", trace->getLastRaisingPos());
        fprintf(pTraceFile, "%f,", trace->getLastFallingPos());
        fprintf(pTraceFile, "%d\n", trace->getLastValidSampleIndex());
        mostLeftPos1 = trace->getMostLeftPos();
        mostRightPos1 = trace->getMostRightPos();
    }
    // coordinates|  startTime, startRaisingShift, startRaisingPos, startFallingShift, startFallingPos
    // inner      |  stopTime, stopRaisingShift, stopRaisingPos, stopFallingShift, stopFallingPos
    if(doubleTrace->getInnerTrace()==NULL){
        //printf("no inner trace\n");
        fprintf(pTraceFile, "\n");
        mostLeftPos2 = DBL_MAX;
        mostRightPos2 = 0;
    }
    else{
        //printf("inner trace features\n");
        trace = doubleTrace->getInnerTrace();
        trace->reinitLastValidPos();
        traceLength = trace->getTraceLength();
        StartIdx = trace->getStartIndex();
        StopIdx = StartIdx+ traceLength -1;
        fprintf(pTraceFile, "%ld,", StartIdx);
        //fprintf(pTraceFile, "%f,", trace->getRaisingEdge(0));
        //fprintf(pTraceFile, "%f,", trace->getFallingEdge(0));
        fprintf(pTraceFile, "%f,", trace->getFirstRaisingPos());
        fprintf(pTraceFile, "%f,", trace->getFirstFallingPos());
        fprintf(pTraceFile, "%ld,", StopIdx);
        fprintf(pTraceFile, "%f,", trace->getLastRaisingPos());
        fprintf(pTraceFile, "%f,", trace->getLastFallingPos());
        fprintf(pTraceFile, "%d\n", trace->getLastValidSampleIndex());
        mostLeftPos2 = trace->getMostLeftPos();
        mostRightPos2 = trace->getMostRightPos();
    }
    //printf("trace characteristics\n");
    //characteristics
    fprintf(pTraceFile, "%f,", doubleTrace->getTopMaxMagnitude());
    fprintf(pTraceFile, "%f\n", doubleTrace->getTopStdDeviation());
    fprintf(pTraceFile, "%f,", doubleTrace->getBottomMaxMagnitude());
    fprintf(pTraceFile, "%f\n", doubleTrace->getBottomStdDeviation());
    fprintf(pTraceFile, "%f,", min(mostLeftPos1, mostLeftPos2));
    fprintf(pTraceFile, "%f\n", max(mostRightPos1, mostRightPos2));
    //neighbourhood

	
	// outter neighbors
    //printf("outer neighbourhood\n");
    nbOfOutterNeighbours = 0;
	itr = doubleTrace->getOuterNHood()->begin();
	while(itr != doubleTrace->getOuterNHood()->end()){
		nbOfOutterNeighbours++;
		fprintf(pTraceFile, "%s,",(*itr)->getStringTraceIndex());
		itr++;
	}
	fprintf(pTraceFile, "\n");
	fprintf(pTraceFile, "%d\n",nbOfOutterNeighbours);

	// inner neighbors
    //printf("inner neighbourhood\n");
    nbOfInnerNeighbours = 0;
	itr = doubleTrace->getInnerNHood()->begin();
	while(itr != doubleTrace->getInnerNHood()->end()){
		nbOfInnerNeighbours++;
		fprintf(pTraceFile, "%s,",(*itr)->getStringTraceIndex());
		itr++;
	}
	fprintf(pTraceFile, "\n");
	fprintf(pTraceFile, "%d\n",nbOfInnerNeighbours);

	//add a spce in the end
	fprintf(pTraceFile, "\n");
	
	iStatus = fclose(pTraceFile);

    if(iStatus)
        printf("error closing file: %s\n", getTraceFileNameForBDRS());

	saveTraceBinaryFileForBDRS(doubleTrace);
}

/*******************************************
* Save the global caracteristics
********************************************/
void VA_traceInOut::initTraceFileForBDRS()
{
	FILE *pTraceFile;
	char* charPosition;
	char cFirstLine [vaTRACECOMMENTLENGTH];	

	// Open Trace File for writing
	pTraceFile=fopen(getTraceFileNameForBDRS(),"wt+");
	if(!pTraceFile)
		vaLog.PrintMsgWithID(Error_OpeningFileID_102, 
                             getTraceFileNameForBDRS());

	// save tag + version No + comment
	memcpy(cFirstLine, vaTRACEFILETAG, strlen(vaTRACEFILETAG));
	charPosition=cFirstLine+strlen(vaTRACEFILETAG);
	memcpy(charPosition, ",", 1);
	charPosition++;
	memcpy(charPosition, vaTRACEFILEVERSION, strlen(vaTRACEFILEVERSION));
	charPosition+=strlen(vaTRACEFILEVERSION);
	memcpy(charPosition, "\n\0",2);
	fputs(cFirstLine, pTraceFile);

	//	nbr of traces, initilized at 0 with blanks to update the value easily
	fputs("0          \n",pTraceFile);

	// nbr of trace/groove
	if(vaParameters.hasOneTracePerGroove())
		fprintf(pTraceFile, "%i\n", 1);
	else
		fprintf(pTraceFile, "%i\n", 2);

	// nbr of samples/ring
	fprintf(pTraceFile, "%li\n\n", vaParameters.getLinesPerRing());
	if(fclose(pTraceFile))
		vaLog.PrintMsgWithID(Error_ClosingFileID_103, 
                             getTraceFileNameForBDRS());
}

//returns the trace filename for the global trace file for BDRS
const char* VA_traceInOut::getTraceFileNameForBDRS(){

    sprintf(pcTraceFileBDRS, "%s%s%i_%s",getTraceFilePath(),
                                         vaBDRSTRACEFILENAME,
                                         vaParameters.getCurrentChunkNumber()+1,
                                         vaTRACEFILENAME);  
                                      
	return pcTraceFileBDRS;
}
