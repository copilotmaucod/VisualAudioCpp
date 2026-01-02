/*-------------------------------------------------------
 corruptedPixelMap.cpp

 Sylvain Stotzer
 created: 30.09.05 Fribourg
 last modified: 21.02.2006

 Functions: generate a map of the corrupted pixels 
			based on the image analysis:
			1) ring image is smoothed
			2) original image is compared to the smoothed image
			3) the pixels which are too different in both images are marked as corrupted

The map is then used as follows, either
- correction of the corrupted pixels by a linear interpolation of 
  the surroundings pixels (oin the tangential direction)
- the edge detection and groove reconstruction process check 
  whether the pixels are corrupted or not, in order to decide whether to use them

 possible optimization: check only every second column, 
			because in any case the access method (isCorrupted()) 
			checks if the surroundings pixels are corrupted
---------------------------------------------------------*/

#include "corruptedPixelMap.h"

#include <math.h>
#include <stdio.h>
#include "va_last_h.h"  //BAPST
#include "vaParameters.h"

corruptedPixelMap copima;
pixMapParams corruptedPixelMap::pixMap;
corruptedPixelMap::corruptedPixelMap()
{
	pixMap.corruptedMap=NULL;
	pixMap.lCorruptedPixelsCount=0;
}

/********************************************************************* 
* initCorruptedPixelMap: compute mean using all original values
* _originalImage: original image to map
* _nbOfLines: size of the originalImage
* _nbOfCol: size of the originalImage
*********************************************************************/
void corruptedPixelMap::initCorruptedPixelMap(vaCameraImageTyp* _originalImage,
												long _nbOfLines,
												small_index_t _nbOfCol)
{
	int iNbOfGreyLevels= (int)pow(2, static_cast<int>(vaParameters.getAcqFormat()));
	
	pixMap.filterSize=vaParameters.getCorruptedMapFilterSize();
	pixMap.nbOfLines=_nbOfLines;
	pixMap.nbOfCol=_nbOfCol;
	pixMap.totalSize=pixMap.nbOfLines*pixMap.nbOfCol;
	pixMap.originalImage=_originalImage;
	pixMap.lCorruptedPixelsCount=0;

	pixMap.diffLimit=5*pixMap.filterSize;
	pixMap.smallDefectThreshold=10*pixMap.filterSize;
	pixMap.smallDefectFixPart=vaParameters.getCorruptedMapSmallDefectFixPart();
	pixMap.smallDefectDynamicPart=vaParameters.getCorruptedMapSmallDefectDynamicPart()/iNbOfGreyLevels;
	pixMap.largeDefectThreshold=10*pixMap.filterSize;
	pixMap.largeDefectFixPart=vaParameters.getCorruptedMapLargeDefectFixPart();
	pixMap.largeDefectDynamicPart=vaParameters.getCorruptedMapLargeDefectDynamicPart()/iNbOfGreyLevels;

	if((pixMap.corruptedMap=(int*)realloc(pixMap.corruptedMap,	
										pixMap.totalSize*sizeof(int)))==NULL)
	{
		vaLog.PrintMsgWithID(Error_MemoryAllocationID_101,"pixMap.corruptedMap in corruptedPixelMap");
		exit(EXIT_FAILURE);
	}	
	initMapToFalse(pixMap.corruptedMap);
}

corruptedPixelMap::~corruptedPixelMap(void)
{
	freeMemory();
}

void corruptedPixelMap::initMapToFalse(int* tmpMap)
{
	unsigned long lineIndex, tmpIndex;
	int colIndex;
	
	for(lineIndex=0; lineIndex<pixMap.nbOfLines; lineIndex++)
	{
		tmpIndex=lineIndex*pixMap.nbOfCol;
		for(colIndex=0; colIndex< pixMap.nbOfCol; colIndex++)
			tmpMap[tmpIndex+colIndex]=false;
	}
}

