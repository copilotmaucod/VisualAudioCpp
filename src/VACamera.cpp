/*-------------------------------------------------------
 VACamera.cpp
 This class is based on the previous RingAcqBlock.cpp

 Version 1.0
 created: 04.08.05
 last modified: 04.08.05
---------------------------------------------------------*/

#include "VACamera.h"

#define FB_IFC_API

#include "VAScanner.h"

#ifdef FB_IFC_API
    #include "ifcapi.h"
    #include "fbgrab.h"
#else 
    #include "ifc.h"
    #include "fbgrab.h"
#endif

#include "PCDCam.h"    // BAPST include "" <>
#include "VACamera.h"
#include "va_last_h.h"  //BAPST 


#define vaNBOFIMAGES 40
#define vaFIRSTLINEGRABTIMEOUT 10000
#define vaGRABTIMEOUT 100
#define vaMAXGRABATTEMPTS 3
#define vaSECURITYFACTOR 1.1    // to be sure to allocate enough memory

// Calibration 
#define vaCALIBRATIONPATH "RingAcquisition/Calibration/"
#define vaCALIBRATIONFILENAME "calibrate.bin"
#define vaCALIBRATEDRINGFILENAME "calibrated_ring"
#define vaNBOFFRAMESFORCALIBRATION 2
#define vaNBOFFRAMESFORLIGHTSETTING 1

VACamera *vaCamera;
//vaCalibrateFactorTyp* VACamera::factors;

/*--------------------------------------------------------
 * Constructor / Destructor
 * -----------------------------------------------------*/
VACamera::VACamera(){
    nbOfFactors = vaParameters.getPxlPerLine();
    factors = new vaCalibrateFactorTyp[nbOfFactors];
}
VACamera::~VACamera(){
    delete[] factors;
}
/*--------------------------------------------------------
        Definition of Public Functions
---------------------------------------------------------*/
// Define the current calibration factors of the camera to avoid the patternNoise
// calibration must be performed on the glass try, without film
void VACamera::calibrate()
{
    vaRingDataTable prGrabbedData;

    // memory allocation
    /*if((factors = (vaCalibrateFactorTyp*)
            malloc(nbOfFactors*sizeof(vaCalibrateFactorTyp)))==NULL)
    {
        vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "calibration factors in calibrate function");
        exit(EXIT_FAILURE);
    }*/

    //calibration process
    grabAndReturnFrames(&prGrabbedData, vaNBOFFRAMESFORCALIBRATION);
    getFactorsValues(prGrabbedData.pvaValues, prGrabbedData.rHeader.uiLinesPerRing);
    saveCalibrationFactors();
}

void VACamera::setBestLightLevel()
{
    vaRingDataTable prGrabbedData;
    vaCameraImageTyp maxValue=0;
    int maxCounterValue=15;
    int iLightLevel=(int)(0.5*(MAXLIGHT+MINLIGHT));
    int iMaxPixValue = (int)(pow(2.0, vaParameters.getAcqFormat())-2); // 2 instead of 1 in order to have some margin...
    int iMinimumLevel = (int)(iMaxPixValue*0.95);
    int iLevelBefore=MAXLIGHT, iLevelBeforeBefore=MINLIGHT;
    int iPreviousStep=(int)(0.25*(MAXLIGHT+MINLIGHT));
    int counter=0;
    bool continueLoop=true;

    // set light the best light level
    while(continueLoop && counter<maxCounterValue)
    {
        if(iLightLevel==MAXLIGHT || (iLightLevel==MINLIGHT && maxValue>10)) // "maxValue>10" debug to avoid errors
            continueLoop=false;
        counter++;
        vaScanner.setLightLevel(iLightLevel);
        grabAndReturnFrames(&prGrabbedData, vaNBOFFRAMESFORLIGHTSETTING);
        // use 10 lines to average for getMaxValue: do not average on long intervals!
        maxValue=getMaxValue(prGrabbedData.pvaValues, 10);  
        printf("\rStep %i: Lightlevel=%d, maxValue=%d\n", counter, iLightLevel, maxValue); fflush(stdout);
        vaLog.Print(vaInfo, "Automatic Light step %i: Lightlevel=%d, maxValue=%d\n", counter, iLightLevel, maxValue);
        if(maxValue<iMinimumLevel)
        {
            iPreviousStep=(int)(iLightLevel-iLightLevel*sqrt((float)maxValue/iMinimumLevel)+1);
            iLightLevel=iLightLevel-iPreviousStep;// iLightLevel*sqrt((float)maxValue/iMinimumLevel)-1;
            if(iLightLevel<MINLIGHT)
                iLightLevel=MINLIGHT;
        }
        else 
        {
            if(maxValue>=iMaxPixValue)
            {
                iPreviousStep=1+iPreviousStep/2;
                iLightLevel=iLightLevel+iPreviousStep;
                if(iLightLevel>MAXLIGHT)
                    iLightLevel=MAXLIGHT;
            }
            else
                continueLoop=false;
        }
        if(maxValue<iMaxPixValue && abs(iLightLevel-iLevelBefore)+abs(iLightLevel-iLevelBeforeBefore)<3)
            continueLoop=false;
        else
        {
            iLevelBeforeBefore=iLevelBefore;
            iLevelBefore=iLightLevel;
        }
        free(prGrabbedData.pvaValues);
    }
    if(maxValue>=iMaxPixValue || counter==maxCounterValue)
    {
        vaLog.PrintMsgWithID(Error_SetLightID_130);
        vaScanner.stopScanner(); //lionel added.
        exit(EXIT_FAILURE);
    }
}

