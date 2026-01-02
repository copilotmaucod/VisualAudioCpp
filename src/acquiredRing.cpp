/*-------------------------------------------------------
 acquiredRing.cpp

 Sylvain Stotzer
 created: 18.11.03 Fribourg

Functions: encapsulate the digitalized ring image
Methods are provided to:
- get the ring data from the camera or from a file 
- apply preprocessing smoothing of the ring image
- access the ring data 

---------------------------------------------------------*/

#include <stdio.h>
#include "acquiredRing.h"
#include "corruptedPixelMap.h"
#include <math.h>  // BAPST added
#include "va_last_h.h"  //BAPST
#include <vector> //MARIOTTI: to compute median
#include <iostream>

acquiredRing::acquiredRing(void) 
{
	is2ndPassRing=false;
	strcpy(pcImageFileExtension,".raw");
}

/**********************************************************
// constructor used to encapsulates the initialization line
**********************************************************/
acquiredRing::acquiredRing(acquiredRing* originalRing, vaCameraImageTyp* line)
{
	nbOfCol= originalRing->getNbOfColumns();
	nbOfLines=1;
	is2ndPassRing=false;
	if((prImageData = (vaRingDataTable*)malloc(sizeof(vaRingDataTable)))==NULL)
	{
		vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "acquired ring (in acquiredRing)");
		exit(EXIT_FAILURE);
	}
	prImageData->pvaValues=line;
	prImageData->rHeader.usPxlPerLine=nbOfCol;
  updateCache();
}

/**********************************************************
// constructor used to copy the ring for the second pass segmentation
// must be created before any mean operation
**********************************************************/
acquiredRing::acquiredRing(acquiredRing* originalRing)
{
	is2ndPassRing=true;
	if((prImageData = (vaRingDataTable*)malloc(sizeof(vaRingDataTable)))==NULL)
	{
		vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "acquired ring (in acquiredRing)");
		exit(EXIT_FAILURE);
	}
	memcpy(&prImageData->rHeader, &originalRing->prImageData->rHeader, sizeof(vaRingDataHeader));

	long sizeOfRing=prImageData->rHeader.uiLinesPerRing*
						prImageData->rHeader.usPxlPerLine*sizeof(vaCameraImageTyp);
	if((prImageData->pvaValues = (vaCameraImageTyp*)malloc(sizeOfRing))==NULL)
	{
		vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "image data (in acquiredRing)");
		exit(EXIT_FAILURE);
	}
	memcpy(prImageData->pvaValues, originalRing->prImageData->pvaValues, sizeOfRing);
	nbOfLines =(large_index_t)prImageData->rHeader.uiLinesPerRing;
	nbOfCol = (small_index_t)prImageData->rHeader.usPxlPerLine;
  updateCache();
	checknCorrectFirstLine();
}

acquiredRing::~acquiredRing()
{
	freeMemory();
}

void acquiredRing::freeMemory()  // should be private (?)
{
	if(prImageData!=NULL)
	{
		free(prImageData->pvaValues);
		free(prImageData);
	}
	prImageData=NULL;
  updateCache();  
}

/***********************************
* generate a new ring for the 2nd pass segmentation
***********************************/
acquiredRing* acquiredRing::get2ndPassRing()
{
	return new acquiredRing(this);
}

void acquiredRing::checknCorrectFirstLine()
{
	float sum0=0;
	float sum5=0; 
	float sum50=0;
	float sumLast=0;
	for(int i=0; i<nbOfCol;i++)
	{
		sum0+=this->getPixel(0,i);
		sum5+=this->getPixel(5,i);
		sum50+=this->getPixel(50,i);
		sumLast+=this->getPixel(nbOfLines-1,i);
	}
	double mean0=sum0/nbOfCol;
	double mean5=sum5/nbOfCol;
	double mean50=sum50/nbOfCol;
	double meanLast=sumLast/nbOfCol;

	if(mean0>250 || fabs(meanLast-mean0) > 10+10*fabs(meanLast-mean50))
	// BAPST abs -> fabs
	{
	// correct first line
		long lLastLineIndex=(nbOfLines-1)*nbOfCol;
		vaLog.PrintMsgWithID(Warning_BadFirstLineID_12);
		for(int i=0; i<nbOfCol;i++)
		{
			prImageData->pvaValues[i]=(prImageData->pvaValues[i+nbOfCol]+
							prImageData->pvaValues[i+lLastLineIndex])/2;
		}
	}
	if(fabs(meanLast-mean5) > 10+10*fabs(meanLast-mean50))
	{
		vaLog.PrintMsgWithID(Warning_FirstLinesTooDarkID_13);
		vaLog.Print(vaDebug, "Average pixel value on line 0: %f\n",mean0);
		vaLog.Print(vaDebug, "Average pixel value on line 5: %f\n",mean5);
		vaLog.Print(vaDebug, "Average pixel value on line 50: %f\n",mean50);
		vaLog.Print(vaDebug, "Average pixel value on line %i: %f\n",nbOfLines-1, meanLast);
	}
}