void corruptedPixelMap::freeMemory()
{
	if(pixMap.corruptedMap)
		free(pixMap.corruptedMap);
	pixMap.corruptedMap=NULL;
}

/********************************************************************* 
* createCorrectedImageWithoutCorruptedPix: mean the corrupted pixel and put tue result in the original image
*********************************************************************/
void corruptedPixelMap::createCorrectedImageWithoutCorruptedPix(vaCameraImageTyp* _originalImage,
														long _nbOfLines, 
														small_index_t _nbOfCol)
{
	createCorruptedPixMap(_originalImage,_nbOfLines,_nbOfCol);
	getFilteredImage();
	if(vaParameters.saveDebugImageRings())
		saveCorruptedPixelMap("CorrectedImage");
}

/**********************************************************************/
void corruptedPixelMap::createCorruptedPixMap(vaCameraImageTyp* _originalImage,
												long _nbOfLines,
												small_index_t _nbOfCol)
{
	vaPixelState	pixState, currentAreaPixState=PIX_OK; //BAPST =PIX_OK
	int				nbLargeDefectPix=0;
	int				startColIndex=0, endColIndex;
	int				radialPixExtension=vaParameters.getCorruptedMapRadialPixExtension();
	int				minPixNbForLargeDefect
						=vaParameters.getCorruptedMapMinPixNbForLargeDefect();
	initCorruptedPixelMap(_originalImage,_nbOfLines,_nbOfCol);

	unsigned int	maxCol=pixMap.nbOfCol-radialPixExtension;
	float*			meanBefore=new float[maxCol];
	float*			meanAfter=new float[maxCol];
	unsigned long	lineIndex;
	unsigned int	colIndex;
	int				tmpIndexCurrent, tmpIndexBefore, tmpIndexAfter;
	// long			lChangedPixelCount=0; //BAPST unused

	smallDefectPixCounter=0;	//	statistics
	largeDefectPixCounter=0;		//	statistics
	printf("\r\t\t\t\t\t\t\t\t\t\rCreating COPIMA before/after filter size %u", pixMap.filterSize); fflush(stdout);

	// initialisation with the mean corresponding to the line "filterSize"
	for(colIndex=0; colIndex< maxCol; colIndex++)
	{
		meanBefore[colIndex] = 0;
		meanAfter[colIndex] = 0;
	}
	for(lineIndex=0; lineIndex<pixMap.filterSize; lineIndex++)
	{
		tmpIndexBefore=lineIndex*pixMap.nbOfCol;
		tmpIndexAfter=(pixMap.filterSize+lineIndex+1)*pixMap.nbOfCol;
		for(colIndex=0; colIndex< maxCol; colIndex++)
		{
			meanBefore[colIndex] += pixMap.originalImage[tmpIndexBefore+colIndex];
			meanAfter[colIndex] += pixMap.originalImage[tmpIndexAfter+colIndex];
		}
	}

	// loop on the whole image
	for(lineIndex=pixMap.filterSize+1; 
		lineIndex<pixMap.nbOfLines-pixMap.filterSize; 
		lineIndex++)
	{
		tmpIndexCurrent=lineIndex*pixMap.nbOfCol;
		tmpIndexBefore=(lineIndex-pixMap.filterSize-1)*pixMap.nbOfCol;
		tmpIndexAfter=(lineIndex+pixMap.filterSize)*pixMap.nbOfCol;

		for(colIndex=1; colIndex< maxCol; colIndex++)
		{
			meanBefore[colIndex] += pixMap.originalImage[tmpIndexCurrent-pixMap.nbOfCol+colIndex] 
				- pixMap.originalImage[tmpIndexBefore+colIndex];
			meanAfter[colIndex] += pixMap.originalImage[tmpIndexAfter+colIndex]
				- pixMap.originalImage[tmpIndexCurrent+colIndex];

			// check if corrupted
			pixState=checkIfCorrupted(pixMap.filterSize*pixMap.originalImage[tmpIndexCurrent+colIndex],
					meanBefore[colIndex], meanAfter[colIndex]);

			if(pixState==PIX_LARGEDEFECT_BLACKTOWHITE || pixState==PIX_LARGEDEFECT_WHITETOBLACK)
			{	
				nbLargeDefectPix++;
				if(nbLargeDefectPix==minPixNbForLargeDefect)
				{
					startColIndex=colIndex-minPixNbForLargeDefect-radialPixExtension;
					if(startColIndex<0)
						startColIndex=0;
				}
				currentAreaPixState=pixState;
			}
			else
			{
				// define large defect
				if(nbLargeDefectPix>=minPixNbForLargeDefect)
				{
					endColIndex=colIndex+radialPixExtension;
					if(endColIndex>=pixMap.nbOfCol)
						endColIndex=pixMap.nbOfCol-1;
					largeDefectPixCounter++;					
					setAreaCorrupted(lineIndex,lineIndex,
									startColIndex, endColIndex, currentAreaPixState);
				}
				nbLargeDefectPix=0;
				if(pixState==PIX_SMALLDEFECT)
				{	
					smallDefectPixCounter++;
					setAreaCorrupted(lineIndex-1, lineIndex+1, colIndex-1, colIndex+1, PIX_SMALLDEFECT);
				}
			}
		}
		
		// check if there is a large defect in the last columns
		if(nbLargeDefectPix>=minPixNbForLargeDefect)
		{
			endColIndex=pixMap.nbOfCol-1;
			setAreaCorrupted(lineIndex,lineIndex,
							startColIndex, endColIndex, currentAreaPixState);
		}
	}

	// loop on the end of the file with a modulo check to avoid overflow
	for(lineIndex=pixMap.nbOfLines-pixMap.filterSize; 
		lineIndex<=pixMap.nbOfLines+pixMap.filterSize; 
		lineIndex++)
	{
		tmpIndexCurrent=(lineIndex%pixMap.nbOfLines)*pixMap.nbOfCol;
		tmpIndexBefore=((lineIndex-pixMap.filterSize-1)%pixMap.nbOfLines)*pixMap.nbOfCol;
		tmpIndexAfter=((lineIndex+pixMap.filterSize)%pixMap.nbOfLines)*pixMap.nbOfCol;

		meanBefore[0] += pixMap.originalImage[((lineIndex-1)%pixMap.nbOfLines)*pixMap.nbOfCol] 
			- pixMap.originalImage[tmpIndexBefore];
		meanAfter[0] += pixMap.originalImage[tmpIndexAfter]
			- pixMap.originalImage[tmpIndexCurrent];
		for(colIndex=1; colIndex< maxCol; colIndex++)
		{
			meanBefore[colIndex] += pixMap.originalImage[((lineIndex-1)%pixMap.nbOfLines)*pixMap.nbOfCol+colIndex] 
				- pixMap.originalImage[tmpIndexBefore+colIndex];
			meanAfter[colIndex] += pixMap.originalImage[tmpIndexAfter+colIndex]
				- pixMap.originalImage[tmpIndexCurrent+colIndex];

			// check if corrupted
			pixState=checkIfCorrupted(pixMap.filterSize*pixMap.originalImage[tmpIndexCurrent+colIndex],
					meanBefore[colIndex], meanAfter[colIndex]);

			if(pixState==PIX_LARGEDEFECT_BLACKTOWHITE || pixState==PIX_LARGEDEFECT_WHITETOBLACK)
			{	
				nbLargeDefectPix++;
				if(nbLargeDefectPix==minPixNbForLargeDefect)
				{
					startColIndex=colIndex-minPixNbForLargeDefect-radialPixExtension;
					currentAreaPixState=pixState;
					if(startColIndex<0)
						startColIndex=0;
				}
			}
			else
			{
				// define large defect
				if(nbLargeDefectPix>=minPixNbForLargeDefect)
				{
					endColIndex=colIndex+radialPixExtension;
					largeDefectPixCounter++;
					if(endColIndex>=pixMap.nbOfCol)
						endColIndex=pixMap.nbOfCol-1;
					setAreaCorrupted((lineIndex)%pixMap.nbOfLines,
									(lineIndex)%pixMap.nbOfLines,
									startColIndex, endColIndex, currentAreaPixState);
				}
				nbLargeDefectPix=0;
				if(pixState==PIX_SMALLDEFECT)
				{	
					smallDefectPixCounter++;
					setPixelCorrupted(lineIndex%pixMap.nbOfLines, colIndex-1, PIX_SMALLDEFECT);
					setPixelCorrupted(lineIndex%pixMap.nbOfLines, colIndex, PIX_SMALLDEFECT);
					setPixelCorrupted(lineIndex%pixMap.nbOfLines, colIndex+1, PIX_SMALLDEFECT);
				}
			}
		}

		// check if there is a large defect in the last columns
		if(nbLargeDefectPix>=minPixNbForLargeDefect)
		{
			endColIndex=pixMap.nbOfCol-1;
			setAreaCorrupted((lineIndex)%pixMap.nbOfLines,
							(lineIndex)%pixMap.nbOfLines,
							startColIndex, endColIndex, currentAreaPixState);
		}
	}

	vaLog.Print(vaDebug, "Corrupted Pixel map: %i small defects: %i large defects\n",smallDefectPixCounter, largeDefectPixCounter);

	checkForLargeDefectsArea();
		
	vaLog.Print(vaDebug, "%i corrupted Pixels (%f %)\n", 
		pixMap.lCorruptedPixelsCount,100.0*pixMap.lCorruptedPixelsCount/pixMap.totalSize );

	if(pixMap.lCorruptedPixelsCount>pixMap.totalSize*.05)
	{
		vaLog.PrintMsgWithID(Warning_HighLevelOfCorruptedPixelsID_18, pixMap.lCorruptedPixelsCount,
		100.0*pixMap.lCorruptedPixelsCount/pixMap.totalSize);
		// initMapToFalse(pixMap.corruptedMap);
		// 
	}

	if(vaParameters.saveDebugImageRings())
		saveCorruptedPixelMap("corruptedPixMap");

	delete[] meanBefore;
	delete[] meanAfter;
}