// getMaxValue returns the max average value of a sensor
// do not average on long intervals!
// use the factirs if necessary to avoid vaCameraImageTyp overflow
int VACamera::getMaxValue(vaCameraImageTyp* pvaValues, unsigned int uiNbOfLines)
{
    unsigned int iColIndex,iLineIndex;
    int maxValue=0, sumValue=0, startingLine=50; // startingLine is needed to avoid the first black lines....

    for(iColIndex=0; iColIndex<nbOfFactors; iColIndex++)
    {
        sumValue=0;
        for(iLineIndex=startingLine; iLineIndex<startingLine+uiNbOfLines; iLineIndex++)
            sumValue+=pvaValues[iLineIndex*nbOfFactors+iColIndex];
        if(vaParameters.calibrateAtScanning())
            sumValue=(int)(sumValue*factors[iColIndex]);
        if(sumValue>maxValue)
            maxValue=sumValue;
    }
    if(vaParameters.calibrateAtScanning())
    {
        sumValue=maxValue/uiNbOfLines;
        if(sumValue>MAXPIXELVALUE)
            return MAXPIXELVALUE;
    }

    return maxValue/uiNbOfLines;
}

// getMeanSensorValue returns an array with the mean value for each sensor
void VACamera::getFactorsValues(vaCameraImageTyp* pvaValues, unsigned int uiNbOfLines)
{
    unsigned int i, j;
    unsigned int /*maxIndex=0,*/ startingLine=10;
    vaCalibrateFactorTyp maxValue=0;
    if(uiNbOfLines<=startingLine)
        startingLine=0;

    for(i=0; i<nbOfFactors; i++)
    {
        factors[i]=0;
        for(j=startingLine; j<uiNbOfLines; j++)
            factors[i]+=pvaValues[j*nbOfFactors+i];
        if(factors[i] > maxValue)
        {
            maxValue=(factors[i]);
            printf("new max intensity: %f\n", maxValue);
            //maxIndex=i;
        }
    }
    for(i=0; i<nbOfFactors; i++)
    {
        factors[i] = (maxValue/factors[i]);   
        if(factors[i]<1)
            vaLog.PrintMsgWithID(Error_CalibrationFactorID_131 ,maxValue, i, factors[i]);
    }
    // check for bad factor: caused by a dust or a deficient sensor
    // correction must be done physically on the CCD sensors
    int iSpuriousFactors=0;

    if(factors[0]>2.5)
        iSpuriousFactors++;
    if(factors[nbOfFactors-1]>2.5)
        iSpuriousFactors++;
    for(i=2; i<nbOfFactors-2; i++)
    {
        if(factors[i]>2.5 || (factors[i]>1.1*factors[i-2] && factors[i]>1.1*factors[i+2]))
            iSpuriousFactors++;
    }

    if(iSpuriousFactors>0)
        vaLog.PrintMsgWithID(Warning_BadCalibrationFactorID_19,iSpuriousFactors);
}

void VACamera::saveCalibrationFactors()
{
    int iStatus;
    vaCalibrateFactorTyp    nbOfFactors_d;

    FILE *pfCalibration;            //File Pointer calibration File
    char pcFileName[vaPATHLENGTH+vaNAMELENGTH]; //File name & path

    vaLog.Print("¦[    Saving Calibration factors                               ]¦\n");

    //create Filenamestring
    strcpy(pcFileName,vaParameters.projectPath());
    //strcat(pcFileName,"/");
    strcat(pcFileName,vaCALIBRATIONPATH);
    strcat(pcFileName,vaCALIBRATIONFILENAME);

    //Open File
    if ((pfCalibration=fopen(pcFileName,"wb+"))==NULL){
        vaLog.PrintMsgWithID(Error_OpeningFileID_102,pcFileName);
    }
    //if no error
    else{
        //Write Data in File
        // Nbr of sensors == nb of calibration factors
        nbOfFactors_d = (vaCalibrateFactorTyp)nbOfFactors;
        iStatus = fwrite(&nbOfFactors_d,sizeof(vaCalibrateFactorTyp),
                          1, pfCalibration);
        iStatus += fwrite(factors,sizeof(vaCalibrateFactorTyp),
                          nbOfFactors, pfCalibration);
        if(iStatus){
            vaLog.Print(vaInfo, "¦    Saved %d calibration factors\n",iStatus-1);
        }
        else{
            vaLog.PrintMsgWithID(Error_WritingFileID_105, pcFileName);
        }
    }
    //Close File
    fclose(pfCalibration);
}

