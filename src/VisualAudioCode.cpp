/*-------------------------------------------------------
 VisualAudioCode.cpp

 Sylvain Stotzer
 Version 2.0
 created: 26.10.01, Fribourg
 last modified: 2008, Fribourg

 Function : main()
 ---------------------------------------------------------*/

#include "AudioProc.h"
#include "VAring.h"
#include "acquiredRing.h"
#include "vacenter.h"
#include "VAScanner.h"
#include "VACamera.h"
#include "fwdInfoFile.h"
#include "BDRS.h"
#include "BDRSlinkingGeneral.h"
#include "Correlation.h"
#include "va_last_h.h"  //BAPST
#include "vaParameters.h"
#include "ParametersParser.h"

#include <iostream>	//MARIOTTI for cout

//MARIOTTI: added this functions, in order to split the main function (spaghetti code)
static void acquireRing();
static void processRingFromFile(VA_ring &ring);
static void acquireDisc(VA_ring &ring, VACamera &vaCamera);
static void processDiscFromFiles(VA_ring &ring, vaSoundTable *pSoundData);
static void runEntireDisc(VA_ring &ring, vaSoundTable *pSoundData);
static void bdrsAcquire(VA_ring &ring, VACamera *vaCamera);
static void bdrsExtractTraces(VA_ring &ring);
static void bdrsChunkLink(vaSoundTable* pSoundData);

int main(int argc, char* argv[])
{
    std::cout << "Program started!" << std::endl;
    //printf("max mem size: %li kB\n",(long)availableMemoryInMB());
    //fflush(stdout);

    // Acquired grayscale image
    acquiredRing *acquiredData;

    vaSoundTable* pSoundData = allocateSoundTable();
    //vaSoundTable  *pSoundDataForBDRS;

    // BDRS objects
    bdrsAttr.cracksDefinition = NULL;

    // Start process
    clock_t cStartTime = clock();
    try
    {
        ParametersParser parser;

        try
        {
            // Loads the parameters from the ini file
            parser.parse(argc, argv, vaParameters.getGlobalParams());
        }
        catch(const std::exception& e)
        {
            std::cerr << "Error: " << e.what() << std::endl
                      << "try option --help for more informations about usage" << std::endl;

            return EXIT_FAILURE;
        }

        // Init the log file in the path defined in vaParameters.Init()
        vaLog.InitLog();

        // Called once the log file is created!
        vaParameters.checkValidityIOfParams();

        VA_ring ring;
        vaCenter* centerTool = new vaCenter();

        vaCamera = new VACamera();

        //const std::vector<vaProgramModes>& progModes = parser.getProgramModes();
        bool discWasCut = false;

        //for(std::vector<vaProgramModes>::const_iterator i = progModes.begin(); i != progModes.end(); ++i)
        while(vaParameters.hasNextRunningMode())
        {
            // Set the current running mode (processing type)
            //vaProgramModes crtMode = *i;
            //vaParameters.setRunningMode(crtMode);
            vaProgramModes crtMode = vaParameters.getRunningMode();

            if (crtMode != vaCalibrateCamera && vaParameters.calibrateAtScanning())
                vaCamera->readCalibrationFactors();
            acquiredData = new acquiredRing();

            switch (crtMode)
            {
                // one ring processing modes
                case vaAcquireRing:
                    acquireRing();
                    break;
                case vaProcessRingFromFile:
                    processRingFromFile(ring);
                    if (vaParameters.getDiscIsCut())
                        discWasCut = true;
                    break;
                case vaAudioRingFromFile:
                    printf("--- Audio process ring from file\n");
                    fflush(stdout);
                    vaAudioProcessing.vaAudioProcessWithTmpFile();
                    break;
                case vaAcquireDisc: // whole disk processing modes
                    acquireDisc(ring, *vaCamera);   // acquired images in files
                    break;
                case vaProcessDiscFromFiles:    // process from already acquired files
                    processDiscFromFiles(ring, pSoundData);
                    break;
                case vaAudioDiscFromFile:
                    printf("--- Audio process disc from file\n");
                    vaPutRingsTogether(pSoundData, true);
                    vaAudioProcessing.vaAudioProcessWithTable(pSoundData);
                    break;
                case vaRunEntierDisc:   // acquired and process
                    runEntireDisc(ring, pSoundData);
                    break;
                case bdrsAcquisition:   // Lionel added for BDRS
                    bdrsAcquire(ring, vaCamera);
                    break;
                case bdrsGlobalView:
                case bdrsTracesExtraction:
                    bdrsExtractTraces(ring);
                    break;
                case bdrsChunkLinking:
                    bdrsChunkLink(pSoundData);
                    break;
                case vaCenterFilm:  // utility modes
                    printf("--- Center the film on the scanner\n");
                    fflush(stdout);
                    vaScanner.startScanner();
                    acquiredData->getImageFromCamera();
                    if (vaScanner.correctCentering(centerTool->getCorrection(acquiredData)))
                        printf("--- Center was correctly performed\n");
                    else
                    {
                        printf("--- Center performed with errors\n");
                        vaLog.PrintMsgWithID(Error_CenteringID_120);
                    }
                    vaScanner.stopScanner();
                    break;
                case vaMeasureCentering:
                    printf("--- Measure centering from file\n");
                    acquiredData->getImageFromFile();
                    centerTool->getCorrection(acquiredData);
                    break;
                case vaCalibrateCamera:
                    printf("--- Calibrate the camera\n");
                    vaScanner.startScanner();
                    vaCamera->calibrate();
                    vaScanner.stopScanner();
                    break;
                default:
                    vaLog.PrintMsgWithID(Error_BadProcessModeID_121, crtMode);
                    break;
            }

            if(discWasCut)
                break;

            // Go to the next running mode
            vaParameters.nextRunningMode();
        }

        delete centerTool; //BAPST MemLeak
        delete vaCamera;
        //delete acquiredData;//BAPST MemLeak
    }
    catch (const char *str)
    {
        vaLog.PrintMsgWithID(Error_UnknownExceptionID_107, str);
    }

    clock_t cFinishTime = clock();
    double dTotalDuration = double(cFinishTime - cStartTime);
    vaLog.Print(vaInfo, "| Total Duration in sec: %e \n", dTotalDuration / 1000);
    vaLog.CloseLogFile();

    // End of process
    return 0;
}

