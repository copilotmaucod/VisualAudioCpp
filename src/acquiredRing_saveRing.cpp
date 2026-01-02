/*-------------------------------------------------------
 acquiredRing_savering.cpp

 Sylvain Stotzer
 Version 1.0
 created: 20.03.06 Fribourg
 last modified: 

 Part of the acquiredRing class.
 Functions: encapsulate the digitalized ring image
 This file contains only the methods to save the rings with extracted edges superimposed
---------------------------------------------------------*/

#include "acquiredRing.h"
#include "va_last_h.h"  //BAPST
#include <stdio.h>

/*--------------------------------------------------------
saveRingWithEdges: save one ring with the edges in colors
---------------------------------------------------------*/
void acquiredRing::saveRingWithEdges(long				nbSamples,
								edgePosition_t*		extract_val,
								edgePosition_t*		edge_topExtern,
								edgePosition_t*		edge_topIntern,
								edgePosition_t*		edge_bottomExtern,
								edgePosition_t*		edge_bottomIntern) 
{
	unsigned int iStatus;			//Number of Bytes saved in ringx.bin File
	FILE *pRingFile;			//File Pointer ringx.bin File
	char pcFileName[vaPATHLENGTH+vaNAMELENGTH] ;	//File name & path
	char pcSeqNum[vaCHARNUMLENGTH];		// number of file saved
	const char* pcProjectPath=vaParameters.projectPath();
	vaCameraImageTyp* tmpRingLine;

	//create Filenamestring
	strcpy(pcFileName,pcProjectPath);
	//strcat(pcFileName,"/");
	strcat(pcFileName,vaRINGDATAPATH);
	strcat(pcFileName,vaRINGANDEDGESFILENAME);

	_itoa(vaParameters.getRingNumber(),pcSeqNum,10);
	strcat(pcFileName,pcSeqNum);
	strcat(pcFileName,".raw");

	vaLog.PrintEmptyLine();
	vaLog.Print(vaDebug, "¦    Saving Ring Data to File:                             ¦\n");
	vaLog.Print(vaDebug, "¦ %s \n",pcFileName);

	//Open File
	if ((pRingFile=fopen(pcFileName,"wb+"))==NULL){
		vaLog.PrintMsgWithID(Error_OpeningFileID_102,pcFileName);
	}
	//if no error
	else{
		//Write header in File
		size_t nbBytesToSave=prImageData->rHeader.uiLinesPerRing*
						  prImageData->rHeader.usPxlPerLine*sizeof(vaCameraImageTyp);
		size_t nbBytesPerLineFor3Channels=3*prImageData->rHeader.usPxlPerLine*sizeof(vaCameraImageTyp);

		iStatus = fwrite(prImageData,1,sizeof(vaRingDataHeader),pRingFile);

		
		// init temporary ring
		if((tmpRingLine = (vaCameraImageTyp*)malloc(nbBytesPerLineFor3Channels))==NULL)
		{
			vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, 
					"ring table: cannot save debug file with edges");
			return;
		}

		// copy original image in 3 channels
		long lLineIndex, lColIndex, lLineAdress;

		for(lLineIndex=0; lLineIndex<vaParameters.getLinesPerRing(); lLineIndex++)
		{
			lLineAdress=lLineIndex*vaParameters.getPxlPerLine();
			for(lColIndex=0; lColIndex<vaParameters.getPxlPerLine(); lColIndex++)
			{
				tmpRingLine[lColIndex*3]=prImageData->pvaValues[lLineAdress+lColIndex];
				tmpRingLine[lColIndex*3+1]=prImageData->pvaValues[lLineAdress+lColIndex];
				tmpRingLine[lColIndex*3+2]=prImageData->pvaValues[lLineAdress+lColIndex];
			}
			drawEdgeInFile(tmpRingLine, nbSamples, lLineIndex, extract_val,colorTotalExtract, true);
			drawEdgeInFile(tmpRingLine, nbSamples, lLineIndex, edge_topExtern,colorTopExtern);
			drawEdgeInFile(tmpRingLine, nbSamples, lLineIndex, edge_topIntern,colorTopIntern);
			if(!vaParameters.hasOneTracePerGroove())
			{
				drawEdgeInFile(tmpRingLine, nbSamples, lLineIndex, edge_bottomExtern,colorBottomExtern);
				drawEdgeInFile(tmpRingLine, nbSamples, lLineIndex, edge_bottomIntern,colorBottomIntern);
			}
			iStatus += fwrite(tmpRingLine,1, nbBytesPerLineFor3Channels, pRingFile);
		}

		if(iStatus!=3*nbBytesToSave+sizeof(vaRingDataHeader))
		{	
			vaLog.PrintMsgWithID(Error_CreatingFileID_104, pcFileName);
			vaLog.Print(vaDebug, "Problem while saving ring: %i bytes saved instead of %i\n",iStatus, nbBytesToSave);
		}
		else
			vaLog.Print(vaDebug, "¦    Number of bytes saved %i\n",iStatus);

		free(tmpRingLine);
	}
	//Close File
	fclose(pRingFile);
	// delete[] pcProjectPath;
	//delete[] pcFileName;
	//delete[] pcSeqNum;
	vaLog.PrintEmptyLine();
}