// to be called once in the begining of a calibrated acquisition
bool VACamera::readCalibrationFactors()
{
    int                     iStatus;
    unsigned int            i;
    vaCalibrateFactorTyp    nbOfFactors_d;
    FILE                    *pfCalibration;     //File Pointer calibration File
    char pcFileName[vaPATHLENGTH+vaNAMELENGTH]; //File name & path
    bool                    bReturnStatus=true;

    vaLog.Print(vaDebug, "¦[    Reading Calibration factors                              ]¦\n");

    // memory allocation
    /*if((factors = (vaCalibrateFactorTyp*)
            malloc(nbOfFactors*sizeof(vaCalibrateFactorTyp)))==NULL)
    {
        vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "calibration factors in readCalibrationFactors\n");
        exit(EXIT_FAILURE);
    }*/

    //create Filenamestring
    strcpy(pcFileName,vaParameters.projectPath());
    //strcat(pcFileName,"/");
    strcat(pcFileName,vaCALIBRATIONPATH);
    strcat(pcFileName,vaCALIBRATIONFILENAME);

    //Open File
    if ((pfCalibration=fopen(pcFileName,"rb"))==NULL){
        vaLog.PrintMsgWithID(Error_OpeningFileID_102,pcFileName);
        bReturnStatus=false;
    }
    //if no error
    else{
        iStatus = fread(&nbOfFactors_d,sizeof(vaCalibrateFactorTyp),1,  pfCalibration);
        if(iStatus)
        {
            if((unsigned int)nbOfFactors_d != nbOfFactors)
            {
                vaLog.PrintMsgWithID(Error_NumberOfCalibratingFactorsID_132,
                    nbOfFactors, (unsigned int)nbOfFactors_d);
                bReturnStatus=false;
            }
            //Read Data in File
            iStatus = fread(factors,sizeof(vaCalibrateFactorTyp),
                              nbOfFactors, pfCalibration);
        }
        if(iStatus){
            vaLog.Print(vaDebug, "¦    read %i calibration factors\n",nbOfFactors);
        }
        else{
            vaLog.PrintMsgWithID(Error_ReadingFileID_106, pcFileName);
            bReturnStatus=false;
        }
    }

    if(bReturnStatus)
        fclose(pfCalibration);
    else
    {           
        vaLog.Print(vaDebug, "Problem with calibration factor file. Setting all factors to 1\n");
        for(i=0; i<nbOfFactors; i++)
            factors[i]=1;
    }
    return bReturnStatus;
}

void VACamera::saveCalibrateRing(vaRingDataTable* pRawImage)
{
    vaRingDataTable* pCalibratedImage;
    long j, lLineIndex=0;
    unsigned int     i;
    long lGreaterThan255=0;

    // memory allocation
    if((pCalibratedImage = (vaRingDataTable*)malloc(sizeof(vaRingDataTable)))==NULL)
    {
        vaLog.PrintMsgWithID(Error_MemoryAllocationID_101,  "acquired ring in saveCalibrateRing");
        exit(EXIT_FAILURE);
    }

    allocateRingTable(pCalibratedImage);

    pCalibratedImage->rHeader=pRawImage->rHeader;
    for(j=0; j<vaParameters.getLinesPerRing(); j++)
    {
        for(i=0; i<nbOfFactors; i++)
        {
            if((int)(pRawImage->pvaValues[lLineIndex+i])*factors[i]<=MAXPIXELVALUE)
                pCalibratedImage->pvaValues[lLineIndex+i]=(unsigned char)(
                                pRawImage->pvaValues[lLineIndex+i]*factors[i]);
            else
            {
                lGreaterThan255++;
                pCalibratedImage->pvaValues[lLineIndex+i]=MAXPIXELVALUE;
            }
        }
        lLineIndex+=nbOfFactors;
    }
    if(lGreaterThan255)
        vaLog.PrintMsgWithID(Error_CalibrationErrorID_133, lGreaterThan255, MAXPIXELVALUE);

    //saveRingData(pCalibratedImage, vaRINGDATAPATH, vaCALIBRATEDRINGFILENAME);
    saveRingData(pCalibratedImage, vaRINGDATAPATH,  vaRINGFILENAME);
    free(pCalibratedImage->pvaValues);
    free(pCalibratedImage);
}

/***************************************************************
    Function Name:grabAndReturnData
    Description: This function grabs Data on the PCDIG card with the specified
                 parameters. The Card is initalisied with PCDtest.txt and 
                 Visual Audio Cam.txt.
                 The Data is returned in the vaRingDataTable, also the header 
                 of this structure is initalised correctly
                 It is possible to save the acquired data to disc with the
                 parameter in vaAcqParams. The data will be saved at 
                 vaRINDATAPATH named vaRINGFILENAMEx.bin where x is the 
                 vaProjectParams.uiRingNumber

    O:  vaRingDataTable *prGrabbedData
    
    used private functions : grab
    */