/***********************************
* init: preprocessing applied on the image
***********************************/

void acquiredRing::init()
{
	nbOfLines =(large_index_t)prImageData->rHeader.uiLinesPerRing;
	nbOfCol = (small_index_t)prImageData->rHeader.usPxlPerLine;
	
	checknCorrectFirstLine();

	//inverse sides .. is it really useful?
	if(!vaParameters.filmIsNegativ())
		invertColor();

	if(!is2ndPassRing)
	{
		if(vaParameters.useCorruptedPixelMap())
		{
			copima.createCorruptedPixMap(prImageData->pvaValues,nbOfLines,nbOfCol);
		}

		if(vaParameters.correctImageWithCorruptedPixMap())
		{
			copima.createCorrectedImageWithoutCorruptedPix(prImageData->pvaValues,nbOfLines,nbOfCol);
		}

		// image smoothing
		if(vaParameters.getPartialMeanFilterLength()>0)
		{	
			partialMeanFilterFile(vaParameters.getPartialMeanFilterLength(), 25, 8, 2);		
			partialMeanFilterFile(vaParameters.getPartialMeanFilterLength()/2, 12, 2, 2);
		}
		
		if(vaParameters.getPartialMeanBeforeAfterFilterLength()>0)
		{	
			partialMeanBeforeAfterFilterFile();		
		}

		if(vaParameters.getMeanFilterLength()>0)
			weightedMeanFilterFile(vaParameters.getMeanFilterLength(),true);
	}
}

/*
 * Creates a dummy ring used to initialize the traces positions for the groove reconstruction.
 *
 * In:
 * startIndex: index around which the initialization line must be computed.
 * nbLinesForInit: the number of lines around startIndex used to compute the initialization line.
 *
 * Out:
 * The dummy ring used to initialize the traces positions.
 *
 * MARIOTTI:
 * Before the dummy ring was computed using the average of the 2*nbLinesForInit lines
 * around startIndex. Now it is computed using the median values.
 */
acquiredRing* acquiredRing::getInitialisationRing(long startIndex, 
												  long nbLinesForInit)
{
	vector<int> lines[nbOfCol];	//MARIOTTI
	vaCameraImageTyp* initialisationLine;
	int i=0;

	// allocate memory to initialisationLine
	if((initialisationLine = (vaCameraImageTyp*)malloc(nbOfCol*sizeof(vaCameraImageTyp)))==NULL)
	{
		vaLog.PrintMsgWithID(	Error_MemoryAllocationID_101,
								"image data in getInitialisationRing");
		exit(EXIT_FAILURE);
	}

	//Intensities are added to the vector corresponding to the pixel position
	for (int j= nbOfLines+startIndex-nbLinesForInit; j<=nbOfLines+startIndex+nbLinesForInit; j++) {
		int jj = j%nbOfLines;
		for (i=0; i<nbOfCol; i++) {
			lines[i].push_back((int)(getPixel(jj,i)));
		}
	}

	//Sort intensities and put median values into initialisationLine
	for (i=0; i<nbOfCol; i++) {
		sort(lines[i].begin(), lines[i].end());
		initialisationLine[i] = lines[i][nbLinesForInit];
	}

	return new acquiredRing(this, initialisationLine);
}

void acquiredRing::getImageFromCamera()
{
	vaLog.Print("¦[    Opening Image from camera                           ]¦\n");
	printf("Opening Image from camera\n"); fflush(stdout);
	if((prImageData = (vaRingDataTable*)malloc(sizeof(vaRingDataTable)))==NULL)
	{
		vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "acquired ring (in acquiredRing)");
		exit(EXIT_FAILURE);
	}
	vaCamera->grabAndReturnData(prImageData);
  updateCache();
