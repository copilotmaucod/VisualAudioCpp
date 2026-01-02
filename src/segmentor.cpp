/********************************************************
 segmentor.cpp

 Sylvain Stotzer
 Version 1.0
 created: 18.11.03 Fribourg
 last modified: 

 Functions: encapsulate the segmentation (edge detection) process
            All the segmentation methods are subclasses from 
			the segmentor class and must redefine the 
			"specificSegment" virtual method.
 *********************************************************/

#include "BDRS.h"
#include "segmentor.h"
#include "va_last_h.h"  //BAPST

#include <iostream>

//macro instead of function call to decrease processing time
#define getPixelmacro(macroImage,macroNbOfCol,macroLineIndex,macroColumnIndex) (macroImage->prImageData->pvaValues[macroLineIndex*macroNbOfCol+macroColumnIndex])

segmentor::segmentor(acquiredRing*  _digitalizedImage)
{
    tab_edge_tmp=NULL;
    initSegmentor(_digitalizedImage);
    //gpuComputer = NULL;
}

segmentor::~segmentor(void)
{
    if(tab_edge_tmp!=NULL)
        delete[] tab_edge_tmp;
    tab_edge_tmp=NULL;
    //BDRS. lionel
    delete[] tmpLine;
}

void segmentor::initSegmentor(acquiredRing*  _digitalizedImage)
{
    digitalizedImage =_digitalizedImage;
    nbOfLines = digitalizedImage->getNbOfLines();
    nbOfColumns = digitalizedImage->getNbOfColumns();
    tab_edge_tmp=new st_white_pixels[nbOfColumns/10];
    vaParameters.setImageBorderLimit(10);
    iPixIncrement=vaParameters.getScaleFactor()-2;		// incrementation step for optimization
    //BDRS. lionel
    tmpLine = new vaCameraImageTyp[nbOfColumns];
}

/*************************************************************
subPixelInterpolate: linear interpolation between 2 points
 **************************************************************/
edgePosition_t segmentor::subPixelInterpolate(small_index_t x1, 
        edgePosition_t y1,
        small_index_t x2,
        edgePosition_t y2,
        edgePosition_t y3)
{
    // interpolation between 2 points with y=ax+b;
    // returns the value for x3 on the straight line between (x1, y1) and (x2, y2)
    // which goes through y3
    // pre:	 x1<x2 (x1!=x2!!!!)
    // post: x1<=result<=x2
    edgePosition_t a =(y2-y1)/(x2-x1);
    edgePosition_t b = y1-a*x1;
    if (fabs(a)<0.001)	// fixed tolerance to avoid division by 0 and cancelation problem
        return ((edgePosition_t)(x1+x2))*0.5;
    else
    {
        edgePosition_t newRes =(y3-b)/a;
        if (newRes<x1)
            newRes=x1;
        else if(newRes>x2)
            newRes=x2;
        return newRes;
    }
}

/*************************************************************
subPixel2ndOrderInterpolate: 2nd order interpolation between 3 points
 **************************************************************/
edgePosition_t segmentor::subPixel2ndOrderInterpolate(edgePosition_t y1,
        small_index_t x2,
        edgePosition_t y2,
        edgePosition_t y3)
{
    // interpolation between 3 points with y=ax^2+bx+c;
    // used to find the max
    // PRE: 1) we suppose that x2=x1+1 et x3=x2+1;
    //      2) we suppose that abs(y1)<abs(y2)>abs(y3)
    // POST: x1<=result<=x2
    try{
        float a =(y3+y1-2*y2);
        float b = (y3-y1)*0.5;
        return x2-b/a;
    }
    catch(void*)
    {
        return x2;
    }
    return x2; // never here
}

/*************************************************************
computeLineDerivative: computes a smooth approximation 
of the derivative 
O: deriveeTab: derivative approximation
I: lineIndex: index of the line in the array
I: derivSamplesNbr: nbr of samples used for the box function
 **************************************************************/
