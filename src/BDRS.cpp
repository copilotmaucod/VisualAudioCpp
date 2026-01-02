/*-----------------------------------------------------------------------------
 BDRS.cpp

 Lionel Seydoux
 Version 1.0
 created: 2007 Fribourg
 last modified: 30.01.08

 Functions: contains the first step for the BDRS algorithm, which are
            the creation of the binary and indexed images, an the chunks
            detection.
            currently written in C. maybe change it using C++ classes.
------------------------------------------------------------------------------*/



#include "stdio.h"
#include "stdlib.h"
#include "VisualAudio.h"
#include "time.h"
#include <opencv/cv.h>
#include <opencv/cxcore.h>
#include "BDRS.h"
#include "logFile.h"
#include "va_last_h.h"  //BAPST

#ifdef HEINZER_CHUNKING

#include "BDRS_withHeinzerChunking.cpp"

#else // ifndef HEINZER_CHUNKING

// global structure containing chunks configurations
BDRSAttributes bdrsAttr;


//general cst
static const int MAX_CHUNK_NUMBER = 500;
static const int MIN_CHUNK_AREA = 1800;
static const int NB_OF_LINES_TO_PROCESS = 13248;     // 13248  ¦  11136  ¦  9568
//end line detection cst
//static const int ARC_LENGTH_FOR_UNFINISHED_LINE_DETECTION = 4800;
static const int MAX_UNFINISHED_CRACKS_WIDTH = 20;
static const int STREL_SIZE = MAX_UNFINISHED_CRACKS_WIDTH*2+1;
static const int STREL_CENTER = MAX_UNFINISHED_CRACKS_WIDTH;
//static const int MINI_STREL_SIZE = 19;
//static const int MINI_STREL_CENTER = 9;
//connected components codes (for contour definition)
//static const CvPoint icvCodeDeltas[8] =
//  { {1, 0}, {1, -1}, {0, -1}, {-1, -1}, {-1, 0}, {-1, 1}, {0, 1}, {1, 1} };



//global variables for this module
int x, nbCol, nbRow, nbColOut, nbRowOut, totNbRowOut;
int nbOfLines, nbOfFiles, ResizedShift, ResizedNbCol;



/****************************************************************************
 * startBDRS: entry point for the binary and indexed images creation.
 *             
 ***************************************************************************/
