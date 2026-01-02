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


// global structure containing chunks configurations
BDRSAttributes bdrsAttr;


//general cst
static const int MAX_CHUNK_NUMBER = 500;
static const int MIN_CHUNK_AREA = 1800;
static const int NB_OF_LINES_TO_PROCESS = 13248;     // 13248  ¦  11136  ¦  9568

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
    //indices
    int i, j, k;   
    long p;
    //pre-processing
    CvMat *OriginalImage, *ResizedImage, **ResizedImageUChar;
    int start_line;
    //post-processing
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
        printf("------ Resizing image %d times\n", x);
        fflush(stdout);
        cvResize(OriginalImage, ResizedImageUChar[k], CV_INTER_AREA);
        p = 0;
        for (i = 0; i < nbRowOut; i++)
            for (j = 0; j < nbColOut; j++) {
                ResizedImage->data.fl[p] =
                        (float) (ResizedImageUChar[k]->data.ptr[p]);
                p++;
            }

        //call the cracks detection 
        cvReleaseMat(&ResizedImageUChar[k]);
        ResizedImageUChar[k] = extractCracks(ResizedImage);
        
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
    printf("\n--- Merge the %d images together\n", k);
    fflush(stdout);
    pCracksImage = cracksImage->data.ptr;
    for (i = 0; i < nbOfParts; i++) {
        memcpy(pCracksImage, ResizedImageUChar[i]->data.ptr,
                nbRowOut * nbColOut);
        pCracksImage += offsetToNextPart / x * nbColOut;
    }

    // IMPORTANT This method will change the contents of cracksImage!
    postProcessing(cracksImage, cracksImage2);
    // Post production for original algorithm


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
 *                Uses the canny edge detection algorithm
 *
 ***************************************************************************/
CvMat* extractCracks(CvMat *prImageData) {
    //declaration
    int nbCol, nbRow ; //, vectorLength;
    CvMat *pImage, *pImageTemp;
    IplConvKernel *structElement;

    // init standard variables
    /*vectorLength = */  vaParameters.getDecimatedMeanGroovePeriod();
    nbCol = prImageData->cols;
    nbRow = prImageData->rows;

    //start processing
    printf("------ Extracting cracks\n");
    fflush(stdout);
    //allocate memory
    pImage = cvCreateMat(nbRow, nbCol, CV_8UC1);
    pImageTemp = cvCreateMat(nbRow, nbCol, CV_8UC1);
    structElement = cvCreateStructuringElementEx(2, 1, 1, 0, CV_SHAPE_RECT,
            NULL);

    floatToByte(prImageData, pImageTemp, nbCol, nbRow);
    // Do the work
    cvCanny(pImageTemp, pImage, 255, 2);
    cvDilate(pImage, pImageTemp, structElement, 1);
    cvCopy(pImageTemp, pImage, NULL);

    //free memory
    cvReleaseStructuringElement(&structElement);
    cvReleaseMat(&pImageTemp);

    return (pImage);
}

/****************************************************************************
 * floatToByte: Converts a image with float data into byte
 *
 ***************************************************************************/
void floatToByte(CvMat* floatImage, CvMat* byteImage, int nbCol, int nbRow) {
    int i, j, p;
    for (i = 0; i < nbCol; i++) {
        for (j = 0; j < nbRow; j++) {
            p = (int) floatImage->data.fl[j * nbCol + i];
            if (p < 0)
                p *= -1;
            if (p > 255)
                p = 255;
            byteImage->data.ptr[j * nbCol + i] = p;
        }
    }
}
/****************************************************************************
 * floatToByteTreshold: Converts a image with float data into byte and
 * thresholds it at the same time
 *
 ***************************************************************************/
void floatToByteTreshold(CvMat* floatImage, CvMat* byteImage, int nbCol,
        int nbRow, int treshold) {
    int i, j, p;
    for (i = 0; i < nbCol; i++) {
        for (j = 0; j < nbRow; j++) {
            p = (int) floatImage->data.fl[j * nbCol + i];
            if (p < 0)
                p *= -1;
            if (p >= treshold)
                p = 255;
            else
                p = 0;
            byteImage->data.ptr[j * nbCol + i] = p;
        }
    }
}
/****************************************************************************
 * noiseReductionFillBlack: Noise reduction, fill the black pixels surrounded by at least three white pixels.
 * x1 x2 x3
 * x4 x  x5
 * x6 x7 x8
 *
 ***************************************************************************/
void noiseReductionFillBlack(CvMat* byteImage, int nbCol, int nbRow,
        int nbPasses) {
    int x2, x4, x5, x7, i, j, cntr;
    for (cntr = 0; cntr < nbPasses; cntr++) {
        for (i = 1; i < nbCol - 1; i++) {
            for (j = 1; j < nbRow - 1; j++) {
                if (byteImage->data.ptr[j * nbCol + i] != 255) {
                    x2 = byteImage->data.ptr[(j) * nbCol + i - 1];
                    x4 = byteImage->data.ptr[(j - 1) * nbCol + i];
                    x5 = byteImage->data.ptr[(j + 1) * nbCol + i];
                    x7 = byteImage->data.ptr[(j) * nbCol + i + 1];

                    // Fill black pixels
                    if (x2 + x5 + x4 + x7 >= 3 * 255)
                        byteImage->data.ptr[j * nbCol + i] = 255;
                }
            }
        }
    }
}