/********************************************************************* 
* corruptedPixelMap: define the sate of the currentPixel
* PIX_SMALLDEFECT:	gradient is higher than threshold, with same sign 
*                   before and after the current pixel
* PIX_LARGEDEFECT:  gradient is higher than threshold, with different 
*                   sign before and after the current pixel
* PIX_OK:			Pixel is not apparently damaged
*********************************************************************/
vaPixelState corruptedPixelMap::checkIfCorrupted(float currentPixelValue,
								float meanBefore, float meanAfter)
{
	double diffBefore=currentPixelValue-meanBefore;
	double diffAfter=currentPixelValue-meanAfter;
	double dCheckValue=fabs(diffBefore)+fabs(diffAfter);  //BAPST fabs

	if(diffBefore*diffAfter>0)
	{	/* 	for small defects	*/ //BAPST fabs 2x
		if(fabs(diffBefore)>pixMap.diffLimit && fabs(diffAfter)>pixMap.diffLimit
			&& dCheckValue>pixMap.smallDefectThreshold*(pixMap.smallDefectFixPart
					+pixMap.smallDefectDynamicPart*(meanAfter+meanBefore)))
		{	
			return PIX_SMALLDEFECT;
		}
		else
			return PIX_OK;
	}
	else
	{	/* 	for large defects	*/
		if(dCheckValue>pixMap.largeDefectThreshold*(pixMap.largeDefectFixPart
						+pixMap.largeDefectDynamicPart*(meanAfter+meanBefore)))
		{
			if (diffBefore<0)
				return PIX_LARGEDEFECT_BLACKTOWHITE;
			else
				return PIX_LARGEDEFECT_WHITETOBLACK;
		}
		else
			return PIX_OK;
	}
}