int startBDRS(vaForwardInfo fwdShift, int nb_of_files){
    //variables declaration
    x = vaParameters.getDecimationFactor();
    nbOfLines = NB_OF_LINES_TO_PROCESS;
    nbOfFiles = nb_of_files;
    //int tot_nb_of_files = nbOfFiles;
    
    //Files operations
    FILE *pDataFile[nbOfFiles], *pProcessedFile, *pProcessedFile2, *pParmsFile;
    char pFileName[vaPATHLENGTH+vaNAMELENGTH];
    int iStatus;
    
    //Local data
    int i;
    vaDataHeader header;
    CvMat *cracksImage, *cracksImage2;
    
    //beginning of the program
    printf("--- Opening data files\n");fflush(stdout);  
    
    //Open the source files (ring0.raw, ...)
    for(i=0; i<nbOfFiles; i++){
        sprintf(pFileName, "%s%s%s%i.raw", vaParameters.projectPath(),
                                           vaRINGDATAPATH, vaRINGFILENAME, i);
        if ((pDataFile[i]=fopen(pFileName,"rb"))==NULL){
            vaLog.Print(vaWarning, "only %i rings besides %i\n", i, nbOfFiles);
            //tot_nb_of_files = nbOfFiles;
            nbOfFiles = i;
        }
    }

    //Open the binary image
    sprintf(pFileName, "%s%s%s", vaParameters.projectPath(),
                                 vaBDRSPATH, vaBDRS_FILENAME);
    if(vaParameters.getRunningMode() == bdrsGlobalView){
        pProcessedFile=fopen(pFileName,"wb");
    }
    else{
        pProcessedFile=fopen(pFileName,"rb");
    }
    if (pProcessedFile==NULL){
        vaLog.Print(vaError, "opening file: %s\n",pFileName);
        vaLog.CloseLogFile();
        exit(EXIT_FAILURE);
    }

    //Open the indexed image  to be created
    sprintf(pFileName, "%s%s%s", vaParameters.projectPath(),
                                 vaBDRSPATH, vaBDRS_FILENAME2);
    if ((pProcessedFile2=fopen(pFileName,"wb"))==NULL){
        vaLog.Print(vaError, "opening file: %s\n",pFileName);
        vaLog.CloseLogFile();
        exit(EXIT_FAILURE);
    }
    
    //Open the parms backup file
     sprintf(pFileName, "%s%s%s", vaParameters.projectPath(),
                                 vaBDRSPATH, vaBDRS_PARMSBACKUP_FILENAME);
    if ((pParmsFile=fopen(pFileName,"wb"))==NULL){
        vaLog.Print(vaError, "opening file: %s\n",pFileName);
        vaLog.CloseLogFile();
        exit(EXIT_FAILURE);
    }
    fprintf(pParmsFile, "%d\n",nbOfFiles);
    fclose(pParmsFile);


    //init header and sizes variables
    for(i=0; i<nbOfFiles; i++)
    {
        iStatus = fread(&header,1,sizeof(vaDataHeader),pDataFile[i]);
        if(iStatus != sizeof(vaDataHeader))
            vaLog.Print(vaError, "Error reading file: %s\n", pFileName);
    }


    nbCol = header.usPxlPerLine;
    nbRow = (int)(round(header.uiLinesPerRing/x))*x;
    ResizedShift = (int)(fwdShift.uiPxlForward/x);
    ResizedNbCol = (int)(nbCol/x);
    nbColOut = ResizedShift*(nbOfFiles-1)+ResizedNbCol;
    vaParameters.setCracksNbCol(nbColOut);
    nbRowOut = (int)(nbOfLines/x);
    totNbRowOut = (int)round(nbRow/x);
    
    //allocate memory to stored binary image and header
    cracksImage = cvCreateMat(totNbRowOut, nbColOut, CV_8UC1);
    if(vaParameters.getRunningMode() == bdrsGlobalView){
        header.usPxlPerLine = nbColOut;
        header.uiLinesPerRing = totNbRowOut;
        cracksImage2 = cvCreateMat(totNbRowOut, nbColOut, CV_8UC1);
        createBinaryImage(pDataFile, &header, cracksImage, cracksImage2);
        //closeUnfinishedLines(cracksImage, cracksImage2);

        //Save binary image to file
        iStatus=fwrite(&header,1,sizeof(vaDataHeader),pProcessedFile);
        iStatus=fwrite(cracksImage->data.ptr,cracksImage->cols,
                       cracksImage->rows,pProcessedFile);
        iStatus=fclose(pProcessedFile);
        vaLog.Print(vaInfo, "%s has been saved successfully\n",vaBDRS_FILENAME);
    }
    bdrsAttr.cracksDefinition = cvCreateMat(totNbRowOut, nbColOut, CV_8UC1);
    
    //check image header
    if(vaParameters.getRunningMode() != bdrsGlobalView){
        fread (&header, 1, sizeof(vaDataHeader), pProcessedFile);
        if(header.usPxlPerLine + header.uiLinesPerRing + header.ucBitsPerPxl +
           header.dummy + header.dummy2 + header.dummy3 == 0){
            fclose(pProcessedFile);
            sprintf(pFileName, "%s%s%s", vaParameters.projectPath(),
                                         vaBDRSPATH,
                                         vaBDRS_FILENAME);
            guessHeaderValues(&header, pFileName);
            pProcessedFile=fopen(pFileName,"rb");
            fread (cracksImage->data.ptr, 1, sizeof(vaDataHeader),
                                                                pProcessedFile);
        }
        fread (cracksImage->data.ptr, totNbRowOut, nbColOut, pProcessedFile);
        iStatus=fclose(pProcessedFile);
    }
    //load chunk configuration into global variable
    memcpy (bdrsAttr.cracksDefinition->data.ptr, cracksImage->data.ptr,
                                                 totNbRowOut*nbColOut);

    //Find the contours
    detectChunks(cracksImage);
    
    //Save indexed image to file
    iStatus=fwrite(&header,1,sizeof(vaDataHeader),pProcessedFile2);
    iStatus=fwrite(bdrsAttr.cracksDefinition->data.ptr,
                   bdrsAttr.cracksDefinition->cols,
                   bdrsAttr.cracksDefinition->rows,
                   pProcessedFile2);
    iStatus=fclose(pProcessedFile2);
    vaLog.Print(vaInfo, "%s has been saved successfully\n",vaBDRS_FILENAME);

    //free memory
    cvReleaseMat(&cracksImage);
    if(vaParameters.getRunningMode() == bdrsGlobalView){
        cvReleaseMat(&cracksImage2);
    }
    else{
        for(i=0; i<nbOfFiles; i++){
            fclose(pDataFile[i]);
        }
    }
    
    return (0);
}