void VACamera::grabAndReturnData(vaRingDataTable *prGrabbedData){
    int grabCounter=0;
    vaLog.PrintTitleWithRingNo("Aquisition");

    allocateRingTable(prGrabbedData);
    while(!grab(prGrabbedData) && grabCounter<=vaMAXGRABATTEMPTS)
        grabCounter++;
    if(grabCounter>vaMAXGRABATTEMPTS)
    {
        vaLog.PrintMsgWithID(Error_CannotAcquireID_134,grabCounter+1);
        exit(EXIT_FAILURE);
    }

    if(vaParameters.saveBinFile()){     
        if(vaParameters.calibrateAtScanning()){
            saveCalibrateRing(prGrabbedData);
        }
        else{
            saveRingData(prGrabbedData, vaRINGDATAPATH, vaRINGFILENAME);
        }
    }
    vaLog.PrintLine();
}

void VACamera::grabAndReturnFrames(vaRingDataTable *prGrabbedData, unsigned int uiNbOfFrames){
    int grabCounter=0;

    allocateRingTable(prGrabbedData);
    while(!grabFrames(prGrabbedData, uiNbOfFrames) && grabCounter<vaMAXGRABATTEMPTS)
        grabCounter++;
    if(grabCounter==vaMAXGRABATTEMPTS)
    {
        vaLog.PrintMsgWithID(Error_CannotAcquireID_134, grabCounter+1);
        exit(EXIT_FAILURE);
    }
}

/****************************************************************
    Function Name:grabFrames
    Description: This function grabs only some in order to 
                 check the light level or to calibrate the camera for example

    I:  the number of frames to acquire
    O:  acquired Data on disc ringx.bin, 
        optional images imagex.bmp
    */