/********************************************************************* 
* checkForLargeDefectsArea: define the large defect areas
* large defects area are extended to the closer large defect area in 
* the same column (acquired by the same sensor), which is closer than
* getCorruptedMapTangentialPixExtension().
* otherwise the area is extended by "getCorruptedMapTangentialPixExtension"
* pixels
*
* PRE: a corrupted map already exists
*********************************************************************/
void corruptedPixelMap::checkForLargeDefectsArea()
{
	vaPixelState	currentAreaPixState,oppositeLargeDefectState;
	unsigned int uiLineIndex,uiColIndex;
	long counter=0;
	long tmpPixelIndex, lStartIndex;
	int iBefore, iAfter, iLargeAreaBefore, iLargeAreaAfter, iPixIndex;
	int iMaxCorrection=vaParameters.getCorruptedMapMaxLargeDefectTangential();
	int	iLinePixExtension=vaParameters.getCorruptedMapTangentialPixExtension();

	if(vaParameters.getTheoreticalLinesPerRing()==va130K)
		iMaxCorrection=iMaxCorrection*2;
	
	for(uiLineIndex=0; uiLineIndex<pixMap.nbOfLines; uiLineIndex++)
	{
		for(uiColIndex=0; uiColIndex< pixMap.nbOfCol; uiColIndex++)
		{
			tmpPixelIndex=getLineIndex(uiLineIndex)+uiColIndex;
			if(pixMap.corruptedMap[tmpPixelIndex]==PIX_LARGEDEFECT_BLACKTOWHITE ||
				pixMap.corruptedMap[tmpPixelIndex]==PIX_LARGEDEFECT_WHITETOBLACK)
			{
				currentAreaPixState=(vaPixelState)pixMap.corruptedMap[tmpPixelIndex];
				if(currentAreaPixState==PIX_LARGEDEFECT_WHITETOBLACK)
					oppositeLargeDefectState=PIX_LARGEDEFECT_BLACKTOWHITE;
				else
					oppositeLargeDefectState=PIX_LARGEDEFECT_WHITETOBLACK;

				iBefore=1;
				iAfter=1;
				iLargeAreaBefore=0;
				iLargeAreaAfter=0;
				// check before
				while(iBefore<iMaxCorrection &&
					pixMap.corruptedMap[getLineIndex(uiLineIndex-iBefore)+uiColIndex]==currentAreaPixState)
				{
					iBefore++;
					iLargeAreaBefore++;
				}
				while(iBefore<iMaxCorrection &&
					pixMap.corruptedMap[getLineIndex(uiLineIndex-iBefore)+uiColIndex]!=oppositeLargeDefectState)
				{
					iBefore++;
				}
				// check after
				while(iAfter<iMaxCorrection &&
					pixMap.corruptedMap[getLineIndex(uiLineIndex+iAfter)+uiColIndex]==currentAreaPixState)
				{
					iAfter++;
					iLargeAreaAfter++;
				}
				while(iAfter<iMaxCorrection &&
					pixMap.corruptedMap[getLineIndex(uiLineIndex+iAfter)+uiColIndex]!=oppositeLargeDefectState)
				{
					iAfter++;
				}
				if(iBefore<iAfter)
				{	// correct before
					// first: to to the beginning of the other large scratch area
					while(pixMap.corruptedMap[getLineIndex(uiLineIndex-iBefore)+uiColIndex]==oppositeLargeDefectState)
					{
						iBefore++;
					}
					lStartIndex=uiLineIndex-iBefore-iLinePixExtension;
					for (iPixIndex=0; iPixIndex<iBefore+iLargeAreaAfter+iLinePixExtension; iPixIndex++)
					{
						tmpPixelIndex=getLineIndex(lStartIndex-iPixIndex)+uiColIndex;
						if(pixMap.corruptedMap[tmpPixelIndex]==PIX_OK)
						{
							pixMap.lCorruptedPixelsCount++;
							counter++;
						}
						pixMap.corruptedMap[tmpPixelIndex]=PIX_SMALLDEFECT;
					}
				}
				else if(iBefore>iAfter)
				{	// correct after
					// first: to the end of the other large scratch area
					while(pixMap.corruptedMap[getLineIndex(uiLineIndex+iAfter)+uiColIndex]==oppositeLargeDefectState)
					{
						iAfter++;
					}
					lStartIndex=uiLineIndex-iLargeAreaBefore-iLinePixExtension;
					for (iPixIndex=0; iPixIndex<iLargeAreaBefore+iAfter+iLinePixExtension; iPixIndex++)
					{
						tmpPixelIndex=getLineIndex(lStartIndex+iPixIndex)+uiColIndex;
						if(pixMap.corruptedMap[tmpPixelIndex]==PIX_OK)
						{	
							pixMap.lCorruptedPixelsCount++;
							counter++;
						}
						pixMap.corruptedMap[tmpPixelIndex]=PIX_SMALLDEFECT;
					}
				}
				else
				{	// both are iMaxCorrection or undefined correction...
					lStartIndex=uiLineIndex-iLargeAreaBefore-iLinePixExtension;
					for (iPixIndex=0; iPixIndex<iLargeAreaBefore+iLinePixExtension; iPixIndex++)
					{
						tmpPixelIndex=getLineIndex(lStartIndex+iPixIndex)+uiColIndex;
						if(pixMap.corruptedMap[tmpPixelIndex]==PIX_OK)
						{	
							pixMap.lCorruptedPixelsCount++;
							counter++;
						}
						pixMap.corruptedMap[tmpPixelIndex]=PIX_SMALLDEFECT;
					}
				}
			}
		}
	}
	vaLog.Print(vaDebug, "%i large scratch pixels added\n", counter);
}