/****************************************************************************
 * copyImageAndBinarize: Thresholds an image, one value will be zero,
 * everything else will be one
 *
 ***************************************************************************/

void copyImageAndBinarize(int nbCol, int nbRow, uchar* ptr1, uchar* ptr2,
        int zeroVal) {
    int j, i;
    for (i = 0; i < nbCol; i++) {
        for (j = 0; j < nbRow; j++) {
            if (ptr1[j * nbCol + i] == zeroVal)
                ptr2[j * nbCol + i] = 0;
            else
                ptr2[j * nbCol + i] = 255;
        }
    }
}

/****************************************************************************
 * floodFill: Applies flood fill from four different seed
 * points, but only if the seed point is black
 *
 ***************************************************************************/
void floodFill(CvMat *image) {
    int nbCols = image->cols;
    int nbRows = image->rows;
    CvScalar color = cvScalarAll(128);

    CvPoint seed_point_ul = cvPoint(0, 0);
    CvPoint seed_point_ur = cvPoint(nbCols - 1, 0);
    CvPoint seed_point_dr = cvPoint(0, nbRows - 1);
    CvPoint seed_point_dl = cvPoint(nbCols - 1, nbRows - 1);

    bool filled = false;

    if (image->data.ptr[seed_point_ul.y * nbCol + seed_point_ul.x] == 0) {
        cvFloodFill(image, seed_point_ul, color, cvScalarAll(5.0),
                cvScalarAll(5.0), NULL, CV_FLOODFILL_FIXED_RANGE, NULL);
        filled = true;
    }
    if (image->data.ptr[seed_point_ur.y * nbCol + seed_point_ur.x] == 0) {
        cvFloodFill(image, seed_point_ur, color, cvScalarAll(5.0),
                cvScalarAll(5.0), NULL, CV_FLOODFILL_FIXED_RANGE, NULL);
        filled = true;
    }
    if (image->data.ptr[seed_point_dr.y * nbCol + seed_point_dr.x] == 0) {
        cvFloodFill(image, seed_point_dr, color, cvScalarAll(5.0),
                cvScalarAll(5.0), NULL, CV_FLOODFILL_FIXED_RANGE, NULL);
        filled = true;
    }
    if (image->data.ptr[seed_point_dl.y * nbCol + seed_point_dl.x] == 0) {
        cvFloodFill(image, seed_point_dl, color, cvScalarAll(5.0),
                cvScalarAll(5.0), NULL, CV_FLOODFILL_FIXED_RANGE, NULL);
        filled = true;
    }

    if (filled)
        copyImageAndBinarize(image->cols, image->rows, image->data.ptr,
                image->data.ptr, 128);
}

/****************************************************************************
 * postProcessing: Applies different transformations to an image, including
 * floodFill, morphological operations and closure
 *
 ***************************************************************************/
void postProcessing(CvMat *image, CvMat *image2) {
    int nbCols = image->cols;
    int nbRows = image->rows;
    IplConvKernel *structElement;
    floodFill(image);
    noiseReductionFillBlack(image, nbCols, nbRows,
            vaParameters.getDecimatedMeanGroovePeriod() * 2);
    structElement = cvCreateStructuringElementEx(3, 3, 1, 1, CV_SHAPE_RECT,
            NULL);
    cvErode(image, image2, structElement, 1);
    cvCopy(image2, image, NULL);
    cvReleaseStructuringElement(&structElement);
    structElement = cvCreateStructuringElementEx(
            vaParameters.getDecimatedMeanGroovePeriod(), 3,
            vaParameters.getDecimatedMeanGroovePeriod() / 2, 1, CV_SHAPE_RECT,
            NULL);
    cvDilate(image2, image, structElement, 1);
    cvReleaseStructuringElement(&structElement);
    floodFill(image);
    closeSmallSurfaces(image, image2);
}

/****************************************************************************
 * closeSmallSurfaces: Uses closure to remove noise
 *
 ***************************************************************************/
void closeSmallSurfaces(CvMat *image, CvMat *image2) {
    IplConvKernel *structElement;
    int vectorLength = vaParameters.getDecimatedMeanGroovePeriod();
    structElement = cvCreateStructuringElementEx(vectorLength, vectorLength,
            vectorLength / 2, vectorLength / 2, CV_SHAPE_RECT, NULL);
    inverseBinaryImage(image);
    cvDilate(image, image2, structElement, 1);
    cvErode(image2, image, structElement, 1);
    cvReleaseStructuringElement(&structElement);
    inverseBinaryImage(image);
}
/****************************************************************************
 * inverseBinaryImage: Inverts a binary image, zero becomes one and inverse
 *
 ***************************************************************************/
void inverseBinaryImage(CvMat *image) {
    int nbCol = image->cols;
    int nbRow = image->rows;
    int i, j;
    for (i = 0; i < nbCol; i++)
        for (j = 0; j < nbRow; j++)
            if (image->data.ptr[j * nbCol + i] == 0)
                image->data.ptr[j * nbCol + i] = 255;
            else
                image->data.ptr[j * nbCol + i] = 0;
}