/****************************************************************************
 * detectChunks: apply a contour detection to the binary image.
 *               chunk id allocation.
 *             
 ***************************************************************************/
void detectChunks(CvMat *cracksImage){
    int i, j, k;   //indices
    int totalChunks, NumberOfUsableChunks;
    //ChunkObject* chunk[MAX_CHUNK_NUMBER];
    ChunkObject** chunk = (ChunkObject**)malloc(sizeof(ChunkObject) * MAX_CHUNK_NUMBER);
    CvMoments moments;
    CvTreeNodeIterator itr;
    CvSeq* contour = 0;
    CvMemStorage* storage = cvCreateMemStorage(0);
    
    printf("\n--- Chunks detection\n");fflush(stdout);
    
    //allocate enough memory for all the chunks
    for (i=0; i<MAX_CHUNK_NUMBER; i++){
        chunk[i] = (ChunkObject*) malloc(sizeof(ChunkObject));
    }
    
    //retrieve all the contours and init iterator
    cvFindContours(cracksImage, storage, &contour, sizeof(CvContour),
                   CV_RETR_TREE, CV_CHAIN_APPROX_NONE, cvPoint(0,0));
    cvInitTreeNodeIterator( &itr, contour, 3);

    i=0;                            //total number of chunks
    j=0;                            //number of chunks
    k=1;                            //color of the first chunk

    while (itr.node != NULL){       //there is a contour detected
        if(itr.level != 1){         //check if not black object contour
            contour = (CvSeq*)cvNextTreeNode(&itr);

            // calculate moment up to third order
            cvMoments(contour, &moments, 0);

            // calculate area (0th order moment)
            chunk[i]->area = cvGetSpatialMoment(&moments, 0, 0);

            //printf("test1: i=%d j=%d k=%d contour=%p storage=%p\n", i, j, k, contour, storage);
            chunk[i]->boundingBox = cvBoundingRect(contour, 0);
            //printf("test2: i=%d j=%d k=%d contour=%p storage=%p\n", i, j, k, contour, storage);

            //chunk ID
            chunk[i]->id = i;
            if(chunk[i]->area > MIN_CHUNK_AREA){//if chunk not too small,keep it
                chunk[i]->isAChunk = true;       
                chunk[i]->contour = contour;                             
                j++;
                
                //find a point into contour
                int xPos, yPos;
                xPos = chunk[i]->boundingBox.x;
                yPos = chunk[i]->boundingBox.y+(chunk[i]->boundingBox.height/2);

                // DEBUG
                //printf("-----------------------------------\n");
                //printf("i=%d j=%d k=%d totalChunks=%d NumberOfUsableChunks=%d chunk=%p \n", i, j, k, totalChunks, NumberOfUsableChunks, chunk);
                //printf("contour=%p storage=%p itr.node=%p itr.level=%d xPos=%d yPos=%d \n", contour, storage, itr.node, itr.level, xPos, yPos);

                while(cvPointPolygonTest(contour,
                                         cvPointTo32f(cvPoint(xPos,yPos))
                                         , 0) < 0){
                    xPos++;
                }
                //set chunk id as the color in the indexed image
                cvFloodFill(bdrsAttr.cracksDefinition, cvPoint(xPos,yPos),
                            cvScalarAll(k), cvScalarAll(0), cvScalarAll(0),
                            NULL, 4, NULL);
                k++;
            }
            else{
                chunk[i]->isAChunk = false;  //chunk too small
            }
            if(chunk[i]->area <= MIN_CHUNK_AREA){
                i--;                //drop the chunk
            }
            
            //if MAX_CHUNK_NUMBER is not big enough, exit
            if(++i >= MAX_CHUNK_NUMBER){
                printf("!!! ERROR MAX_CHUNK_NUMBER too small\n");fflush(stdout);
                vaLog.CloseLogFile();
                exit(EXIT_FAILURE);
            }        
        }
        //go to next contour
        else{
            cvNextTreeNode(&itr);
        }                              
    }
    //print nb of chunks detected
    totalChunks = i;
    NumberOfUsableChunks = j;
    printf("--- %d valid chunks out of %d detected\n\n", NumberOfUsableChunks,
                                                         totalChunks);
    vaLog.Print(vaInfo, "%d valid chunks out of %d detected\n", 
                                                         NumberOfUsableChunks,
                                                         totalChunks);
    fflush(stdout);
    
    //save contours into global variable
    vaParameters.setNbOfChunks(NumberOfUsableChunks);
    bdrsAttr.chunk = (ChunkObject**)malloc(totalChunks*sizeof(ChunkObject*));
    memcpy (bdrsAttr.chunk, chunk, totalChunks*sizeof(ChunkObject*));
}