/********************************************************************* 
* getFilteredImage: correct the corrupted pixel with a weighted mean 
* of pixels before and after
* PRE: a corrupted map already exists
*********************************************************************/
void corruptedPixelMap::getFilteredImage()
{
	unsigned int uiLineIndex,uiColIndex;
	long lStartIndex;
	long tmpPixelIndex;
	int iBefore, iAfter, iPixIndex, iTotalPixToCorrect;
	int iStartWeightIndex;
	float fValueBefore,fValueAfter;
	long counter=0;

	for(uiLineIndex=0; uiLineIndex<pixMap.nbOfLines; uiLineIndex++)
	{
		for(uiColIndex=0; uiColIndex< pixMap.nbOfCol; uiColIndex++)
		{
			if(pixMap.corruptedMap[getLineIndex(uiLineIndex)+uiColIndex]!=PIX_OK)
			{
				// find the next valid pixels
				iBefore=1;
				tmpPixelIndex=getLineIndex(uiLineIndex-iBefore)+uiColIndex;
				while (pixMap.corruptedMap[tmpPixelIndex]!=PIX_OK)
				{
					iBefore++;
					tmpPixelIndex=getLineIndex(uiLineIndex-iBefore)+uiColIndex;
				}
				iAfter=1;
				tmpPixelIndex=getLineIndex(uiLineIndex+iAfter)+uiColIndex;
				while (pixMap.corruptedMap[tmpPixelIndex]!=PIX_OK)
				{
					iAfter++;
					tmpPixelIndex=getLineIndex(uiLineIndex+iAfter)+uiColIndex;
				}
				// check whether to take 1 or 3 pixels
				if (pixMap.corruptedMap[getLineIndex(uiLineIndex-iBefore)+uiColIndex]!=PIX_OK &&
					pixMap.corruptedMap[getLineIndex(uiLineIndex-iBefore-1)+uiColIndex]!=PIX_OK &&
					pixMap.corruptedMap[getLineIndex(uiLineIndex-iBefore-2)+uiColIndex]!=PIX_OK &&
					pixMap.corruptedMap[getLineIndex(uiLineIndex+iAfter)+uiColIndex]!=PIX_OK &&
					pixMap.corruptedMap[getLineIndex(uiLineIndex+iAfter+1)+uiColIndex]!=PIX_OK &&
					pixMap.corruptedMap[getLineIndex(uiLineIndex+iAfter+2)+uiColIndex]!=PIX_OK)
				{//take the mean on 3 pix
					iTotalPixToCorrect=iBefore+iAfter+2;
					iStartWeightIndex=2;	// to adapt the weight to the mean of 3 previous/later elements
					fValueBefore=(float)(pixMap.originalImage[getLineIndex(uiLineIndex-iBefore)+uiColIndex]+
						pixMap.originalImage[getLineIndex(uiLineIndex-iBefore-1)+uiColIndex]+
						pixMap.originalImage[getLineIndex(uiLineIndex-iBefore-2)+uiColIndex])/3;
					fValueAfter=(float)(pixMap.originalImage[getLineIndex(uiLineIndex+iAfter)+uiColIndex]+
						pixMap.originalImage[getLineIndex(uiLineIndex+iAfter+1)+uiColIndex]+
						pixMap.originalImage[getLineIndex(uiLineIndex+iAfter+2)+uiColIndex])/3;
				}
				else
				{ // take only 1 pix
					iTotalPixToCorrect=iBefore+iAfter;
					iStartWeightIndex=1;
					fValueBefore=pixMap.originalImage[getLineIndex(uiLineIndex-iBefore)+uiColIndex];
					fValueAfter=pixMap.originalImage[getLineIndex(uiLineIndex+iAfter)+uiColIndex];
				}
				lStartIndex=uiLineIndex-iBefore+1;
				
				for (iPixIndex=0; iPixIndex<iBefore+iAfter-1; iPixIndex++)
				{
					tmpPixelIndex=getLineIndex(lStartIndex+iPixIndex)+uiColIndex;
					pixMap.originalImage[tmpPixelIndex]=(unsigned char) (
					     floor(0.5+
						(1-((float)iPixIndex+iStartWeightIndex)/iTotalPixToCorrect)*fValueBefore+
						(((float)iPixIndex+iStartWeightIndex)/iTotalPixToCorrect)*fValueAfter)
						);
					pixMap.corruptedMap[tmpPixelIndex]=PIX_OK;
					counter++;
				}
			}
		}
	}
	vaLog.Print(vaDebug, "%i corrected corrupted pixels\n", counter);
}