bool VACamera::grabFrames(vaRingDataTable *prData, unsigned int uiNbOfFrames){
    
    PCICapMod       iCap;               //Card init Object
    CICamera       *cam;                //Camera Object
    int             iActiveBoard;       //?
    BYTE           *pbFinalBuf;         //Pointer to position where next frame
                                        //must be stored
    DWORD           dwFrameCounter=0;       //used in loop
    BYTE           *pbHostBuffFrame;    //pointer to next frame available
    HIFCGRAB        grabID;             //grab session id
    int             iSeqNum;            //Sequence Number of frame locked in
                                        //Ring Buffer
    //unsigned int    uiNbOfLines;
    CAM_ATTR        attr;               //Properties of acquisition
    clock_t         start,stop;         //time measurement
    double          dDuration;          //time measurement
    IFC_GRAB_STATS  myStats;            //Status structure of Ring acquisition
    //int             iStatus;            //Status value
    MEMLOCKHDL      memLockHandle;      // memory handle (to prevent paging)
                                    
    vaLog.Print(vaInfo, "¦[   Grab some frames                                     ]¦\n");

    vaScanner.waitTillCameraReady(30);
    // Select the board
    iActiveBoard=0;     // by default
    iCap=IFC_IfxCreateCaptureModule((char*)"PCD",iActiveBoard,(char*)"PCDtest.txt");
    //iCap->EnableJitGrabMemLock(); // TODO BAPST uncomment ?

#ifdef FB_IFC_API
    CICapMod_EnableJitGrabMemLock(iCap);
    cam = CICapMod_GetCam(iCap, 0); 
    CICamera_GetAttr(cam, &attr, TRUE);// Get the current acquisition dimensions
#else
    iCap->EnableJitGrabMemLock();
    cam =    iCap->GetCam(0);
    cam->GetAttr(&attr);// Get the current acquisition dimensions
#endif

    //Init RingDataHeader
    prData->rHeader.ucBitsPerPxl = attr.dwBytesPerPixel;    //  (unsigned char)vaParameters.getAcqFormat();
    prData->rHeader.usPxlPerLine = attr.dwWidth;    //  vaParameters.getPxlPerLine();
    vaParameters.setLinesPerRing(attr.dwWidth);

    //uiNbOfLines = uiNbOfFrames*attr.dwHeight;
    
    pbFinalBuf = prData->pvaValues;
    start = clock();

    // set board in mode: grab into host circular buffer
#ifdef FB_IFC_API
  memLockHandle=CICapMod_LockMem(iCap, pbFinalBuf, (DWORD)(vaSECURITYFACTOR*vaParameters.getMaxLinesPerRing()));
  grabID = CICamera_Grab_HostBufEx(cam,  0,pbFinalBuf,(int)(vaSECURITYFACTOR*uiNbOfFrames),uiNbOfFrames,0,0,0,0);
#else
    memLockHandle=iCap-> LockMem(      pbFinalBuf, (DWORD)(vaSECURITYFACTOR*vaParameters.getMaxLinesPerRing()));
  grabID = cam->  Grab(      0,pbFinalBuf,(int)(vaSECURITYFACTOR*uiNbOfFrames),uiNbOfFrames);
#endif

/////////////
// use the free running trigger to grab some lines 
// to overcome the problem of the first black lines
#ifdef FB_IFC_API
    CICamera_SetAcqParam(cam, PCD_EXSYNC_MODE, PCD_EXSYNC_FREE_RUNNING, 0);
    while((iSeqNum=CICamera_GrabWaitFrameEx(cam, grabID,
                      NULL, //&pbHostBuffFrame,
                      IFC_WAIT_NEWER_FRAME,
                      1,
                      TRUE, NULL, NULL)) <0) {} // Empty loop !
    CICamera_SetAcqParam(cam, PCD_EXSYNC_MODE, PCD_EXSYNC_TRIG1, 0);
    CICamera_GrabReleaseEx(cam, grabID,iSeqNum);
    CICamera_FreezeEx(cam, grabID);
    grabID = CICamera_Grab_HostBufEx(cam, 0,pbFinalBuf,(int)(vaSECURITYFACTOR*uiNbOfFrames),IFC_INFINITE_FRAMES,0,0,0,0);
    if ((iSeqNum=CICamera_GrabWaitFrameEx(cam,
              grabID,
                          &pbHostBuffFrame,
                          IFC_WAIT_NEWER_FRAME,
                          vaFIRSTLINEGRABTIMEOUT,
                          TRUE, NULL, NULL))>=0) {  
        CICamera_GrabReleaseEx(cam, grabID,iSeqNum);
        dwFrameCounter=1;
        while(dwFrameCounter<uiNbOfFrames && iSeqNum>=0) {
            // Wait for a new frame to become available, and lock it
            // so it can’t be overwritten while we are processing it
            if ((iSeqNum=CICamera_GrabWaitFrameEx(cam, grabID,
                          &pbHostBuffFrame,
                          IFC_WAIT_NEWER_FRAME,
                          vaGRABTIMEOUT,
                          TRUE, NULL, NULL))>=0) {  
                CICamera_GrabReleaseEx(cam, grabID,iSeqNum);
                dwFrameCounter++;
            }
        }
    }
    stop = clock();
    CICamera_GrabReleaseEx(cam, grabID,iSeqNum);
    /*iStatus =*/ CICamera_GetGrabStats(cam, grabID, &myStats);
    //Release Camera
    CICamera_FreezeEx(cam, grabID);
    CICapMod_UnLockMem(iCap, memLockHandle);
  //free(iCap);
  IFC_IfxDeleteCaptureModule(iCap);
  
#else
  cam->SetAcqParam(     PCD_EXSYNC_MODE, PCD_EXSYNC_FREE_RUNNING);
  while(iSeqNum=cam->GrabWaitFrameEx(grabID,
            NULL, //&pbHostBuffFrame,
            IFC_WAIT_NEWER_FRAME,
            1,
            TRUE)<0) {}  //Empty Loop !
  cam->SetAcqParam(PCD_EXSYNC_MODE, PCD_EXSYNC_TRIG1);
  cam->GrabRelease(grabID,iSeqNum);
  cam->Freeze(grabID);
  grabID = cam->Grab(0,pbFinalBuf,(int)(vaSECURITYFACTOR*uiNbOfFrames),IFC_INFINITE_FRAMES,0,0,0,0);
  if ((iSeqNum=cam->GrabWaitFrameEx(grabID,
              &pbHostBuffFrame,
              IFC_WAIT_NEWER_FRAME,
              vaFIRSTLINEGRABTIMEOUT,
              TRUE))>=0) {  
    cam->GrabRelease(grabID,iSeqNum);
    dwFrameCounter=1;
    while(dwFrameCounter<uiNbOfFrames && iSeqNum>=0) {
      // Wait for a new frame to become available, and lock it
      // so it can’t be overwritten while we are processing it
      if ((iSeqNum=cam->GrabWaitFrameEx(grabID,
              &pbHostBuffFrame,
              IFC_WAIT_NEWER_FRAME,
              vaGRABTIMEOUT,
              TRUE))>=0) {  
        cam->GrabRelease(grabID,iSeqNum);
        dwFrameCounter++;
      }
    }
  }
  stop = clock();
  cam->GrabRelease(grabID,iSeqNum);
  iStatus = cam->GetGrabStats(grabID, &myStats);
  //Release Camera
  cam->Freeze(grabID);
  iCap->UnLockMem(memLockHandle);
  delete iCap;
#endif

    if(myStats.NumberOfFramesLost >0 || myStats.NumberOfFramesLocked >0 ||
        (myStats.NumberOfFramesMissed >0 && iSeqNum>=0) ||
        (myStats.NumberOfFramesMissed >1 && iSeqNum<0) ||
        dwFrameCounter==0 ||
        dwFrameCounter>uiNbOfFrames)
    {
        dDuration = stop - start;
        vaLog.Print(vaInfo, "¦ Grab duration in s : %f  \n",dDuration / 1000);
        vaLog.PrintMsgWithID(Warning_BadAcquisitionFramesID_1,dwFrameCounter);
        return false;
    }
    
    //Init RingDataHeader
    prData->rHeader.uiLinesPerRing = dwFrameCounter*attr.dwHeight;
    return true;
}