/****************************************************************************
 * loadCracksDefinition: load indexed image into global structure if does not
 *                       exist yet.
 *             
 ***************************************************************************/
void loadCracksDefinition(){
    vaDataHeader header;
    FILE *pProcessedFile = NULL;
    char pFileName[vaPATHLENGTH+vaNAMELENGTH];
    int iStatus;
    
    if(bdrsAttr.cracksDefinition == NULL)
    {
        strcpy(pFileName,vaParameters.projectPath());
        strcat(pFileName,vaBDRSPATH);
        strcat(pFileName,vaBDRS_FILENAME2);

        if((pProcessedFile = fopen(pFileName,"rb")) == NULL)
        {
            printf("!!! ERROR opening file: %s\n",pFileName); fflush(stdout);
            vaLog.Print(vaError, "opening file: %s\n",pFileName);
            vaLog.CloseLogFile();
            exit(EXIT_FAILURE);
        }
        
        iStatus = fread(&header,1,sizeof(vaDataHeader),pProcessedFile);

        if(iStatus != sizeof(vaDataHeader))
            vaLog.Print(vaError, "Error reading file: %s\n", pFileName);

        vaParameters.setCracksNbCol(header.usPxlPerLine);

        //load indexed image into global structure
        bdrsAttr.cracksDefinition = cvCreateMat(header.uiLinesPerRing,
                                                header.usPxlPerLine, CV_8UC1);

        iStatus = fread(bdrsAttr.cracksDefinition->data.ptr,
                        header.uiLinesPerRing, header.usPxlPerLine,
                        pProcessedFile);

    }
    
    fclose(pProcessedFile);
}





/****************************************************************************
 * createBinaryImage: load indexed image into global structure if does not
 *                       exist yet.
 *             
 ***************************************************************************/