void segmentor::computeLineDerivative(int* deriveeTab, large_index_t lineIndex, int derivSamplesNbr, bool optimized)
{
    vaCameraImageTyp* lineImage = digitalizedImage->getPtrToLine(lineIndex);

    deriveeTab[derivSamplesNbr] = 0;

    // lionel added for BDRS
    if(vaParameters.getDiscIsShrunk())
    {
        int chunkNumber = vaParameters.getCurrentChunkNumber();
        int resizeFactor = vaParameters.getDecimationFactor();

        int nbCol = nbOfColumns / resizeFactor;
        long totIncrement = vaParameters.getCracksNbCol() * (lineIndex / resizeFactor)
                          + vaParameters.getDecimatedRingLeftBorder();

        vaCameraImageTyp* pCrtImg = tmpLine;

        memcpy(tmpLine, lineImage, nbOfColumns);

        // reset the pixels that aren't part of the current chunk
        for(int i = 0; i < nbCol; ++i)
        {
            if(bdrsAttr.cracksDefinition->data.ptr[totIncrement + i] != chunkNumber + 1)
                memset(pCrtImg, 0, resizeFactor);

            pCrtImg += resizeFactor;
        }

        lineImage = tmpLine;    // Derivate calculation over the updated line
    }

    // initialisation of the derivative for the beginning and end of the line
    for(small_index_t j = 0; j < derivSamplesNbr; ++j)
    {
        deriveeTab[derivSamplesNbr] += lineImage[derivSamplesNbr + j + 1] - lineImage[j];
        deriveeTab[j] = 0;
        deriveeTab[nbOfColumns - j - 1] = 0;
    }

    // derivative approximation computation
    small_index_t end = nbOfColumns - derivSamplesNbr;
    for(small_index_t j = derivSamplesNbr + 1; j < end; ++j)
    {
        deriveeTab[j] = deriveeTab[j - 1]
                      + lineImage[j - derivSamplesNbr - 1] - lineImage[j - 1]
                      - lineImage[j] + lineImage[j + derivSamplesNbr];
    }
}

/***************************************************
segmentInitialLine: same as "segment", but only to
init the process. 2 steps:
1) get the pseudo ring (built with the first lines of the ring)
2) execute the segmentation
This initial segmentation is used to init the traces
 ***************************************************/
short segmentor::segmentInitialLine(st_line_info &line_val, 
        long startIndex,
        long nbOfLines)
{
    // use only a one-line ring with mean data to initialise
    acquiredRing* tmpDigitalizedImage = digitalizedImage;
    // the +1 is used to bypass the first line, which is sometimes completely white
    digitalizedImage=digitalizedImage->getInitialisationRing(startIndex+1, nbOfLines);

    num_edge=-1;
    searchingEndOfTrace=false;

    // Call the specific part of the segmentation (which is different for each edge detection method)
    specificSegment(0);

    // store the candidates in the array
    num_edge++;
    memcpy(line_val.p_white_pixels,tab_edge_tmp,
            (num_edge)*sizeof(st_white_pixels));
    line_val.nb_white_pixels=(small_index_t)(num_edge);

    // set the complete image back
    delete(digitalizedImage);
    digitalizedImage=tmpDigitalizedImage;
    return num_edge;
}

/*%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
% function findMin
% returns the smaller value of the line between indexes a and b
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%*/
short segmentor::findMin(large_index_t currentLineIndex, short a, short b)
{
    vaCameraImageTyp* pxl = digitalizedImage->getPtrToLine(currentLineIndex);
    vaCameraImageTyp* last = pxl+b+1;
    pxl += a;
    vaCameraImageTyp minY= *pxl;
    pxl++;
    while(pxl !=last){
        if (*pxl < minY) minY = *pxl;
        pxl++;
    }
    return (short) minY;
}

/*%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
% function findMax
% returns the larger value of the line between indexes a and b
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%*/
short segmentor::findMax(large_index_t currentLineIndex, short a, short b)
{
    vaCameraImageTyp* pxl = digitalizedImage->getPtrToLine(currentLineIndex);
    vaCameraImageTyp* last = pxl+b+1;
    pxl += a;
    vaCameraImageTyp maxY= *pxl;
    pxl++;
    while(pxl !=last){
        if (*pxl > maxY) maxY = *pxl;
        pxl++;
    }
    return (short) maxY;
}

short segmentor::segment(large_index_t currentLineIndex, st_line_info& line_val, bool optimized)
{
    num_edge=-1;
    searchingEndOfTrace=false;

    // Call the specific part of the segmentation (which is different for each edge detection method)
    specificSegment(currentLineIndex, optimized);

    // store the candidates in the array
    num_edge++;
    memcpy(line_val.p_white_pixels, tab_edge_tmp, num_edge * sizeof(st_white_pixels));
    line_val.nb_white_pixels = (small_index_t)(num_edge);

    return num_edge;
}