/*--------------------------------------------------------
saveRingWithEdges: save one ring with the edges in colors
---------------------------------------------------------*/
void acquiredRing::saveRingWithEdges(VA_traceCollection	traceCollection) 
{
	unsigned int iStatus;			//Number of Bytes saved in ringx.bin File
	FILE *pRingFile;			//File Pointer ringx.bin File
	char pcFileName[vaPATHLENGTH+vaNAMELENGTH];	//File name & path
	char pcSeqNum[vaCHARNUMLENGTH];		// number of file saved
	const char* pcProjectPath=vaParameters.projectPath();
	vaCameraImageTyp* tmpRingLine;
	pVATrace pCurrentTrace;
	
	//create Filenamestring
	strcpy(pcFileName,pcProjectPath);
	//strcat(pcFileName,"/");
	strcat(pcFileName,vaRINGDATAPATH);
	strcat(pcFileName,vaRINGANDEDGESFILENAME);

	_itoa(vaParameters.getRingNumber(),pcSeqNum,10);
	strcat(pcFileName,pcSeqNum);
	strcat(pcFileName,".raw");

	vaLog.PrintEmptyLine();
	vaLog.Print(vaDebug, "¦    Saving Ring Data to File:                             ¦\n");
	vaLog.Print(vaDebug, "¦ %s \n",pcFileName);

	//Open File
	if ((pRingFile=fopen(pcFileName,"wb+"))==NULL){
		vaLog.PrintMsgWithID(Error_OpeningFileID_102,pcFileName);
	}
	//if no error
	else{
		//Write header in File
		size_t nbBytesToSave=prImageData->rHeader.uiLinesPerRing*
						  prImageData->rHeader.usPxlPerLine*sizeof(vaCameraImageTyp);
		size_t nbBytesPerLineFor3Channels=3*prImageData->rHeader.usPxlPerLine*sizeof(vaCameraImageTyp);

		iStatus = fwrite(prImageData,1,sizeof(vaRingDataHeader),pRingFile);

		// init temporary ring
		if((tmpRingLine = (vaCameraImageTyp*)malloc(nbBytesPerLineFor3Channels))==NULL)
		{
			vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, 
					"ring table: cannot save debug file with edges");
			return;
		}

		// copy original image in 3 channels
		long lLineIndex, lColIndex, lLineAdress;

		for(lLineIndex=0; lLineIndex<vaParameters.getLinesPerRing(); lLineIndex++)
		{
			lLineAdress=lLineIndex*vaParameters.getPxlPerLine();
			for(lColIndex=0; lColIndex<vaParameters.getPxlPerLine(); lColIndex++)
			{
				tmpRingLine[lColIndex*3]=prImageData->pvaValues[lLineAdress+lColIndex];
				tmpRingLine[lColIndex*3+1]=prImageData->pvaValues[lLineAdress+lColIndex];
				tmpRingLine[lColIndex*3+2]=prImageData->pvaValues[lLineAdress+lColIndex];
			}

			// loop over the valid traces collection to draw the edges line by line
			traceCollection.itrStart();
			while(traceCollection.itrHasMoreElement())
			{
				pCurrentTrace=traceCollection.itrGetNextTrace();
				// draw the cut traces, do not draw the incomplete traces
				if(pCurrentTrace->getTraceState()!=vaIncomplete
					&& lLineIndex>=pCurrentTrace->getStartTime()
					&& lLineIndex<pCurrentTrace->getStopTime())
				{
					//draw begin or end of trace
					if(lLineIndex==pCurrentTrace->getStartTime())
						drawLimitOfTrace(tmpRingLine, 0,
									pCurrentTrace->getStopTime()-lLineIndex, 
									pCurrentTrace->getRaisingEdges(), pCurrentTrace->getFallingEdges(), 
									colorTotalExtract);
					if(lLineIndex==pCurrentTrace->getStopTime()-1)
						drawLimitOfTrace(tmpRingLine, pCurrentTrace->getStopTime()-pCurrentTrace->getStartTime(),
									0,
									pCurrentTrace->getRaisingEdges(), pCurrentTrace->getFallingEdges(), 
									colorTotalExtract);

					drawEdgeInFile(tmpRingLine, pCurrentTrace->getStopTime(), lLineIndex-pCurrentTrace->getStartTime(), 
									pCurrentTrace->getRaisingEdges(),colorTopExtern);
					drawEdgeInFile(tmpRingLine, pCurrentTrace->getStopTime(), lLineIndex-pCurrentTrace->getStartTime(), 
									pCurrentTrace->getFallingEdges(),colorTopIntern);
				}
			}

			// loop over the invalid traces collection to draw the edges line by line
			traceCollection.itrStart_UnvalidTracesList();
			while(traceCollection.itrHasMoreElement_UnvalidTracesList())
			{
				pCurrentTrace=traceCollection.itrGetNextTrace_UnvalidTracesList();
				// draw the cut traces
				if(pCurrentTrace->getTraceState()!=vaIncomplete
					&& lLineIndex>=pCurrentTrace->getStartTime()
					&& lLineIndex<pCurrentTrace->getStopTime())
				{
					//draw begin or end of trace
					if(lLineIndex==pCurrentTrace->getStartTime())
						drawLimitOfTrace(tmpRingLine, 0,
									pCurrentTrace->getStopTime()-lLineIndex, 
									pCurrentTrace->getRaisingEdges(), pCurrentTrace->getFallingEdges(), 
									colorTotalExtract);
					if(lLineIndex==pCurrentTrace->getStopTime()-1)
						drawLimitOfTrace(tmpRingLine, pCurrentTrace->getStopTime()-pCurrentTrace->getStartTime(),
									0,
									pCurrentTrace->getRaisingEdges(), pCurrentTrace->getFallingEdges(), 
									colorTotalExtract);

					// draw trace
					drawEdgeInFile(tmpRingLine, pCurrentTrace->getStopTime(), lLineIndex-pCurrentTrace->getStartTime(), 
									pCurrentTrace->getRaisingEdges(),colorTopExtern);
					drawEdgeInFile(tmpRingLine, pCurrentTrace->getStopTime(), lLineIndex-pCurrentTrace->getStartTime(), 
									pCurrentTrace->getFallingEdges(),colorTopIntern);
				}
			}
			iStatus += fwrite(tmpRingLine,1, nbBytesPerLineFor3Channels, pRingFile);
		}

		if(iStatus!=3*nbBytesToSave+sizeof(vaRingDataHeader))
		{	
			vaLog.PrintMsgWithID(Error_CreatingFileID_104, pcFileName);
			vaLog.Print(vaDebug, "Problem while saving ring: %i bytes saved instead of %i\n",iStatus, nbBytesToSave);
		}
		else
			vaLog.Print(vaDebug, "¦    Number of bytes saved %i\n",iStatus);

		free(tmpRingLine);
	}
	//Close File
	fclose(pRingFile);
	//delete[] pcProjectPath;
	//delete[] pcFileName;
	//delete[] pcSeqNum;
	vaLog.PrintEmptyLine();
}