/******************************************************************************
 * Performs the ring acquisition.
 * MARIOTTI: added to reduce size of main function (spaghetti code)
 ******************************************************************************/
static void acquireRing()
{
    vaRingDataTable tmpRingDataTable;
    printf("---Acquire ring\n");
    fflush(stdout);
    vaScanner.startScanner();
    vaParameters.setSaveBinFile(true);
    vaCamera->grabAndReturnData(&tmpRingDataTable);
    vaScanner.stopScanner();
    free(tmpRingDataTable.pvaValues);
}

/******************************************************************************
 * Performs the ring processing.
 * MARIOTTI: added to reduce size of main function (spaghetti code)
 ******************************************************************************/
static void processRingFromFile(VA_ring &ring)
{
    acquiredRing *acquiredData = new acquiredRing();
    vaForwardInfo rForwardInformation;

    printf("--- Process ring from file\n");
    fflush(stdout);
    acquiredData->getImageFromFile();

    ring.extractSound(acquiredData);
    rForwardInformation = ring.getFwdInformation();

    acquiredData->freeMemory();
    delete acquiredData;
}

/******************************************************************************
 * Performs the disc acquisition.
 * MARIOTTI: added to reduce size of main function (spaghetti code)
 ******************************************************************************/
static void acquireDisc(VA_ring &ring, VACamera &vaCamera)
{
    vaRingDataTable tmpRingDataTable;
    vaForwardInfo rForwardInformation;
    vaForwardControl rFwdCtrl;
    int colOffs;
    bool bOneMoreRing = false;

    printf("--- Acquire disc\n");
    fflush(stdout);
    vaScanner.startScanner();
    vaParameters.setSaveBinFile(true);
    rForwardInformation.bTracesFound = true;
    rForwardInformation.uiPxlForward = vaParameters.getDefaultPixelsForward();

    do
    {
        vaCamera.grabAndReturnData(&tmpRingDataTable);
        rForwardInformation.uiRingNumber = vaParameters.getRingNumber();

        // Test if inter-ring shift must be corrected
        if ((vaParameters.isOffsetCorrection()) && (rForwardInformation.uiRingNumber != 0))
        {
            colOffs = offset(rForwardInformation.uiRingNumber - 1,
                    rForwardInformation.uiRingNumber);
            rFwdCtrl.rProcessingInfo = rForwardInformation;
            rFwdCtrl.rProcessingInfo.uiPxlForward =
                    rForwardInformation.uiPxlForward + colOffs;
            rFwdCtrl.uiUmForward = uiUmFwd;
            rFwdCtrl.uliMotorForward = uliMotFwd;
            rFwdCtrl.rProcessingInfo.uiRingNumber--;
            vaFwdFile.saveForwInformation(rFwdCtrl);
            vaLog.Print(vaInfo, "¦  Real Forward : %i pixels\n",
                    rFwdCtrl.rProcessingInfo.uiPxlForward);
            bOneMoreRing = vaScanner.radialForward(rForwardInformation);
            vaParameters.incrementSequenceNumber();
            vaParameters.incrementCurrentRingOffset(
                    ring.getFwdInformation().uiPxlForward);
            free(tmpRingDataTable.pvaValues);
        }
        else
        {
            bOneMoreRing = vaScanner.radialForward(rForwardInformation);
            vaParameters.incrementSequenceNumber();
            vaParameters.incrementCurrentRingOffset(
                    ring.getFwdInformation().uiPxlForward);
            free(tmpRingDataTable.pvaValues);
        }
    } while (bOneMoreRing);
    vaScanner.stopScanner();

    // Write last forward
    if (vaParameters.isOffsetCorrection())
    {
        rFwdCtrl.rProcessingInfo = rForwardInformation;
        rFwdCtrl.uiUmForward = uiUmFwd;
        rFwdCtrl.uliMotorForward = uliMotFwd;
        vaFwdFile.saveForwInformation(rFwdCtrl);
    }
}