unsigned int corruptedPixelMap::getLineIndex(long currentLineIndex)
{
	if (currentLineIndex<0)
		return (currentLineIndex + pixMap.nbOfLines)*pixMap.nbOfCol;
	if ((unsigned)currentLineIndex>=pixMap.nbOfLines)
		return (currentLineIndex-pixMap.nbOfLines)*pixMap.nbOfCol;
	return currentLineIndex*pixMap.nbOfCol;
}

void corruptedPixelMap::setAreaCorrupted(long startLineIndex, long endLineIndex, 
										 int startColIndex,  int endColIndex,
										 int pixelState)
{
	unsigned long lineIndex;
	if(startLineIndex>endLineIndex)
	{
		for (lineIndex=startLineIndex; lineIndex<pixMap.nbOfLines-1; lineIndex++)
			setAreaCorrupted(lineIndex, startColIndex, endColIndex, pixelState);
		for (lineIndex=0; lineIndex<=(unsigned)endLineIndex; lineIndex++)
			setAreaCorrupted(lineIndex, startColIndex, endColIndex, pixelState);
	}
	else
	{
		if(startLineIndex<0)
			startLineIndex=0;	
		if((unsigned)endLineIndex>=pixMap.nbOfLines)
			endLineIndex=pixMap.nbOfLines;
			
		if(startLineIndex>endLineIndex)
			{printf("petit problem:  %li > %li\n", startLineIndex, endLineIndex); fflush(stdout);}
			
		for (lineIndex=startLineIndex; lineIndex<=(unsigned)endLineIndex; lineIndex++)
			setAreaCorrupted(lineIndex, startColIndex, endColIndex, pixelState);
	}
}