//	init();
}

int acquiredRing::getImageFromFile(){

	FILE *pDataFile;							// File Pointer ringx.bin File
	char pcFileName[vaNAMELENGTH+vaPATHLENGTH];	// File name & path
	char pcFileNameTmp[vaNAMELENGTH+vaPATHLENGTH];	// File name & path
	char pcSeqNum[vaCHARNUMLENGTH];				// number of file saved

	int iStatus = 0;
	clock_t start, finish;
	double  duration; 

	start = clock();

	vaLog.Print("¦[    Opening Image Inputfile                             ]¦\n");
	printf("Opening Image Inputfile");
	//fflush(stdout);

	// allocate memory
	if((prImageData = (vaRingDataTable*)malloc(sizeof(vaRingDataTable)))==NULL)
	{
		vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "image data (in getImageFromFile).\n");
		exit(EXIT_FAILURE);
	}
	
	//create Filenamestring
	strcpy(pcFileName,vaParameters.projectPath());
	//strcat(pcFileName,"/");
	strcat(pcFileName,vaRINGDATAPATH);
	strcat(pcFileName,vaRINGFILENAME);
	
	_itoa(vaParameters.getRingNumber(),pcSeqNum,10);
	strcat(pcFileName,pcSeqNum);

	strcpy(pcFileNameTmp, pcFileName);
	strcat(pcFileName, pcImageFileExtension);

	//Open File
	if ((pDataFile=fopen(pcFileName,"rb"))==NULL){

		bool bOpeningerror=true;
		
		//MARIOTTI: try using the other file extension
		if(strcmp(pcImageFileExtension, ".raw")==0)
			strcpy(pcImageFileExtension, ".bin");	// use old file extension: *.bin
		else
			strcpy(pcImageFileExtension, ".raw");	// use new file extension: *.raw

		strcat(pcFileNameTmp, pcImageFileExtension);
		if ((pDataFile=fopen(pcFileNameTmp,"rb"))==NULL) //was only "rb". lionel
			bOpeningerror=true;
		else
			bOpeningerror=false;

		if(bOpeningerror)
		{
			vaLog.PrintMsgWithID(Error_OpeningFileID_102, pcFileName);
			//lionel added for compatibility with BDRS
			if(vaParameters.getDiscIsShrunk())      
				return (0);
			else
				exit(EXIT_FAILURE);
		}
	}

	iStatus = fread(prImageData,1,sizeof(vaRingDataHeader),pDataFile);
	if(prImageData->rHeader.uiLinesPerRing<vaParameters.getMinLinesPerRing() ||
		prImageData->rHeader.uiLinesPerRing>vaParameters.getMaxLinesPerRing())
	{
		if(prImageData->rHeader.uiLinesPerRing-vaParameters.getLinesPerRingTolerance()
				<(unsigned)theoreticalSamplesPerRing65K
			&& prImageData->rHeader.uiLinesPerRing+vaParameters.getLinesPerRingTolerance()
				>(unsigned)theoreticalSamplesPerRing65K)
		{
			vaLog.PrintMsgWithID(Warning_BadNbOfLinesInIniFile_16,
					vaParameters.getTheoreticalLinesPerRing(), 
					prImageData->rHeader.uiLinesPerRing,
					theoreticalSamplesPerRing65K);
			vaParameters.setTheoreticalLinesPerRing(theoreticalSamplesPerRing65K);
		}
		else
		if(prImageData->rHeader.uiLinesPerRing-vaParameters.getLinesPerRingTolerance()
					<(unsigned)theoreticalSamplesPerRing130K
			&& prImageData->rHeader.uiLinesPerRing+vaParameters.getLinesPerRingTolerance()
					>(unsigned)theoreticalSamplesPerRing130K)
		{
			vaLog.PrintMsgWithID(Warning_BadNbOfLinesInIniFile_16,
					vaParameters.getTheoreticalLinesPerRing(), 
					prImageData->rHeader.uiLinesPerRing,
					theoreticalSamplesPerRing130K);
			vaParameters.setTheoreticalLinesPerRing(theoreticalSamplesPerRing130K);
		}
		else
		if(prImageData->rHeader.uiLinesPerRing-vaParameters.getLinesPerRingTolerance()
					<(unsigned)theoreticalSamplesPerRing50K
			&& prImageData->rHeader.uiLinesPerRing+vaParameters.getLinesPerRingTolerance()
					>(unsigned)theoreticalSamplesPerRing50K)
		{
			vaLog.PrintMsgWithID(Warning_BadNbOfLinesInIniFile_16,
					vaParameters.getTheoreticalLinesPerRing(), 
					prImageData->rHeader.uiLinesPerRing,
					theoreticalSamplesPerRing50K);
			vaParameters.setTheoreticalLinesPerRing(theoreticalSamplesPerRing50K);
		}
		else
		{
			vaLog.PrintMsgWithID(Error_BadNbOfLinesInIniFileID_123, 
				vaParameters.getTheoreticalLinesPerRing(), prImageData->rHeader.uiLinesPerRing);
			exit(EXIT_FAILURE);
		}
	}
	if((prImageData->pvaValues = (vaCameraImageTyp*)
						malloc(prImageData->rHeader.uiLinesPerRing*
						prImageData->rHeader.usPxlPerLine*sizeof(vaCameraImageTyp)))==NULL)
	{
		vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "image data in getImageFromFile");
		exit(EXIT_FAILURE);
	}

	vaParameters.setLinesPerRing(prImageData->rHeader.uiLinesPerRing);
	iStatus = fread(prImageData->pvaValues,
					prImageData->rHeader.uiLinesPerRing*sizeof(vaCameraImageTyp),
					prImageData->rHeader.usPxlPerLine,
					pDataFile);
	if(iStatus)
		iStatus = prImageData->rHeader.uiLinesPerRing*
				prImageData->rHeader.usPxlPerLine*sizeof(vaCameraImageTyp);

  updateCache();
	vaLog.Print(vaInfo, "¦  Number of ImageData read %i\n",iStatus);
	finish = clock();
	duration=double(finish-start);
	vaLog.Print(vaInfo, "¦ in sec: %e \n\n",duration/1000);
	fclose(pDataFile);

	return iStatus;
}