void createBinaryImage(FILE **pDataFile, vaDataHeader *pHeader,
                       CvMat *cracksImage, CvMat *cracksImage2){
    //attributes
    int nbOfParts, offsetToNextPart; //, iStatus;
    float intensity, meanIntensity;
    //indices
    int i, j, k;   
    long p;
    //pre-processing
    CvMat *OriginalImage, *ResizedImage, **ResizedImageUChar;
    int start_line;
    //post-processing
    IplConvKernel *structElement;
    unsigned char *pCracksImage;
    
    
    //Read the headers and store size attributes
    nbOfParts = ((int)(nbRow/NB_OF_LINES_TO_PROCESS)+1);
    offsetToNextPart = nbOfLines-(nbOfLines*nbOfParts-nbRow)/(nbOfParts-1);
    
    //allocate the memory for the bitmap and temporary matrices
    unsigned char *pTempMat[nbOfFiles];
    OriginalImage = cvCreateMat(nbOfLines, nbColOut*x, CV_8UC1);
    ResizedImage = cvCreateMat( nbRowOut, nbColOut, CV_32FC1);
    ResizedImageUChar = (CvMat**) malloc(nbOfParts * sizeof(CvMat*));
    for (i=0; i<nbOfParts; i++){
        ResizedImageUChar[i] = cvCreateMat( nbRowOut, nbColOut, CV_8UC1);
    }
    for(i=0; i<nbOfFiles; i++){
        pTempMat[i] = &(OriginalImage->data.ptr[
                                            vaParameters.getRingLeftBorder(i)]);
    }

    //start cracks detection
    start_line = 0;
    for (k=0; k<nbOfParts; k++){
        printf("\n--- Crack detection of part %d/%d\n", k+1, nbOfParts);
        fflush(stdout);
        
        //merge the input files together. !!! Mind the size (huge)
        printf("------ Merging the %d images\n", (int)nbOfFiles);fflush(stdout);
        
        for(i=0; i<nbOfFiles; i++)
            /*iStatus =*/ fseek (pDataFile[i], start_line*nbCol, SEEK_CUR);
        for(i=0; i<nbOfFiles; i++){
            for(j=0; j<nbOfLines; j++){
                /*iStatus =*/ fread(pTempMat[i], 1, nbCol, pDataFile[i]);
                pTempMat[i]+= nbColOut*x;
            }
        }

        //resize the stored image
        printf("------ Resizing image %d times\n", x);fflush(stdout);
        cvResize(OriginalImage, ResizedImageUChar[k], CV_INTER_AREA);
        //cvReleaseMat(&OriginalImage);

        //convert image to float and calculate mean intensity
        p=0;
        meanIntensity = 0;
        for(i=0; i<nbRowOut; i++){
            for(j=0; j<nbColOut; j++){
                intensity = (float)(ResizedImageUChar[k]->data.ptr[p]);
                ResizedImage->data.fl[p] = intensity;
                meanIntensity += intensity;
                p++;
            }
        }
        meanIntensity /= (nbRowOut*nbColOut);
        //printf("------ mean intensity: %f\n", meanIntensity);fflush(stdout);

        //call the cracks detection 
        cvReleaseMat(&ResizedImageUChar[k]);
        ResizedImageUChar[k] = extractCracks(ResizedImage, meanIntensity);
        
        //reallocate original image
        //OriginalImage = cvCreateMat(nbOfLines, nbColOut*x, CV_8UC1);
        //reinit pointers to original image
        pTempMat[0] = OriginalImage->data.ptr;       
        for(i=1; i<nbOfFiles; i++){
            pTempMat[i] = &(OriginalImage->data.ptr[
                                            vaParameters.getRingLeftBorder(i)]);
        }
        //reinput files stream
        for(i=0; i<nbOfFiles; i++){                                      
            /*iStatus =*/ fseek (pDataFile[i], sizeof(vaDataHeader), SEEK_SET);
        } 
        start_line += offsetToNextPart;
    }
    //close files
    for(i=0; i<nbOfFiles; i++){
        fclose(pDataFile[i]);
    }
    //free memory
    cvReleaseMat(&OriginalImage);
   
    //Reconstruct the complete cracks image
    printf("\n--- Merge the %d images together\n", k); fflush(stdout);
    pCracksImage = cracksImage->data.ptr;
    for(i=0; i<nbOfParts; i++){
        memcpy(pCracksImage, ResizedImageUChar[i]->data.ptr, nbRowOut*nbColOut);
        pCracksImage+=offsetToNextPart/x*nbColOut;
    }
    //opening operation to enhance the cracks
    structElement = cvCreateStructuringElementEx(STREL_SIZE, STREL_SIZE,
                                                 STREL_CENTER, STREL_CENTER,
                                                 CV_SHAPE_RECT, NULL);
    cvErode(cracksImage, cracksImage2, structElement, 1);
    cvReleaseStructuringElement(&structElement);
    structElement = cvCreateStructuringElementEx(STREL_SIZE, STREL_SIZE,
                                                 STREL_CENTER, STREL_CENTER,
                                                 CV_SHAPE_ELLIPSE, NULL);
    cvDilate(cracksImage2, cracksImage, structElement, 1);
    cvReleaseStructuringElement(&structElement);
    //cvReleaseMat(&cracksImage2);
    cvCopy(cracksImage, cracksImage2, NULL);
    
    //free memory
    for(i=0; i<nbOfParts; i++){
        cvReleaseMat(&ResizedImageUChar[i]);
    }
    free(ResizedImageUChar);
    cvReleaseMat(&ResizedImage);
}