void corruptedPixelMap::setAreaCorrupted(long lineIndex, 
										 int startColIndex,  int endColIndex, int pixelState)
{
	for (small_index_t colIndex=startColIndex; colIndex<=endColIndex; colIndex++)
		setPixelCorrupted(lineIndex, colIndex, pixelState);
}

void corruptedPixelMap::setPixelCorrupted(long lineIndex, int colIndex, int pixelState)
{
	if(pixMap.corruptedMap[lineIndex*pixMap.nbOfCol+colIndex]==PIX_OK)
	{
		pixMap.corruptedMap[lineIndex*pixMap.nbOfCol+colIndex]=pixelState;
		pixMap.lCorruptedPixelsCount++;
	}
}

/***********************************************
* access method
* 
* isCorrupted (2 params) can be used for any pixel
* setLineIndex must be used prior to call isCorrupted (1 param)
* in order to define the current line
***********************************************/
bool corruptedPixelMap::isCorrupted(long lineIndex, small_index_t colIndex)
{
	return pixMap.corruptedMap[lineIndex*pixMap.nbOfCol+colIndex]!=PIX_OK; 
}

bool corruptedPixelMap::isCorrupted(small_index_t colIndex)
{
	return pixMap.corruptedMap[pixMap.currentLineIndex*pixMap.nbOfCol+colIndex]!=PIX_OK;
}