/*********************************************************
* Operations on the ring image
 ********************************************************/
void acquiredRing::invertColor()
{
	large_index_t dataSize=nbOfLines*nbOfCol;
	int iMaxColor = (int)(pow(2.0f, vaParameters.getAcqFormat())-1);
	for (large_index_t i=0; i<dataSize; i++)
		prImageData->pvaValues[i]=iMaxColor - prImageData->pvaValues[i];
}

/*********************************************************
* Filtering methods
*********************************************************/


/********************************************************************************
* weightedMeanFilterFile
********************************************************************************/
void acquiredRing::weightedMeanFilterFile(small_index_t filterSize, bool weightedMean)
{
// mean is performed on 2*filterSize+1 lines
    large_index_t lineIdxMinusFilterSize; 
	large_index_t totalSize=nbOfLines*nbOfCol;
	vaCameraImageTyp* initialTable=new vaCameraImageTyp[totalSize];
	float* coeff = new float[2*filterSize+1];
	int initTableIndex,tableIndex;
	edgePosition_t tmpValue;
	int lineIndex,colIndex;
	int i;

	printf("\r\t\t\t\t\t\t\t\t\t\rApplying mean filter size %u", filterSize); fflush(stdout);
	// compute the coefficients
	// with sum(coeff)==1
	if(weightedMean)
	{
		//pour filterSize==2 => 1/4 - 2/4 - 1/4
		//pour filterSize==3 => 1/9 - 2/9 - 3/9 - 2/9 - 1/9
		for(i=0; i<=filterSize; i++)
		{
			coeff[i]=(1.0+i)/((filterSize+1)*(filterSize+1));
			coeff[2*filterSize-i]=(1.0+i)/((filterSize+1)*(filterSize+1));
		}
	}
	else
		for(i=0; i<2*filterSize+1; i++)
			coeff[i]= 1.0/filterSize;
	
	memcpy(initialTable, &(prImageData->pvaValues[0]), totalSize*sizeof(vaCameraImageTyp));
	for(lineIndex=filterSize; lineIndex<nbOfLines-filterSize; lineIndex++)
	{
        lineIdxMinusFilterSize = lineIndex-filterSize;
		for(colIndex=0; colIndex< nbOfCol; colIndex++)
		{
			tmpValue=0;
			for(i=0; i<2*filterSize+1;i++)
				tmpValue+=coeff[i]*initialTable[(lineIdxMinusFilterSize+i)*nbOfCol+colIndex];
			prImageData->pvaValues[lineIndex*nbOfCol+colIndex]=(unsigned char)(tmpValue);
		}
	}

	// 2nd loop for the end of the array
	// thus the modulo is applied only on this part (time optimization)
	for(lineIndex=nbOfLines-filterSize; 
		lineIndex<=nbOfLines+filterSize; 
		lineIndex++)
	{
        lineIdxMinusFilterSize = lineIndex-filterSize;
		for(colIndex=0; colIndex< nbOfCol; colIndex++)
		{
			tmpValue=0;
			for(i=0; i<2*filterSize+1;i++)
			{
				initTableIndex=(lineIdxMinusFilterSize+i)%nbOfLines;
				tmpValue+=coeff[i]*initialTable[initTableIndex*nbOfCol+colIndex];
			}
			tableIndex=(lineIndex)%nbOfLines;
			prImageData->pvaValues[tableIndex*nbOfCol+colIndex]=(unsigned char)tmpValue;
		}
	}
	delete[] initialTable;
	delete[] coeff;

	if(vaParameters.saveDebugImageRings())
		vaCamera->saveRingData(prImageData, vaRINGDATAPATH, "afterMean");
}