/*--------------------------------------------------------
drawEdgeInFile: draw one edge points collection over the 
                one line of the binary image with the desired color
---------------------------------------------------------*/
void acquiredRing::drawEdgeInFile(vaCameraImageTyp* tmpRing, 
							  long nbSamples,
							  long lLineIndex, 
							  edgePosition_t* edge, 
							  const unsigned char* edgeColor, 
							  bool divideByTwo)
{
	//int iLineSize=vaParameters.getPxlPerLine();
	int iPixIndex;
	long l;

	if(divideByTwo)
	{
		// divide by two for the total extraction
		for(l=lLineIndex; l<nbSamples; l+=vaParameters.getLinesPerRing())
		{
			iPixIndex=(int)(edge[l]/2);
			if(iPixIndex>=0 && iPixIndex<vaParameters.getPxlPerLine())
			{
				tmpRing[3*iPixIndex]=edgeColor[0];
				tmpRing[3*iPixIndex+1]=edgeColor[1];
				tmpRing[3*iPixIndex+2]=edgeColor[2];
			}
//			else
//				vaLog.PrintMsgWithID(Error_BadExtractedPosINSaveDebugRingID_163, vaParameters.getRingNumber(), l, edge[l]);
		}
	}
	else
	{
		// keep the edge position for each edge individually
		for(l=lLineIndex; l<nbSamples; l+=vaParameters.getLinesPerRing())
		{
			iPixIndex=(int)(edge[l]);
			if(iPixIndex>=0 && iPixIndex<vaParameters.getPxlPerLine())
			{
				tmpRing[3*iPixIndex]=edgeColor[0];
				tmpRing[3*iPixIndex+1]=edgeColor[1];
				tmpRing[3*iPixIndex+2]=edgeColor[2];
			}
//			else
//				vaLog.PrintMsgWithID(Error_BadExtractedPosINSaveDebugRingID_163, vaParameters.getRingNumber(), l, edge[l]);
		}
	}
}