void corruptedPixelMap::setLineIndex(long lineIndex)
{
	pixMap.currentLineIndex=lineIndex;
}

/***********************************************
* saveCorruptedPixelMap: for debugging
***********************************************/
void corruptedPixelMap::saveCorruptedPixelMap(const char* pcFileName)
{
	unsigned int lineIndex,colIndex;
	vaRingDataTable* pCorruptedPixelMapImage;
	long tmpIndex=0;

	// memory allocation
	if((pCorruptedPixelMapImage = (vaRingDataTable*)malloc(sizeof(vaRingDataTable)))==NULL)
	{
		vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "pCorruptedPixelMapImage in corruptedPixelMap");
		exit(EXIT_FAILURE);
	}
	if((pCorruptedPixelMapImage->pvaValues = 
		(vaCameraImageTyp*)malloc(pixMap.totalSize*sizeof(vaCameraImageTyp)))==NULL)
	{
		vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "ring table in corruptedPixelMap");
		exit(EXIT_FAILURE);
	}

	memcpy(pCorruptedPixelMapImage->pvaValues, pixMap.originalImage, pixMap.totalSize*sizeof(vaCameraImageTyp));

	pCorruptedPixelMapImage->rHeader.ucBitsPerPxl=(unsigned char)vaParameters.getAcqFormat();
	pCorruptedPixelMapImage->rHeader.uiLinesPerRing=pixMap.nbOfLines;
	pCorruptedPixelMapImage->rHeader.usPxlPerLine=pixMap.nbOfCol;

	// loop on the whole image to add corrupted pix
	for(lineIndex=0; lineIndex<pixMap.nbOfLines; lineIndex++)
	{
		for(colIndex=0; colIndex< pixMap.nbOfCol; colIndex++)
		{
			if(pixMap.corruptedMap[tmpIndex+colIndex]!=PIX_OK)
				pCorruptedPixelMapImage->pvaValues[tmpIndex+colIndex]=MAXPIXELVALUE;
		}
		tmpIndex+=pixMap.nbOfCol;
	}

	vaCamera->saveRingData(pCorruptedPixelMapImage, vaRINGDATAPATH, pcFileName);
	free(pCorruptedPixelMapImage->pvaValues);
	free(pCorruptedPixelMapImage);
}