/*--------------------------------------------------------
        Definition of Private Members Functions
---------------------------------------------------------*/
void VACamera::allocateRingTable(vaRingDataTable *prTempData)
{   
    // Memory space where the data will be stored
    // vaSECURITYFACTOR is to be sure to have enough memory
    int iBufferLength = (int)(vaSECURITYFACTOR*nbOfFactors*vaParameters.getMaxLinesPerRing());

    if((prTempData->pvaValues = (vaCameraImageTyp*)malloc(iBufferLength*sizeof(vaCameraImageTyp)))==NULL)
    {
        vaLog.PrintMsgWithID(Error_MemoryAllocationID_101,"ring table inVACamera");
        exit(EXIT_FAILURE);
    }
}

bool VACamera::grab(vaRingDataTable *prData){
    
    PCICapMod       iCap;               //Card init Object
    CICamera       *cam;                //Camera Object
    int             iActiveBoard;       //?
    BYTE           *pbFinalBuf;         //Pointer to position where next frame
                                        //must be stored
    DWORD           dwFrameCounter=0;       //used in loop
    BYTE           *pbHostBuffFrame;    //pointer to next frame available
    HIFCGRAB        grabID;             //grab session id
    int             iSeqNum;            //Sequence Number of frame locked in
                                        //Ring Buffer
    CAM_ATTR        attr;               //Properties of acquisition
    unsigned int    uiNbOfFrames;       //Number of frames to acquire
    clock_t         start,stop;         //time measurement
    double          dDuration;          //time measurement
    IFC_GRAB_STATS  myStats;            //Status structure of Ring acquisition
    //int             iStatus;            //Status value
    MEMLOCKHDL      memLockHandle;      // memory handle (to prevent paging)
    unsigned int    iNbEmptyAcqLines=0; // counter of lines to complete the last frame

    vaLog.Print(vaInfo, "¦[   Grab Image                                           ]¦\n");

    //Init RingDataHeader
    prData->rHeader.ucBitsPerPxl = (unsigned char)vaParameters.getAcqFormat();
    prData->rHeader.usPxlPerLine = nbOfFactors;

    // Select the board
    iActiveBoard=0;     // by default
    iCap=IFC_IfxCreateCaptureModule((char*)"PCD",iActiveBoard,(char*)"PCDtest.txt");
    //iCap->EnableJitGrabMemLock();  // TODO BAPST uncomment ?

#ifdef FB_IFC_API
    CICapMod_EnableJitGrabMemLock(iCap);
    vaScanner.waitTillCameraReady(30); 
    cam = CICapMod_GetCam(iCap, 0);
    CICamera_GetAttr(cam, &attr, TRUE);
#else
    iCap->EnableJitGrabMemLock();
    vaScanner.waitTillCameraReady(30); 
    cam = iCap->GetCam(0);
    cam->GetAttr(&attr); // Get the current acquisition dimensions
#endif
    //uiNbOfFrames is the maximum number of frames to grab
    uiNbOfFrames = (unsigned int)(ceil(((float)vaParameters.getMaxLinesPerRing())/attr.dwHeight));
    vaLog.Print(vaDebug,"¦ # of lines/frame: %i  # of desired frames %i\n", 
                attr.dwHeight, vaParameters.getTheoreticalLinesPerRing()/attr.dwHeight);

    pbFinalBuf = prData->pvaValues;
    start = clock();

#ifdef FB_IFC_API 
  // set board in mode: grab into host circular buffer
  memLockHandle=CICapMod_LockMem(iCap, pbFinalBuf, (DWORD)(vaSECURITYFACTOR*vaParameters.getMaxLinesPerRing()));
  grabID = CICamera_Grab_HostBufEx(cam, 0,pbFinalBuf,1,1,0,0,0,0);
  /////////////
  // use the free running trigger to grab some lines 
  // to overcome the problem of the first black lines
  CICamera_SetAcqParam(cam, PCD_EXSYNC_MODE, PCD_EXSYNC_FREE_RUNNING,0);
  while((iSeqNum=CICamera_GrabWaitFrameEx(cam, grabID,
            NULL, //&pbHostBuffFrame,
            IFC_WAIT_NEWER_FRAME,
            1,
            TRUE,NULL,NULL))<0) {}
  CICamera_SetAcqParam(cam, PCD_EXSYNC_MODE, PCD_EXSYNC_TRIG1,0);
  CICamera_GrabReleaseEx(cam, grabID,iSeqNum);
  CICamera_FreezeEx(cam, grabID);
  grabID = CICamera_Grab_HostBufEx(cam, 0,pbFinalBuf,(int)(vaSECURITYFACTOR*uiNbOfFrames),IFC_INFINITE_FRAMES,0,0,0,0);
#else
    // set board in mode: grab into host circular buffer
    memLockHandle=iCap->LockMem(pbFinalBuf, (DWORD)(vaSECURITYFACTOR*vaParameters.getMaxLinesPerRing()));
    grabID = cam->Grab(0,pbFinalBuf,1,1);
  /////////////
  // use the free running trigger to grab some lines 
  // to overcome the problem of the first black lines
    cam->SetAcqParam(PCD_EXSYNC_MODE, PCD_EXSYNC_FREE_RUNNING);
    while(iSeqNum=cam->GrabWaitFrameEx(grabID,
                      NULL, //&pbHostBuffFrame,
                      IFC_WAIT_NEWER_FRAME,
                      1,
                      TRUE)<0) {}
    cam->SetAcqParam(PCD_EXSYNC_MODE, PCD_EXSYNC_TRIG1);
    cam->GrabRelease(grabID,iSeqNum);
    cam->Freeze(grabID);
    grabID = cam->Grab(0,pbFinalBuf,(int)(vaSECURITYFACTOR*uiNbOfFrames),IFC_INFINITE_FRAMES);
#endif
/////////////   

#ifdef FB_IFC_API 
  if ((iSeqNum=CICamera_GrabWaitFrameEx(cam, grabID,
              &pbHostBuffFrame,
              IFC_WAIT_NEWER_FRAME,
              vaFIRSTLINEGRABTIMEOUT,
              TRUE,NULL,NULL))>=0) {  
    CICamera_GrabReleaseEx(cam, grabID,iSeqNum);
    dwFrameCounter=1;
    while(dwFrameCounter<uiNbOfFrames && iSeqNum>=0) {
      // Wait for a new frame to become available, and lock it
      // so it can’t be overwritten while we are processing it
      if ((iSeqNum=CICamera_GrabWaitFrameEx(cam, grabID,
              &pbHostBuffFrame,
              IFC_WAIT_NEWER_FRAME,
              vaGRABTIMEOUT,
              TRUE, NULL, NULL))>=0) {  
      // Release the frame back into the active circular acquistion buffer
        CICamera_GrabReleaseEx(cam, grabID,iSeqNum);
        dwFrameCounter++;
      }
    }
  }
#else
    if ((iSeqNum=cam->GrabWaitFrameEx(grabID,
                          &pbHostBuffFrame,
                          IFC_WAIT_NEWER_FRAME,
                          vaFIRSTLINEGRABTIMEOUT,
                          TRUE))>=0) {  
        cam->GrabRelease(grabID,iSeqNum);
        dwFrameCounter=1;
        while(dwFrameCounter<uiNbOfFrames && iSeqNum>=0) {
            // Wait for a new frame to become available, and lock it
            // so it can’t be overwritten while we are processing it
            if ((iSeqNum=cam->GrabWaitFrameEx(grabID,
                          &pbHostBuffFrame,
                          IFC_WAIT_NEWER_FRAME,
                          vaGRABTIMEOUT,
                          TRUE))>=0) {  
            // Release the frame back into the active circular acquistion buffer
                cam->GrabRelease(grabID,iSeqNum);
                dwFrameCounter++;
            }
        }
    }
#endif
    stop = clock();

    // use the software trigger to grab some lines to complete the last frame
#ifdef FB_IFC_API 
  CICamera_SetAcqParam(cam, PCD_EXSYNC_MODE, PCD_EXSYNC_SOFT_TRIG, 0);
  while((iSeqNum=CICamera_GrabWaitFrameEx(cam, grabID,
              &pbHostBuffFrame,
              IFC_WAIT_NEWER_FRAME,
              1,
              TRUE,NULL, NULL))<0 && iNbEmptyAcqLines<attr.dwHeight) {
    CICamera_SetAcqParam(cam, P_GEN_SW_TRIGGER, 0, 0);  // generates SW trigger signal
    iNbEmptyAcqLines++;
  }
  CICamera_GrabReleaseEx(cam, grabID,iSeqNum);
  if(iSeqNum>0){ // last frame is completed
    dwFrameCounter++;
    vaLog.Print(vaDebug, "¦ # of lines acquired to complete the last frame: %i\n", iNbEmptyAcqLines);
  } else {
    vaLog.PrintMsgWithID(Warning_BadLastFrame_2);
  }
  /*iStatus =*/ CICamera_GetGrabStats(cam, grabID, &myStats);
  //Release Camera
  CICamera_FreezeEx(cam, grabID);
  CICapMod_UnLockMem(iCap, memLockHandle);
  //free(iCap);
  IFC_IfxDeleteCaptureModule(iCap);
#else
    cam->SetAcqParam(PCD_EXSYNC_MODE, PCD_EXSYNC_SOFT_TRIG);
    while((iSeqNum=cam->GrabWaitFrameEx(grabID,
                          &pbHostBuffFrame,
                          IFC_WAIT_NEWER_FRAME,
                          1,
                          TRUE))<0 && iNbEmptyAcqLines<attr.dwHeight) {
        cam->SetAcqParam(P_GEN_SW_TRIGGER, 0);  // generates SW trigger signal
        iNbEmptyAcqLines++;
    }
    cam->GrabRelease(grabID,iSeqNum);
    if(iSeqNum>0){ // last frame is completed
        dwFrameCounter++;
        vaLog.Print(vaDebug, "¦ # of lines acquired to complete the last frame: %i\n", iNbEmptyAcqLines);
    } else {
        vaLog.PrintMsgWithID(Warning_BadLastFrame_2);
    }
    iStatus = cam->GetGrabStats(grabID, &myStats);
    //Release Camera
    cam->Freeze(grabID);
    iCap->UnLockMem(memLockHandle);
  delete iCap;
#endif
    if(myStats.NumberOfFramesLost >0 || 
        (myStats.NumberOfFramesMissed >0 && iSeqNum>=0) ||
        (myStats.NumberOfFramesMissed >1 && iSeqNum<0) ||
        myStats.NumberOfFramesLocked >0)
    {
        vaLog.PrintMsgWithID(Error_FrameMissedID_135);
        vaLog.Print(vaInfo, 
            "¦ %i frames lost \n",myStats.NumberOfFramesLost);
        vaLog.Print(vaInfo, 
            "¦ %i frames missed \n",myStats.NumberOfFramesMissed);
        vaLog.Print(vaInfo, 
            "¦ %i frames locked \n",myStats.NumberOfFramesLocked);
        vaLog.Print(vaInfo, 
            "¦ %i frames delivered \n",myStats.NumberOfFramesAwaitDelivery);
        vaLog.Print(vaInfo, 
            "¦ CurrentFrameSeqNum: %i \n",myStats.CurrentFrameSeqNum);
    }

    prData->rHeader.uiLinesPerRing = dwFrameCounter*attr.dwHeight-iNbEmptyAcqLines;
    vaParameters.setLinesPerRing(prData->rHeader.uiLinesPerRing);

    if(prData->rHeader.uiLinesPerRing<vaParameters.getMinLinesPerRing() ||
        prData->rHeader.uiLinesPerRing>vaParameters.getMaxLinesPerRing() )
    {
        dDuration = stop - start;
        vaLog.PrintMsgWithID(Warning_BadAcquisitionLinesID_3,
            prData->rHeader.uiLinesPerRing, vaParameters.getTheoreticalLinesPerRing(), 
            vaParameters.getLinesPerRingTolerance());
        vaLog.Print(vaInfo, "¦ Duration in s : %f  \n",((float)dDuration)/ 1000);
        return false;
    }
    
    dDuration = stop - start;
    //Write Log File
    vaLog.Print(vaInfo, "¦ %i frames grabbed, %i lines acquired\n",dwFrameCounter, prData->rHeader.uiLinesPerRing);
    vaLog.Print(vaInfo, "¦ Duration in s : %f  \n",dDuration / 1000);

    vaLog.Print(vaInfo, "¦[    Grab Done                                           ]¦\n");
    return true;
}