/*--------------------------------------------------------
drawLimitOfTrace: draw one horizontal line at the 
					beginning and end of the trace
---------------------------------------------------------*/
void acquiredRing::drawLimitOfTrace(vaCameraImageTyp* tmpRing, 
							  long startLineIndex,
							  long stopLineIndex,
							  edgePosition_t* startEdge, 
							  edgePosition_t* stopEdge, 
							  const unsigned char* edgeColor)
{
	int iLineSize=vaParameters.getPxlPerLine();
	int iPixIndex;
	int iIncrement=1;
	int i=startLineIndex;
	int iStartPos=iWrongPixelValue, iStopPos=iWrongPixelValue;
	if(stopLineIndex-startLineIndex<0)
	{
		iIncrement=-1;
	}

	// look for first start value
	while(i!=stopLineIndex && startEdge[i]==iWrongPixelValue)
		i+=iIncrement;

	if(startEdge[i]!=iWrongPixelValue)
		iStartPos=(int)(startEdge[i]);

	// look for first stop value
	i=startLineIndex;
	while(i!=stopLineIndex && stopEdge[i]==iWrongPixelValue)
		i+=iIncrement;

	if(stopEdge[i]!=iWrongPixelValue)
		iStopPos=(int)(stopEdge[i]);

	if(iStopPos==iWrongPixelValue && iStartPos==iWrongPixelValue)
		return;
	// set default values if necessary
	if(iStartPos==iWrongPixelValue )
		iStartPos=max(0, iStartPos-20);
	if(iStopPos==iWrongPixelValue)
		iStopPos=min(iLineSize, iStartPos+20);

	// keep the edge position for each edge individually
	for(iPixIndex=iStartPos; iPixIndex<iStopPos; iPixIndex++)
	{
		tmpRing[3*iPixIndex]=edgeColor[0];
		tmpRing[3*iPixIndex+1]=edgeColor[1];
		tmpRing[3*iPixIndex+2]=edgeColor[2];
	}
}