/****************************************************************************
 * guessHeaderValues: If binary image has been modified manually (with
 *                    Photoshop, for instance), the 12 bytes header are not
 *                    correct any longer. This method set the correct
 *                    header values.
 *             
 ***************************************************************************/
void guessHeaderValues(vaDataHeader *header, char *pFileName){
    FILE *pFile;
    unsigned long size;

    pFile = fopen (pFileName,"rb+");
    if (pFile==NULL){
        perror ("Error opening file");
    }
    else{
        fseek (pFile, 0, SEEK_END);
        size=ftell (pFile);
        header->ucBitsPerPxl = vaParameters.getAcqFormat();

        if(vaParameters.getRunningMode() == bdrsGlobalView){
            header->uiLinesPerRing = (unsigned int)round(
                                     vaParameters.getTheoreticalLinesPerRing() /
                                     vaParameters.getDecimationFactor());

            header->usPxlPerLine = (unsigned short)
                                   ((size - sizeof(vaDataHeader)) /
                                    header->uiLinesPerRing);
        }
        else{
            header->uiLinesPerRing = (unsigned int)totNbRowOut;
            header->usPxlPerLine = (unsigned short)
                                   ((size - sizeof(vaDataHeader)) /
                                    totNbRowOut);
        }
        header->dummy = 0;
        header->dummy2 = 0;
        header->dummy3 = 0;
        fseek (pFile, 0, SEEK_SET);
        fwrite(header, 1, sizeof(vaDataHeader), pFile);
        fclose (pFile);
    }
}




/****************************************************************************
 * extractCracks: apply cracks detection to prImageData and return a binary
 *                image.
 *                uses variance.
 *
 ***************************************************************************/
CvMat* extractCracks(CvMat *prImageData, float meanIntensity){
    //standard declaration
    int nbCol, nbRow; //, tableSize;
    int i, j;
    long k;
    CvMat *pImage, *pImage2;
    //FILE *lio; unsigned char tmp;

    //specific declaration
    int dLimit, uLimit, vectorLength, delta;
    float mean, meanPow2, temp, threshold;

    // init standard variables
    vectorLength = vaParameters.getDecimatedMeanGroovePeriod();
    delta = (int)(vectorLength/2);
    threshold = vaParameters.getBinaryImageThreshold();
    nbCol = prImageData->cols;
    nbRow = prImageData->rows;
    //tableSize = nbCol*nbRow;
    dLimit = delta;
    uLimit = nbCol-dLimit;

    //start processing
    printf("------ Extracting cracks\n");fflush(stdout);
    //allocate memory
    pImage = cvCreateMat(nbRow, nbCol, CV_8UC1);
    pImage2 = cvCreateMat(nbRow, nbCol, CV_8UC1);

    /*lio = fopen("c:\\lio.raw", "wb+");

    for(i=0; i<tableSize; i++){
        tmp = (unsigned char)((int)(prImageData->data.fl[i]));
        fwrite(&tmp,sizeof(unsigned char),1,lio);
    }

    fclose(lio);*/


    //parses columns
    for(i=dLimit; i<uLimit; i++){
        //parses rows
        for(j=0; j<nbRow; j++){
            mean = 0;
            meanPow2 = 0;
            for(k=-delta; k<=delta; k++){
                temp = prImageData->data.fl[j*nbCol+i+k];
                mean += temp;
                meanPow2 += (temp*temp);
            }
            //variance calculation
            temp = meanPow2/mean - mean/vectorLength;
            //thresholding
            if(temp < threshold){
                pImage->data.ptr[j*nbCol+i] = MINPIXELVALUE;
            }
            else{
                pImage->data.ptr[j*nbCol+i] = MAXPIXELVALUE;
            }
        }
    }
    //border effects
    for(i=0; i<dLimit; i++){
        for(j=0; j<nbRow; j++){
            pImage->data.ptr[j*nbCol+i] = pImage->data.ptr[j*nbCol+dLimit];
        }
    }
    for(i=uLimit; i<nbCol; i++){
        for(j=0; j<nbRow; j++){
            pImage->data.ptr[j*nbCol+i] = pImage->data.ptr[j*nbCol+uLimit-1];
        }
    }

    //free memory
    cvReleaseMat(&pImage2);

    return (pImage);
}