/*--------------------------------------------------------
saveRingData: save one ring in grey levels
---------------------------------------------------------*/
void VACamera::saveRingData(vaRingDataTable *prData, const char* pcPathName, const char* pcRingName){

    unsigned int iStatus;           //Number of Bytes saved in ringx.bin File
    FILE *pRingFile;            //File Pointer ringx.bin File
    char pcFileName[vaPATHLENGTH+vaNAMELENGTH]; //File name& path
    char pcSeqNum[vaCHARNUMLENGTH];     // number of file saved x
    const char* pcProjectPath=vaParameters.projectPath();

    //create Filenamestring
    strcpy(pcFileName,pcProjectPath);
    //strcat(pcFileName,"/");
    strcat(pcFileName,pcPathName);
    strcat(pcFileName,pcRingName);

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
        //Write Data in File
        size_t nbBytesToSave=prData->rHeader.uiLinesPerRing*
                          prData->rHeader.usPxlPerLine*sizeof(vaCameraImageTyp);
        iStatus = fwrite(prData,1,sizeof(vaRingDataHeader),pRingFile);
        iStatus += fwrite(prData->pvaValues,1, nbBytesToSave, pRingFile);
        if(iStatus!=nbBytesToSave+sizeof(vaRingDataHeader))
        {   
            vaLog.PrintMsgWithID(Error_CreatingFileID_104, pcFileName);
            vaLog.Print(vaDebug, "Problem while saving ring: %i bytes saved instead of %i\n",iStatus, nbBytesToSave);
        }
        else
            vaLog.Print(vaDebug, "¦    Number of bytes saved %i\n",iStatus);

    }
    //Close File
    fclose(pRingFile);
    //delete[] pcProjectPath; delete[] pcFileName; delete[] pcSeqNum;
    vaLog.PrintEmptyLine();
}