/******************************************************************************
 * Performs the disc processing.
 * MARIOTTI: added to reduce size of main function (spaghetti code)
 ******************************************************************************/
static void processDiscFromFiles(VA_ring &ring, vaSoundTable *pSoundData)
{
    vaForwardControl *prForwContTable = new vaForwardControl[vaMAXSTRUCTS];
    vaForwardInfo rForwardInformation;
    acquiredRing *acquiredData = new acquiredRing();
    int nbOfRings = vaFwdFile.vaLoadForwControls(prForwContTable, true);
    int i;
    bool bOneMoreRing = false;

    printf("---ProcessDiscFromFiles\n");
    fflush(stdout);

    // BAPST: very strange... nbOfRings should be (stopRingNo-startRingNo +1)
    if (!vaParameters.processAllRings()) //Not all rings are to be processed
        nbOfRings = vaParameters.getStopRingNo() + 1;

    i = vaParameters.getStartRingNo();

    do
    {
        rForwardInformation = prForwContTable[i].rProcessingInfo;

        if (acquiredData->getImageFromFile() != 0)
        {
            ring.setprForwInformation(&rForwardInformation);
            bOneMoreRing = ring.extractSound(acquiredData);
            vaFwdFile.saveForwInformation(prForwContTable[i]);
            vaLog.Print(vaInfo, "¦  Offset for next ring:  %i pixels\n",
                    rForwardInformation.uiPxlForward);
            vaParameters.incrementSequenceNumber();
            vaParameters.incrementCurrentRingOffset(
                    rForwardInformation.uiPxlForward);
            acquiredData->freeMemory();
            //delete acquiredData;
        }
        else
            bOneMoreRing = false;

        i++;
    }
    while (i < nbOfRings && bOneMoreRing);

    if (vaParameters.getRingNumber() > vaParameters.getStartRingNo() + 1 || (vaParameters.getRingNumber() == vaParameters.getStartRingNo() + 1 && bOneMoreRing))
    {
        vaPutRingsTogether(pSoundData);
        vaAudioProcessing.vaAudioProcessWithTable(pSoundData);
    }

    acquiredData->freeMemory();
    delete acquiredData;
    delete[] prForwContTable;
}

/******************************************************************************
 * Runs the entire disc.
 * MARIOTTI: added to reduce size of main function (spaghetti code)
 ******************************************************************************/
static void runEntireDisc(VA_ring &ring, vaSoundTable *pSoundData)
{
    acquiredRing *acquiredData = new acquiredRing();
    vaForwardInfo rForwardInformation;
    bool bOneMoreRing = false;

    printf("--- Run entier disc\n");

    vaScanner.startScanner();

    do
    {
        acquiredData->getImageFromCamera();

        // MARIOTTI: initialize initLine according to user configs
        switch (vaParameters.getTraceFinderCenteringMode())
        {
            case onLineZero:
                //initLine = 0;  //BAPST: never used
                break;
            case onLineNbOfLinesForTraceFinder:
                //initLine = vaParameters.getNbOfLinesForTraceFinder();  //BAPST: never used
                break;
        }
        ring.extractSound(acquiredData);
        rForwardInformation = ring.getFwdInformation();
        bOneMoreRing = vaScanner.radialForward(rForwardInformation);
        vaParameters.incrementSequenceNumber();
        vaParameters.incrementCurrentRingOffset(
                rForwardInformation.uiPxlForward);
        acquiredData->freeMemory();
    }
    while (bOneMoreRing);

    vaScanner.stopScanner();
    if (vaParameters.getRingNumber() > vaParameters.getStartRingNo() + 1 || rForwardInformation.bTracesFound)
    {
        vaPutRingsTogether(pSoundData);
        vaAudioProcessing.vaAudioProcessWithTable(pSoundData);
    }

    acquiredData->freeMemory();
    delete acquiredData;
}