//lionel added dor BDRS

/*--------------------------------------------------------
saveRingWithEdges: save one ring with the edges in colors
---------------------------------------------------------*/
/*void acquiredRing::saveRingWithTraces(VA_traceCollection	traceCollection) 
{
	int iStatus;			//Number of Bytes saved in ringx.bin File
	FILE *pRingFile;			//File Pointer ringx.bin File
	char* pcFileName= new char[vaPATHLENGTH+vaNAMELENGTH];	//File name & path
	char* pcSeqNum= new char[vaCHARNUMLENGTH];		// number of file saved
	char* pcProjectPath=vaParameters.getProjectPath();
	vaCameraImageTyp* tmpRingLine;
	pVATrace pCurrentTrace;
	
	//create Filenamestring
	strcpy(pcFileName,pcProjectPath);
	strcat(pcFileName,"/");
	strcat(pcFileName,vaRINGDATAPATH);
	strcat(pcFileName,vaRINGANDEDGESFILENAME);

	_itoa(vaParameters.getRingNumber(),pcSeqNum,10);
	strcat(pcFileName,pcSeqNum);
	strcat(pcFileName,".raw");

	vaLog.PrintEmptyLine();
	vaLog.Print(vaDebug, "¦    Saving Ring Data to File:                             ¦\n");
	vaLog.Print(vaDebug, "¦ %s \n",pcFileName);

	//Open File
	if ((pRingFile=fopen(pcFileName,"wb+"))==NULL){
		vaLog.PrintMsgWithID(Error_OpeningFileID_102,pcFileName);
	}
	//if no error
	else{
		//Write header in File
		size_t nbBytesToSave=prImageData->rHeader.uiLinesPerRing*
						  prImageData->rHeader.usPxlPerLine*sizeof(vaCameraImageTyp);
		size_t nbBytesPerLineFor3Channels=3*prImageData->rHeader.usPxlPerLine*sizeof(vaCameraImageTyp);

		iStatus = fwrite(prImageData,1,sizeof(vaRingDataHeader),pRingFile);

		// init temporary ring
		if((tmpRingLine = (vaCameraImageTyp*)malloc(nbBytesPerLineFor3Channels))==NULL)
		{
			vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, 
					"ring table: cannot save debug file with edges");
			return;
		}

		// copy original image in 3 channels
		long lLineIndex, lColIndex, lLineAdress;

		for(lLineIndex=0; lLineIndex<vaParameters.getLinesPerRing(); lLineIndex++)
		{
			lLineAdress=lLineIndex*vaParameters.getPxlPerLine();
			for(lColIndex=0; lColIndex<vaParameters.getPxlPerLine(); lColIndex++)
			{
				tmpRingLine[lColIndex*3]=prImageData->pvaValues[lLineAdress+lColIndex];
				tmpRingLine[lColIndex*3+1]=prImageData->pvaValues[lLineAdress+lColIndex];
				tmpRingLine[lColIndex*3+2]=prImageData->pvaValues[lLineAdress+lColIndex];
			}

			// loop over the valid traces collection to draw the edges line by line
			traceCollection.itrStart();
			while(traceCollection.itrHasMoreElement())
			{
				pCurrentTrace=traceCollection.itrGetNextTrace();
				// draw the cut traces, do not draw the incomplete traces
				if(pCurrentTrace->getTraceState()!=vaIncomplete
					&& lLineIndex>=pCurrentTrace->getStartTime()
					&& lLineIndex<pCurrentTrace->getStopTime())
				{
					//draw begin or end of trace
					if(lLineIndex==pCurrentTrace->getStartTime())
						drawLimitOfTrace(tmpRingLine, 0,
									pCurrentTrace->getStopTime()-lLineIndex, 
									pCurrentTrace->getRaisingEdges(), pCurrentTrace->getFallingEdges(), 
									colorTotalExtract);
					if(lLineIndex==pCurrentTrace->getStopTime()-1)
						drawLimitOfTrace(tmpRingLine, pCurrentTrace->getStopTime()-pCurrentTrace->getStartTime(),
									0,
									pCurrentTrace->getRaisingEdges(), pCurrentTrace->getFallingEdges(), 
									colorTotalExtract);

					drawEdgeInFile(tmpRingLine, pCurrentTrace->getStopTime(), lLineIndex-pCurrentTrace->getStartTime(), 
									pCurrentTrace->getRaisingEdges(),colorTopExtern);
					drawEdgeInFile(tmpRingLine, pCurrentTrace->getStopTime(), lLineIndex-pCurrentTrace->getStartTime(), 
									pCurrentTrace->getFallingEdges(),colorTopIntern);
				}
			}

			// loop over the invalid traces collection to draw the edges line by line
			traceCollection.itrStart_UnvalidTracesList();
			while(traceCollection.itrHasMoreElement_UnvalidTracesList())
			{
				pCurrentTrace=traceCollection.itrGetNextTrace_UnvalidTracesList();
				// draw the cut traces
				if(pCurrentTrace->getTraceState()!=vaIncomplete
					&& lLineIndex>=pCurrentTrace->getStartTime()
					&& lLineIndex<pCurrentTrace->getStopTime())
				{
					//draw begin or end of trace
					if(lLineIndex==pCurrentTrace->getStartTime())
						drawLimitOfTrace(tmpRingLine, 0,
									pCurrentTrace->getStopTime()-lLineIndex, 
									pCurrentTrace->getRaisingEdges(), pCurrentTrace->getFallingEdges(), 
									colorTotalExtract);
					if(lLineIndex==pCurrentTrace->getStopTime()-1)
						drawLimitOfTrace(tmpRingLine, pCurrentTrace->getStopTime()-pCurrentTrace->getStartTime(),
									0,
									pCurrentTrace->getRaisingEdges(), pCurrentTrace->getFallingEdges(), 
									colorTotalExtract);

					// draw trace
					drawEdgeInFile(tmpRingLine, pCurrentTrace->getStopTime(), lLineIndex-pCurrentTrace->getStartTime(), 
									pCurrentTrace->getRaisingEdges(),colorTopExtern);
					drawEdgeInFile(tmpRingLine, pCurrentTrace->getStopTime(), lLineIndex-pCurrentTrace->getStartTime(), 
									pCurrentTrace->getFallingEdges(),colorTopIntern);
				}
			}
			iStatus += fwrite(tmpRingLine,1, nbBytesPerLineFor3Channels, pRingFile);
		}

		if(iStatus!=3*nbBytesToSave+sizeof(vaRingDataHeader))
		{	
			vaLog.PrintMsgWithID(Error_CreatingFileID_104, pcFileName);
			vaLog.Print(vaDebug, "Problem while saving ring: %i bytes saved instead of %i\n",iStatus, nbBytesToSave);
		}
		else
			vaLog.Print(vaDebug, "¦    Number of bytes saved %i\n",iStatus);

		free(tmpRingLine);
	}
	//Close File
	fclose(pRingFile);
	delete[] pcProjectPath;
	delete[] pcFileName;
	delete[] pcSeqNum;
	vaLog.PrintEmptyLine();
}*/