/********************************************************************************
* partialMeanBeforeAfterFilterFile:
* remove only pixels that have a large difference with the mean of their surroundings
* replace these pixels with the surrounding average
********************************************************************************/

void acquiredRing::partialMeanBeforeAfterFilterFile()
{
// mean is performed on 2*filterSize+1 lines
	large_index_t totalSize=nbOfLines*nbOfCol;
	vaCameraImageTyp* initialTable=new vaCameraImageTyp[totalSize];
	int* meanBefore=new int[nbOfCol];
	int* meanAfter=new int[nbOfCol];
	int lineIndex,colIndex;
	int tmpIndex;
	long lChangedPixelCount=0;
	int tolerance=0;
	float fInverseFilterSize;	//	To replace divisions by multiplications
	float fInverseDoubleFilterSize;	//	To replace divisions by multiplications
	int filterSize=8;	// half size of the filter
	
	int iMaxIteration=8;
	for(int iter=0; iter<iMaxIteration;iter++)
	{
		if(iter==0)
		{	tolerance=100;	filterSize=8;	}
		if(iter==1)
		{	tolerance=50;	filterSize=8;	}
		if(iter==2)
		{	tolerance=30;	filterSize=5;	}		
		if(iter==3)
		{	tolerance=20;	filterSize=5;	}
		if(iter==4)
		{	tolerance=20;	filterSize=2;	}		
		if(iter==5)
		{	tolerance=10;	filterSize=2;	}		

		if(vaParameters.getTheoreticalLinesPerRing()==va130K)
			filterSize=filterSize*2;
		if(iter==6)
		{	tolerance=20;	filterSize=1;	}		
		if(iter==7)
		{	tolerance=5;	filterSize=1;	}
		fInverseFilterSize=1.0/filterSize;
		fInverseDoubleFilterSize=1.0/(2*filterSize);

		memcpy(initialTable, &(prImageData->pvaValues[0]), totalSize*sizeof(vaCameraImageTyp));

		// initialisation with the mean corresponding to the line "filterSize"
		for(colIndex=0; colIndex< nbOfCol; colIndex++)
		{
			meanBefore[colIndex] = 0;
			meanAfter[colIndex] = 0;
		}

		for(lineIndex=0; lineIndex<filterSize; lineIndex++)
		{
			for(colIndex=0; colIndex< nbOfCol; colIndex++)
			{
				meanBefore[colIndex] += initialTable[lineIndex*nbOfCol+colIndex];
				meanAfter[colIndex] += initialTable[(filterSize+lineIndex+1)*nbOfCol+colIndex];
			}
		}

		// loop on the whole image
		for(lineIndex=filterSize+1; 
			lineIndex<nbOfLines-filterSize; 
			lineIndex++)
		{
			tmpIndex=lineIndex*nbOfCol;
			for(colIndex=0; colIndex< nbOfCol; colIndex++)
			{
				meanBefore[colIndex] += initialTable[tmpIndex-nbOfCol+colIndex] 
					- initialTable[(lineIndex-filterSize-1)*nbOfCol+colIndex];
				meanAfter[colIndex] += initialTable[(lineIndex+filterSize)*nbOfCol+colIndex]
					- initialTable[tmpIndex+colIndex];

				//replace pixel if necessary  
				// BAPST fabs
				if((fabs(prImageData->pvaValues[tmpIndex+colIndex]
										- meanBefore[colIndex]*fInverseFilterSize) > tolerance) &&
					fabs(prImageData->pvaValues[tmpIndex+colIndex]
										- meanAfter[colIndex]*fInverseFilterSize) > tolerance &&
					fabs((meanBefore[colIndex]- meanAfter[colIndex])*fInverseFilterSize) < tolerance)
				{
					prImageData->pvaValues[tmpIndex+colIndex]= (unsigned char)(
							(meanBefore[colIndex] + meanAfter[colIndex])*fInverseDoubleFilterSize );
					lChangedPixelCount++;
				}
			}
		}

		// loop on the end of the file with a modulo check to avoid overflow
		for(lineIndex=nbOfLines-filterSize; 
			lineIndex<=nbOfLines+filterSize; 
			lineIndex++)
		{
			tmpIndex=(lineIndex%nbOfLines)*nbOfCol;
			for(colIndex=0; colIndex< nbOfCol; colIndex++)
			{
				meanBefore[colIndex] += initialTable[((lineIndex-1)%nbOfLines)*nbOfCol+colIndex] 
					- initialTable[(lineIndex-filterSize-1)*nbOfCol+colIndex];
				meanAfter[colIndex] += initialTable[((lineIndex+filterSize)%nbOfLines)*nbOfCol+colIndex]
					- initialTable[tmpIndex+colIndex];

				//replace pixel if necessary
				//BAPST fabs
				if((fabs(prImageData->pvaValues[tmpIndex+colIndex]
										- meanBefore[colIndex]*fInverseFilterSize) > tolerance) &&
					fabs(prImageData->pvaValues[tmpIndex+colIndex]
										- meanAfter[colIndex]*fInverseFilterSize) > tolerance &&
					fabs((meanBefore[colIndex]- meanAfter[colIndex])*fInverseFilterSize) < tolerance)
				{
					prImageData->pvaValues[tmpIndex+colIndex]= (unsigned char)(
							(meanBefore[colIndex] + meanAfter[colIndex])*fInverseDoubleFilterSize);
					lChangedPixelCount++;
				}
			}
		}
	vaLog.Print(vaDebug, "Mean before/after: Nb of modified points (size= %i , tol= %i): %i\n", 
		filterSize, tolerance, lChangedPixelCount);		//	DEBUG!!!
	}
	delete[] initialTable;
	delete[] meanBefore;
	delete[] meanAfter;

	if(vaParameters.saveDebugImageRings())
		vaCamera->saveRingData(prImageData, vaRINGDATAPATH, "afterPartialMeanBeforeAfter");
}