/******************************************************************************
 * acquires a broken disc
 * MARIOTTI: added to reduce size of main function (spaghetti code)
 ******************************************************************************/
static void bdrsAcquire(VA_ring &ring, VACamera *vaCamera)
{
    vaForwardInfo rForwardInformation;
    vaRingDataTable tmpRingDataTable;
    vaForwardControl rFwdCtrl;
    int colOffs;
    bool bOneMoreRing = false;

    //Acquire disc in the first place
    printf("--- Acquire disc\n");
    fflush(stdout);
    vaScanner.startScanner();
    vaParameters.setSaveBinFile(true);
    rForwardInformation.bTracesFound = true;
    rForwardInformation.uiPxlForward = vaParameters.getDefaultPixelsForward();
    do
    {
        vaCamera->grabAndReturnData(&tmpRingDataTable);
        rForwardInformation.uiRingNumber = vaParameters.getRingNumber();
        //test if inter-ring shifting must be corrected
        if ((vaParameters.isOffsetCorrection())
                && (rForwardInformation.uiRingNumber != 0))
        {
            colOffs = offset(rForwardInformation.uiRingNumber - 1,
                    rForwardInformation.uiRingNumber);
            rFwdCtrl.rProcessingInfo = rForwardInformation;
            rFwdCtrl.rProcessingInfo.uiPxlForward =
                    rForwardInformation.uiPxlForward + colOffs;
            rFwdCtrl.uiUmForward = uiUmFwd;
            rFwdCtrl.uliMotorForward = uliMotFwd;
            rFwdCtrl.rProcessingInfo.uiRingNumber--;
            vaFwdFile.saveForwInformation(rFwdCtrl);
            vaLog.Print(vaInfo, "¦  Real Forward : %i pixels\n",
                    rFwdCtrl.rProcessingInfo.uiPxlForward);
            bOneMoreRing = vaScanner.radialForward(rForwardInformation);
            vaParameters.incrementSequenceNumber();
            vaParameters.incrementCurrentRingOffset(
                    ring.getFwdInformation().uiPxlForward);
            free(tmpRingDataTable.pvaValues);
        }
        else
        {
            bOneMoreRing = vaScanner.radialForward(rForwardInformation);
            vaParameters.incrementSequenceNumber();
            vaParameters.incrementCurrentRingOffset(
                    ring.getFwdInformation().uiPxlForward);
            free(tmpRingDataTable.pvaValues);
        }
    } while (bOneMoreRing);
    vaScanner.stopScanner();
    //write last forward
    if (vaParameters.isOffsetCorrection())
    {
        rFwdCtrl.rProcessingInfo = rForwardInformation;
        rFwdCtrl.uiUmForward = uiUmFwd;
        rFwdCtrl.uliMotorForward = uliMotFwd;
        vaFwdFile.saveForwInformation(rFwdCtrl);
    }
}

/******************************************************************************
 * extracts traces of a broken disc
 * MARIOTTI: added to reduce size of main function (spaghetti code)
 ******************************************************************************/
static void bdrsExtractTraces(VA_ring &ring)
{
    acquiredRing *acquiredData = new acquiredRing();
    vaForwardControl *prForwContTable = new vaForwardControl[vaMAXSTRUCTS];
    vaForwardInfo rForwardInformation;
    int iNumberOfStruct = vaFwdFile.vaLoadForwControls(prForwContTable, true);
    int i;
    bool bOneMoreRing = false;

    printf("--- Extract traces\n");
    //fflush(stdout);

    vaParameters.setRingLeftBorders(iNumberOfStruct, prForwContTable);
    i = vaParameters.getStartRingNo(); //start ring number is always 0
    rForwardInformation = prForwContTable[i].rProcessingInfo;

    //Extract chunk definition
    startBDRS(rForwardInformation, iNumberOfStruct);
    vaParameters.setRingNumber(i);
    // BAPST: for bad reasons (my demo data has fewer rings than fwdControl announces...)
    if (!vaParameters.processAllRings())
    {
        iNumberOfStruct = vaParameters.getStopRingNo();
    }

    //Traces extraction
    do
    {
        rForwardInformation = prForwContTable[i].rProcessingInfo;
        if (acquiredData->getImageFromFile() != 0)
        {
            ring.setprForwInformation(&rForwardInformation);
            bOneMoreRing = ring.extractSoundForBDRS(acquiredData);
            vaFwdFile.saveForwInformation(prForwContTable[i]);
            vaLog.Print(vaInfo, "¦  Offset for next ring:  %i pixels\n",
                    rForwardInformation.uiPxlForward);
            vaParameters.incrementSequenceNumber();
            vaParameters.incrementCurrentRingOffset(
                    rForwardInformation.uiPxlForward);
            acquiredData->freeMemory();
        }
        else
            bOneMoreRing = false;

        i++;
    } while (i < iNumberOfStruct && bOneMoreRing);

    //delete acquiredData;
    delete[] prForwContTable;
}