/****************************************************************************
 * createGaussFilter: the filter coefficients have the gauss curve shape.
 *                    2 dimensions filter.
 *                    not used.
 *
 ***************************************************************************/
void createGaussFilter(float* filter, int x, int y, float sX, float sY){
    int mX, mY;
    int i,j;
    float gX, gY;


    mX = (int)((x-1)/2);
    mY = (int)((y-1)/2);

    for(i=0; i<x; i++){
        gX = 1/(sX*sqrt(2*M_PI)) * exp(-0.5*pow(float(i-mX)/sX,2));
        for(j=0; j<y; j++){
            gY = 1/(sY*sqrt(2*M_PI)) * exp(-0.5*pow(float(j-mY)/sY,2));
            filter[j*x+i] = gX*gY;
        }
    }
}

/****************************************************************************
 * createGaborFilter:  dimensions gabor filter.
 *                    not used.
 *
 ***************************************************************************/

//TODO: change the library structure DCplx
//      in this fct and the following
void createGaborFilter(DCplx* pGabor, float *pGaborRe, int N){
    int i, maxi;

    //calculate the fft of the image
    FFT2D(pGabor,N,N,bdrsFORWARD);

    //normalize in the frequencial domain
    maxi=0;
    for(i=0; i<N*N; i++)
        maxi=(int)fmax(sqrt(pow(pGabor[i].re,2)+pow(pGabor[i].im,2)),maxi);
    for(i=0; i<N*N; i++){
        pGabor[i].re/=maxi;
        pGabor[i].im/=maxi;
    }
    pGabor[0].re=0;
    pGabor[0].im=0;

    // calculate the inverse fft of the frequencial values
    FFT2D(pGabor,N,N,bdrsREVERSE);

    //reverse the gabor filter (conv --> corr)
    for(i=0; i<N*N; i++)
            pGaborRe[i]=pGabor[N*N-i-1].re;

}

/****************************************************************************
 * initGridForGaborFilter:  calculate coefficients for 2d gabor filter.
 *                          not used.
 ***************************************************************************/

//T O D O: change the library structure DCplx
DCplx* initGridForGaborFilter(int N, char d, char sx, char sy, float theta){
    float *pX, *pY, X2, Y2;
    int i,j;
    float initVal;

    //T O D O: change the library structure DCplx
    DCplx *pExp;

    pX = (float*) malloc(N*N*sizeof(float));
    pY = (float*) malloc(N*N*sizeof(float));

    //T O D O: change the library structure DCplx
    pExp = (DCplx*) malloc(N*N*sizeof(DCplx));

    theta=theta*M_PI/180;

    //create the grids to calculate the filter
    /*  pX:  -0.5  ...  0  ... 0.5       pY: -0.5  -0.5  -0.5  ...
     *       -0.5  ...  0  ... 0.5            0     0     0    ...
     *       -0.5  ...  0  ... 0.5            ...
     *       ...                              0.5   0.5   0.5  ...     */

    if (N%2>0){
        for(i=0; i<N; i++){
            initVal = -0.5;
            for(j=0; j<N; j++){
                pX[i*N+j]=initVal;
                pY[j*N+i]=initVal;
                initVal=initVal+(1/((float)N-1));
            }
        }
    }
    else{
        for(i=0; i<N; i++){
            initVal = -0.5+(1/(float)N);
            for(j=0; j<N; j++){
                pX[i*N+j]=initVal;
                pY[j*N+i]=initVal;
                initVal=initVal+(1/(float)N);
            }
        }
    }

    //calculate the filter
    for(i=0; i<N*N; i++){
        X2 = pX[i]*cos(theta) - pY[i]*sin(theta);
        Y2 = -pX[i]*sin(theta) - pY[i]*cos(theta);
        //exp(-0.5*((X2/sx).^2+(Y2/sy).^2)).*cos(2*pi*f*X2);
        pExp[i].re = exp(((Y2/sy*N)*(Y2/sy*N) + (X2/sx*N)*(X2/sx*N)) / (-2)) *
                     cos(X2*N/d*2*M_PI);
        pExp[i].im = 0;
        //printf("%lg \t", pExp[i]); fflush(stdout);
    }

    //free the memory
    free(pX);
    free(pY);

    return pExp;
}


#endif // ifndef HEINZER_CHUNKING