/********************************************************************************
* partialMeanFilterFile:
* remove only pixels that have a large difference with the mean of their surroundings
* replace these pixels with the surrounding average
********************************************************************************/

void acquiredRing::partialMeanFilterFile(small_index_t filterSize, int iMaxTolerance, 
										 int iMaxIteration, int iFactorForNextStep)
{
// mean is performed on 2*filterSize+1 lines
	large_index_t totalSize=nbOfLines*nbOfCol;
	vaCameraImageTyp* initialTable=new vaCameraImageTyp[totalSize];
	int* meanValue=new int[nbOfCol];
	int lineIndex,colIndex;
	int tmpIndex;
	long lChangedPixelCount=0;
	int tolerance=0;
	float fInverseDoubleFilterSize=1.0/(2*filterSize);	//	To replace divisions by multiplications

	printf("\r\t\t\t\t\t\t\t\t\t\rApplying partial mean filter size %u", filterSize); fflush(stdout);
	
	for(int iter=0; iter<iMaxIteration;iter++)
	{
		tolerance=iMaxTolerance-iFactorForNextStep*iter;
		if(tolerance<5)
			tolerance =5;
		memcpy(initialTable, &(prImageData->pvaValues[0]), totalSize*sizeof(vaCameraImageTyp));

		// initialisation with the mean corresponding to the line "filterSize"
		for(colIndex=0; colIndex< nbOfCol; colIndex++)
			meanValue[colIndex] = 0;

		for(lineIndex=0; lineIndex<filterSize; lineIndex++)
		{
			for(colIndex=0; colIndex< nbOfCol; colIndex++)
			{
				meanValue[colIndex] += initialTable[lineIndex*nbOfCol+colIndex]
							+ initialTable[(filterSize+lineIndex+1)*nbOfCol+colIndex];
			}
		}

		// loop on the whole image
		for(lineIndex=filterSize+1; 
			lineIndex<nbOfLines-filterSize; 
			lineIndex++)
		{
			tmpIndex=lineIndex*nbOfCol;
			for(colIndex=0; colIndex< nbOfCol; colIndex++)
			{
				meanValue[colIndex] += initialTable[tmpIndex-nbOfCol+colIndex] 
					- initialTable[(lineIndex-filterSize-1)*nbOfCol+colIndex]
					+ initialTable[(lineIndex+filterSize)*nbOfCol+colIndex]
					- initialTable[tmpIndex+colIndex];

				//replace pixel if necessary
				//BAPST fabs
				if(fabs(prImageData->pvaValues[tmpIndex+colIndex]
										- meanValue[colIndex]*fInverseDoubleFilterSize) > tolerance)
				{
					prImageData->pvaValues[tmpIndex+colIndex]= (unsigned char)(
					                    meanValue[colIndex]*fInverseDoubleFilterSize);
					lChangedPixelCount++;
				}
			}
		}

		// loop on the end of the file with a modulo check to avoid overflow
		for(lineIndex=nbOfLines-filterSize; 
			lineIndex<=nbOfLines+filterSize; 
			lineIndex++)
		{
			tmpIndex=(lineIndex%nbOfLines)*nbOfCol;
			for(colIndex=0; colIndex< nbOfCol; colIndex++)
			{
				meanValue[colIndex] += initialTable[((lineIndex-1)%nbOfLines)*nbOfCol+colIndex] 
					- initialTable[(lineIndex-filterSize-1)*nbOfCol+colIndex]
					+ initialTable[((lineIndex+filterSize)%nbOfLines)*nbOfCol+colIndex]
					- initialTable[tmpIndex+colIndex];

				//replace pixel if necessary
				// BAPST fabs
				if(fabs(prImageData->pvaValues[tmpIndex+colIndex]
										- meanValue[colIndex]*fInverseDoubleFilterSize) > tolerance)
				{
					prImageData->pvaValues[tmpIndex+colIndex]= (unsigned char) (
					                   meanValue[colIndex]*fInverseDoubleFilterSize);
					lChangedPixelCount++;
				}
			}
		}
	printf("Nb of points modified by the partial mean (with tolerance %i): %li\n", 
		tolerance, lChangedPixelCount);		 fflush(stdout);//	DEBUG!!!
	}
	delete[] initialTable;
	delete[] meanValue;

	if(vaParameters.saveDebugImageRings())
		vaCamera->saveRingData(prImageData, vaRINGDATAPATH, "afterPartialMean");
}

/*********************************************************
* Access methods
*********************************************************/
//
// get the value of one line of pixels in the digitalized image
// type change from vaCameraImageTyp to vaImageDataTyp;
//
void acquiredRing::getLine(large_index_t lineIndex, vaImageDataTyp* lineValues)
{
	if(lineIndex<nbOfLines)
		lineIndex=lineIndex*nbOfCol;
	else
		lineIndex=(lineIndex-nbOfLines)*nbOfCol;

	for(int i=0; i<nbOfCol; i++)
		lineValues[i]=prImageData->pvaValues[lineIndex+i];
}

//
// get a pointer to one line of pixels in the digitalized image
// used for the centering process
//
vaCameraImageTyp* acquiredRing::getPtrToLine(large_index_t lineIndex)
{
	if(lineIndex<nbOfLines)
		lineIndex=lineIndex*nbOfCol;
	else
	{
		lineIndex=(lineIndex-nbOfLines)*nbOfCol;
		std::cerr << "BOUH" << std::endl;
	}

	return &(prImageData->pvaValues[lineIndex]); 
}

//--------------------------------------------------
void acquiredRing::updateCache() {
   if     (prImageData==NULL) pvaCache=NULL;
   else   pvaCache=prImageData->pvaValues; 
}