/******************************************************************************
 * links chunks of a broken disc
 * MARIOTTI: added to reduce size of main function (spaghetti code)
 ******************************************************************************/
static void bdrsChunkLink(vaSoundTable* pSoundData)
{
    vaForwardControl *prForwContTable = new vaForwardControl[vaMAXSTRUCTS];
    BDRS_traceCollection *allTraces;
    pBDRSsound soundExtractor;
    BDRSfrontierParser *frontierParser;
    int iNumberOfStruct = vaFwdFile.vaLoadForwControls(prForwContTable, true);
    bool autoDetectWayOfReading, wayIsCorrect, soundWillBeProcessed;

    printf("--- Linking the chunks\n");
    fflush(stdout);

    loadCracksDefinition();
    vaParameters.setRingLeftBorders(iNumberOfStruct, prForwContTable);

    autoDetectWayOfReading = true;
    wayIsCorrect = false;
    while (!wayIsCorrect)
    {
        allTraces = new BDRS_traceCollection();
        allTraces->prepareData();
        frontierParser = new BDRSfrontierParser(allTraces->getTracesLists(),
                allTraces->getNbOfChunks(), allTraces->getNbOfRings());
        frontierParser->extractFrontiers();
        frontierParser->combineFrontiers(autoDetectWayOfReading,
                vaParameters.readFromInnerToOuter());
        soundWillBeProcessed = frontierParser->linkTheFrontiers();

        //Check way of reading
        if (soundWillBeProcessed)
        {
            printf("--- Init sound processing\n");
            fflush(stdout);
            wayIsCorrect = frontierParser->initSoundProcessing(pSoundData,
                    !autoDetectWayOfReading);
            if (!wayIsCorrect)
            {
                if (vaParameters.readFromInnerToOuter())
                {
                    printf(
                            "--- Way of reading invalid: change way to outer to inner\n");
                }
                else
                {
                    printf(
                            "--- Way of reading invalid: change way to inner to outer\n");
                }
                delete allTraces;
                delete frontierParser;
                vaParameters.setReadFromCenterToBorder(
                        !vaParameters.readFromInnerToOuter());
                autoDetectWayOfReading = false;
            }
        }
        else
        {
            //EXIT if sound will not be processed
            wayIsCorrect = true;
        }
    }

    //Extract Sound
    if (soundWillBeProcessed)
    {
        printf("--- Processing sound\n");
        fflush(stdout);
        soundExtractor = new bdrsSound(pSoundData->rHeader.uiNbOfSamples,
                allTraces->getMeanTraceSize(), 1);
        soundExtractor->putTracesTogether(frontierParser->getStartOfSong(),
                pSoundData);
        //filter and create WAV file
        vaAudioProcessing.vaAudioProcessWithTable(pSoundData);
        delete soundExtractor;
        printf("--- Sound processed\n");
        fflush(stdout);
    }
    else
    {
        printf("--- EXIT without sound processed\n");
    }
    fflush(stdout);
    delete allTraces;
    delete frontierParser;
}

/******************************************************************************
 * availableMemoryInMB: returns the biggest memory block that can be allocated
 ******************************************************************************/
size_t availableMemoryInMB()
{
    size_t size = 50000000;
    char *mem;
    mem = (char*) malloc(size);
    while (mem != NULL)
    {
        free(mem);
        mem = (char*) malloc(size);
        size += 10000000;
    }

    return ((size - 10000000) / 1024);
}

/******************************************************************************
 * allocateSt_line_info:
 ******************************************************************************/
st_line_info* allocateSt_line_info()
{
    return allocateSt_line_info(256); //magic number lionel
}

st_line_info* allocateSt_line_info(int size)
{
    st_line_info* newSt_line_info = NULL;

    newSt_line_info = new st_line_info;
    newSt_line_info->p_white_pixels = new st_white_pixels[size];
    newSt_line_info->nb_white_pixels = 0;

    return newSt_line_info;
}

