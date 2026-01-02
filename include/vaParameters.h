/*********************************************************************
Visual Audio Project
Author: Sylvain Stotzer

Function: encapsulates the parameter file project.ini and some flags used
             for the processing
**********************************************************************/

#ifndef VAPARAM
#define VAPARAM

#include <stdio.h>
#include <vector>
#include "VisualAudio.h"

#define vaINITFILENAME "project.ini"
#define vaREADCHARLEN 400

//  Forwardinformation set by RingProcessing Block
typedef struct
{
    unsigned int    uiRingNumber;     //Number of Ring Acquisition
    bool            bTracesFound;     //Are valid Traces found in this Acquisition
    unsigned int    uiPxlForward;     //Number of Pixels to forward
} vaForwardInfo;

//  Forwardcontrol stored in vaFORWCONTFILE ForwardControl.bi
typedef struct
{
    vaForwardInfo rProcessingInfo;      //Forward and Ring information
    unsigned int uiUmForward;           //micrometers to forward
    unsigned long int uliMotorForward;  //Motor impuls to forward
} vaForwardControl;

//*********************
// Constant definitions
//*********************
#define vaCURRENTVERSION    "V9.0"  // To be compared with 1st line in the project.ini file
#define vaPATHLENGTH        300     //used for path char tables
#define vaNAMELENGTH        200     //used for FileName char tables
#define vaCHARNUMLENGTH     4       //used for sequence number of rings
#define MAXPIXELVALUE       255     //for 8 bit grey levels  (white)
#define MINPIXELVALUE       0       //for 8 bit grey levels  (black)
#define vaMAXSTRUCTS        150     //Maximum of structs ever stored in vaFORWCONTFILE
#define vaTRACEIDLENGTH     8       

static const int    iWrongPixelValue = -1; // used to mark the undefined samples
static const double dWrongPixelValue = -1; // used to mark the undefined samples
static const float  fWrongPixelValue = -1; // used to mark the undefined samples  

static const int    uiInitRingNo=0; // No of the first ring, is automatically incremented at after each ring

// record speeds
static const float  va33RPM=100.0f/3;
static const float  va45RPM=45;
static const float  va78RPM=78;

// scanning speeds (lines per scanner rotation)
static const int    theoreticalSamplesPerRing65K=65536;
static const int    theoreticalSamplesPerRing130K=131072;
static const int    theoreticalSamplesPerRing50K=50000;
static const int    theoreticalSamplesPerRing25K=25000;

// final audio sampling frequencies
static const unsigned int    outputFreq44KHz=44100;
static const unsigned int    outputFreq48KHz=48000;
static const unsigned int    outputFreq96KHz=96000;

//////////////////////////////////////
// Types definition 
//////////////////////////////////////
// segmentation (or edge detection) modes
typedef enum
{
    vaSeuilLocal01,     //  = 0
    vaSeuilLocal02,     //  = 1
    vaSeuilLocal03,     //  = 2
    vaSeuilLocal04,     //  = 3
    vaBox20Pix,     //  = 4
    vaBox50Pix,     //  = 5
    vaBox50Percent,         //  = 6
    vaBox80Percent,         //  = 7
    vaGrooveModelLSQMiddleDeriv5, //    = 8
    vaGrooveModelLSQMiddleDeriv10,  //  = 9
    vaGrooveModelAdaptive02,//  = 10
    vaGrooveModelAdaptive04,//  = 11
    vaGrooveModelAdaptive01,//  = 12
    vaGrooveModelAdaptive03//   = 13
} vaSegmentationModes;

// type of edge, named relatively to the groove
typedef enum {topExternEdge, topInternEdge, bottomExternEdge, bottomInternEdge} vaTypeOfEdge;

// scale type enum
typedef enum {vaBlackNWhite=1,vaGrayScale=8} vaAcquisitionModes;
typedef enum
{
    vaScale4x = 4,
    vaScale5x = 5,
    vaScale10x = 10,
    vaScale20x = 20,
    vaScale50x = 50
} vaScaleFactors;

// rotation speed enum
typedef enum
{
    vaStopRotation = 0,
    va65K = 5,
    va130K = 3
} vaScanningSpeed;

// type of equalization
typedef enum {vaFlatAmplitude, vaFlatVelocity, vaRIAA, vaUserDefinedEq} vaTypeOfEqualization;

// program modes
typedef enum
{
    vaAcquireRing,              //0 Acquire a Ring
    vaAcquireDisc,              //1 Acquire entier disc
    vaProcessRingFromFile,      //2 Process a single ring
    vaProcessDiscFromFiles,     //3 Process several rings from files
    vaAudioRingFromFile,        //4 Audio Process one intermediate File 
    vaAudioDiscFromFile,        //5 Audio Process all intermediate Files 
    vaRunEntierDisc,            //6 acquire process put together audio entire disc
    vaCenterFilm,               //7 center the film on the scanner
    vaMeasureCentering,         //8 get the measure of the centering in a acquisition file
    vaCalibrateCamera,          //9 Calibration of the camera to avoid patternNoise
    
    //lionel added for BDRS
    bdrsAcquisition,            //10 BDRS whole record scanning
    bdrsGlobalView,             //11 BDRS global view creation
    bdrsTracesExtraction,       //12 BDRS groove pieces extraction
    bdrsChunkLinking,           //13 BDRS linkings
    vaNoMode=100
} vaProgramModes;

//MARIOTTI: added modes onRingCommonBestLine, onRingSpecificBestLine
typedef enum
{
	onLineZero,
	onLineNbOfLinesForTraceFinder,
	onRingBestLine
} vaTraceFinderCenteringModes;

// saveRings speed enum
typedef enum
{
    doNotSaveRingsWithEdges = 0,
    saveRingsWithEdgesWhenErrors = 1,
    alwaysSaveRingsWithEdges = 2
} vaSaveRingsWithEdgesType;

typedef float vaImageDataTyp;

class ParametersParser;

////////////////////////////////////////////////////////////
/// \brief Store all parameters from the application configuration
////////////////////////////////////////////////////////////
class Param
{
    public:

        char pcIniPath[vaPATHLENGTH]; // path and name for the .ini file
        char pcIniFile[vaPATHLENGTH+vaNAMELENGTH]; // path and name for the .ini file

        char pcExePath[vaPATHLENGTH];    //Path where VisualAudio is executed
        char pcProjectPath[vaPATHLENGTH];//ProjectPath String
        float fDiscRPM;                 // RPM: 33, 45 or 78
        bool bIsStereo;                 // TRUE = stereo / FALSE = mono
        bool bHasOneTracePerGroove; //Groove has either 1 or 2 traces on picture
        bool bAutomaticallyDetectNbOfTraces;//to automatically detect nb of traces per groove
        bool bUseOnlyTopEdges;      // Do not use the internal traces (for coarse grooves only)
        bool bUseOnlyBottomEdges;   // Do not use the external traces (for coarse grooves only)
        bool bDetermineWayOfReading;// does the program automatically detect the way of reading or is it forced in the ini file?
        bool bReadFromInside;       //Disc must be read from center to the border
        unsigned int uiRingNumber;  //Acquisition and Process Sequence
        long lRingOffset;           // offset of the current ring (in pixels)

        // Centering parameters
        int     iCenterIncrement;
        int     iCenterNbOfBlocks;
        int     iCenterNbOfSamplesByBlock;

        std::vector<vaProgramModes> programModes;   ///< Configured program modes (processing types)

        unsigned short  usPxlPerLine;   // Number of Pixels per line
        long            lLinesPerRing;  // Number of Lines captured per Ring
        vaScanningSpeed eRotationSpeed; // rotation speed of the scanner;
        long            lTheoreticalLinesPerRing;
        unsigned int    iLinesPerRingTolerance; // nb of lines tolerance(+/-) to validate
                        // the lLinesPerRing compared to the lTheoreticalLinesPerRing
        bool            bCameraCalibration;     // calibrate the camera output?
        bool            bAutomaticLight;        // set automatically the light level on the scanner?
        int             iBorderLimit;   // Tolerance of pixels on the edge of the image
        vaAcquisitionModes eAcqFormat;  // acquisitionModes: BlacknWhite or Grayscale Acquisition
        bool            bSaveImages;    // Save imageFiles after acquisition(.bmp)
        vaSaveRingsWithEdgesType    vaSaveRingsWithEdges;   //   save the images with the edges
        vaScaleFactors  eScaleFactor;   // Scale Factor of Optic (5x, 10x, 20x, 50x)
        float           fOpticalCorrectionFactor; // empirically defined, depends on the magnification optics
        bool            bFilmIsNegative;        // Film is either positiv or negativ
        float           fUmPerPixel;            // size of the sensor in um
        unsigned int uiDefaultPixelsForward;    // forward displacement when acquiring whole disk (in pixels)
        bool            bOffsetCorrection;

        // BDRS
        bool            discIsShrunk;
        int             iNbLinesForHistogram;
        int             iDecimationFactor;   //decimation factor for crack detection
        int             iDecimatedNbCol;
        int             iDecimatedNbLines;
        int             iCracksNbCol;
        int             iCracksNbLines;
        int             iNbOfChunks;
        int             iCurrentChunkNumber;
        int             iDecimatedRingLeftBorder;
        unsigned int    *uiRingLeftBorder;
        float           fBinaryImageThreshold;
        int             iMeanGroovePeriod;
        int             iDecimatedMeanGroovePeriod;
        int             iMaxShiftingBetweenChunks;

        // manual linking
        bool            bOverwriteShiftTable;
        int             iNbOfConsiderdSamples;
        double          iReliabilityLimit;
        int             iMaxNbLinksToDisplay;
        int             iVmarginForGUI;
        int             iHmarginForGUI;

        // image filtering
        unsigned short usMeanFilterLength;      //Length of Mean Filter applied
                                                //on each line. If =0 not active
        unsigned short usPartialMeanFilterLength;
        unsigned short usPartialMeanBeforeAfterFilterLength;
        bool            bCorrectCorruptedPixels; // use the corrupted pixel map to correct the bad pixels
        
        // image processing
        vaSegmentationModes eSegmentationMode;       //edge detection mode
        bool    bUseSecondPassBinarization; // param from the ini file
        float   fBorderTolerance2ndPass;    // nb of pixels tolerance for edge reconstruction in 2nd pass
        bool    bIsSecondPass;              // temp param to know whether we are currently in the 1st or 2nd pass
        int     iMinimumGrooveSpacing;  //  Minimum space between grooves: to separate traces when needed
        int     nbOfLinesForTraceFinder;// nb of lines for the trace finder initial segmentation
        vaTraceFinderCenteringModes	eTraceFinderCenteringMode; // trace finder centered on line 0 or on line "nbOfLinesForTraceFinder" or on "Automatically detected best line"
        int		nbOfInitLinesToBeComputed;	// the number of initialization lines to be computed and evaluated to choose the best one where start the ring image parsing
        float   fTraceMemoryRatio;  // ratio ([0, 1] of old data used for edge following
        float   fBorderTolerance;   // nb of pixels tolerance for edge reconstruction
        bool    bUseTraceWidthCorrection;// use the width of the trace to correct the trace following
        bool    bProcessAllRings;       // process all the rings or just from uiStartRingNo to uiStopRingNo
        unsigned int        uiStartRingNo;          // used only when bProcessAllRings==true
        unsigned int        uiStopRingNo;           // used only when bProcessAllRings==true

        // cut discs
        bool    bDiscMayBeCut;      // disc image may be cut
        bool    bDiscIsCut;         // disc image is cut (contains cut traces)
        bool    bErrorDiscShouldBeTreatedAsCut; //Disc image was defined as not cut but should be treated as cut
        int     iNbOfDenoiseIteration;  // nb of impuls detection iterations

        // corrupted map
        bool    bUseCorruptedPixelMap;          // use the corrupted map or not
        int     iCorruptedMapTangentialPixExtension;            // large defect cancelation area
        int     iCorruptedMapRadialPixExtension;        // large defect cancelation area
        int     iCorruptedMapCorruptedMapFilterSize;
        int     iMinPixNbForLargeDefect;
        int     iMaxLargeDefectTangential;
        float   fCorruptedMapSmallDefectFixPart;
        float   fCorruptedMapSmallDefectDynamicPart;
        float   fCorruptedMapLargeDefectFixPart;
        float   fCorruptedMapLargeDefectDynamicPart;

        // denoise
        float   fImpulsHighThreshold;   // high threshold for impuls correction
        float   fImpulsLowThreshold;    // low threshold for impuls correction
        int     iDerivativeDenoising;   // apply the derivative denois 0=not,... 5=large derivatives
        int     iLMSDenoising;          // apply the LMS denois, 0=not,... 5=large derivatives
        bool    bChannelsCopyCorrection;// use the copy of the other channels for correction
        int     iLargerOrder;           // for larger orer interpolation
        int     iLargerOrderGapSize;    // max size of gaps for these larger interpolations

        // cut traces
        int iCutLengthForSingleTraceCut;// cut length for single cut trace
        int iCutLengthWhenAllIsCut;     // cut length when several traces are cut
        int iMinCutTraceLength;     // minimal length for a cut trace to be kept (thrown otherwise)

        // Debug Parameter Structure
        bool bShowDebugInfo;            // display debug info on console and log file
        bool bShowErrorsInConsole;      // display errors on console
        bool bSaveDebugImageRings;      // save the calibrated ring
        bool bSaveIntermediateWavFile;  // save wav file for each ring
        bool bSaveWavFileForEachChannel;// save file for each edge: intern, extern...
        bool bTestMotionEstimator;

        // Audio Processing Parameter Structure
        unsigned int    uiLowPassFreq;          //Final Samplingfrequency in Hz
        unsigned int    uiAudioBitDepth;        // bit depth (8, 16 or 24)
        unsigned int    uiOutputFrequency;      // freq: 44, 48 or 96 KHz
        float           fAudioGain;             // audio gain
        vaTypeOfEqualization    eEqualize;      // Equalization of the sound output
        float           fLowBassTurnover,       // turnovers for equalization
                        fBassTurnover,
                        fTrebleTurnover;
        int             iAudioGaussFilterSize;  // size of the audio gauss filter for audio (0=no filter)
};

////////////////////////////////////////////////////////////
/// \brief Interface to access to program parameters (configuration)
////////////////////////////////////////////////////////////
class vaParam
{
    public:

        ////////////////////////////////////////////////////////////
        /// Constructor
        ////////////////////////////////////////////////////////////
        vaParam();

        void checkValidityIOfParams();   // to be called once the logFile is opened
        void setRingNumber(unsigned int seqNumber);
        void incrementSequenceNumber();
        void setAcqFormat(vaAcquisitionModes _eAcqFormat);

        //////////////////////////////////////
        // access functions
        //////////////////////////////////////
        const char* exePath();
        const char* projectPath();

        ////////////////////////////////////////////////////////////
        /// Get the current running mode
        ///
        /// \return the current running mode
        ////////////////////////////////////////////////////////////
        vaProgramModes getRunningMode();

        ////////////////////////////////////////////////////////////
        /// Set the next running mode
        ////////////////////////////////////////////////////////////
        void nextRunningMode();

        ////////////////////////////////////////////////////////////
        /// Return if there is still a program mode to perform
        ///
        /// \return true if there is a mode, false otherwise
        ////////////////////////////////////////////////////////////
        bool hasNextRunningMode();

        // Disc informations
        float getRPM()              // RPM: 33, 45 or 78
            {return globalParams.fDiscRPM;};
        bool determineWayOfReading()    // must the program automatically determine the way of reading
            {return globalParams.bDetermineWayOfReading;};
        bool readFromInnerToOuter()                 // way of reading
            {return globalParams.bReadFromInside;};
        void setReadFromCenterToBorder(bool _bReadFromInside)   // is set using the spiral information
            {globalParams.bReadFromInside = _bReadFromInside;};
        bool hasOneTracePerGroove()
            {return  globalParams.bHasOneTracePerGroove;};
        void setNbOfTraces(int traceNb)     // either 1 or 2
            {globalParams.bHasOneTracePerGroove=(traceNb!=2);};
        bool automaticallyDetectNbOfTraces()
            {return  globalParams.bAutomaticallyDetectNbOfTraces;};
        bool isStereo()
            {return globalParams.bIsStereo;};
        bool useOnlyTopEdges()
            {return globalParams.bUseOnlyTopEdges;};
        bool useOnlyBottomEdges()
            {return globalParams.bUseOnlyBottomEdges;};
        unsigned int getRingNumber()    // Acquisition and Process Sequence
            {return globalParams.uiRingNumber;};
        long getCurrentRingOffset()     // get the offset of the current ring (in pixels)
            {return globalParams.lRingOffset;};
        void incrementCurrentRingOffset(int newOffset); // Increment the current ring offset

        // BDRS parameters
        bool getDiscIsShrunk()
            {return globalParams.discIsShrunk;}
        int getNbLinesForHistogram()
            {return globalParams.iNbLinesForHistogram;}
        int getDecimationFactor()
            {return globalParams.iDecimationFactor;};
        int getDecimatedNbCol()
            {return globalParams.iDecimatedNbCol;};
        int getDecimatedNbLines()
            {return globalParams.iDecimatedNbLines;};
        int getCracksNbCol()
            {return globalParams.iCracksNbCol;};
        int getCracksNbLines()
            {return globalParams.iCracksNbLines;};
        void setCracksNbCol(int nb)
            {globalParams.iCracksNbCol = nb;};
        int getNbOfChunks()
            {return globalParams.iNbOfChunks;};
        void setNbOfChunks(int nb)
            {globalParams.iNbOfChunks = nb;};
        int getCurrentChunkNumber()
            {return globalParams.iCurrentChunkNumber;};
        void setCurrentChunkNumber(int nb)
            {globalParams.iCurrentChunkNumber = nb;};
        int getDecimatedRingLeftBorder()
            {return globalParams.iDecimatedRingLeftBorder;};
        void setDecimatedRingLeftBorder(int nb)
            {globalParams.iDecimatedRingLeftBorder = nb;};
        void setRingLeftBorders(int nb, vaForwardControl *prForwContTable);
        unsigned int getRingLeftBorder(int i)
            {return globalParams.uiRingLeftBorder[i];};
        float getBinaryImageThreshold()
            {return globalParams.fBinaryImageThreshold;};
        int   getDecimatedMeanGroovePeriod()
            {return globalParams.iDecimatedMeanGroovePeriod;};
        int   getMeanGroovePeriod()
            {return globalParams.iMeanGroovePeriod;};
        int   getMaxShiftingBetweenChunks()
            {return globalParams.iMaxShiftingBetweenChunks;};

        // Manual Linkings
        bool overwriteShiftTable()
            {return globalParams.bOverwriteShiftTable;};
        int getNbOfConsideredSamples()
            {return globalParams.iNbOfConsiderdSamples;};
        double getReliabilityLimit()
            {return globalParams.iReliabilityLimit;};
        int  getMaxNbLinksToDisplay()
            {return globalParams.iMaxNbLinksToDisplay;};
        int  getHorizontalMarginForGUI()
            {return globalParams.iHmarginForGUI;};
        int  getVerticalMarginForGUI()
            {return globalParams.iVmarginForGUI;};

        // Centering parameters
        int getCenterIncrement()
            {return globalParams.iCenterIncrement;};
        int getNbOfBlocksForCentering()
            {return globalParams.iCenterNbOfBlocks;};
        int getNbOfSamplesByBlockForCentering()
            {return globalParams.iCenterNbOfSamplesByBlock;};

        // Acquisition Parameters
        unsigned short getPxlPerLine()  // Number of Pixels in a line
            {return globalParams.usPxlPerLine;};
        vaScanningSpeed getRotationSpeed()
            {return globalParams.eRotationSpeed;};
        long getTheoreticalLinesPerRing()   // theoretical (given) number of lines/ring
            {return globalParams.lTheoreticalLinesPerRing;};
        void setTheoreticalLinesPerRing(long NbOfLinesPerRing)  // theoretical (given) number of lines/ring
            {globalParams.lTheoreticalLinesPerRing=NbOfLinesPerRing;};
        long getLinesPerRing()  // Number of Lines captured per Ring
            {return globalParams.lLinesPerRing;};
        void setLinesPerRing(long _linesPerRing)    // set Number of Lines captured per Ring
            {globalParams.lLinesPerRing=_linesPerRing;};    // for the capture process

        unsigned int getLinesPerRingTolerance() // to accept or reject the usPxlPerLine
            {return globalParams.iLinesPerRingTolerance;};

        unsigned long getMaxLinesPerRing()  // to accept or reject the usPxlPerLine value
            {return (unsigned long)(globalParams.lTheoreticalLinesPerRing+globalParams.iLinesPerRingTolerance);};
        unsigned long getMinLinesPerRing()  // to accept or reject the usPxlPerLine value
            {return (unsigned long)(globalParams.lTheoreticalLinesPerRing-globalParams.iLinesPerRingTolerance);};
        bool calibrateAtScanning()
            {return globalParams.bCameraCalibration;}
        bool setLightLevel()
            {return globalParams.bAutomaticLight;}
        int getImageBorderLimit()       // Tolerance of pixels on the edge of the image
            {return globalParams.iBorderLimit;};
        void setImageBorderLimit(int _value)    // Tolerance of pixels on the edge of the image
            {globalParams.iBorderLimit = _value;};

        vaAcquisitionModes getAcqFormat()   // acquisitionModes{BlackNWhite,GrayScale}
            {return globalParams.eAcqFormat;};  // BlacknWhite or Grayscale Acquisition
        void setSaveBinFile(bool _saveImages)
            {globalParams.bSaveImages=_saveImages;}
        bool saveBinFile()                  // Save imageFiles after acquisition(.bmp)
            {return globalParams.bSaveImages;};
        vaSaveRingsWithEdgesType saveRingsWithEdges()
            {return globalParams.vaSaveRingsWithEdges;};
        vaScaleFactors getScaleFactor()     // Scale Factor of Optic (5x, 10x, 20x, 50x)
            {return globalParams.eScaleFactor;};
        float getOpticalCorrectionFactor()  // correction factor depending on the magnification optics
            {return globalParams.fOpticalCorrectionFactor;};
        bool filmIsNegativ()
            {return globalParams.bFilmIsNegative;};
        float getUmPerPixel()
            {return globalParams.fUmPerPixel;};
        unsigned int getDefaultPixelsForward()
            {return globalParams.uiDefaultPixelsForward;};
        void setDefaultPixelsForward(int fwdShift)
            {globalParams.uiDefaultPixelsForward = fwdShift;};
        bool isOffsetCorrection()
            {return globalParams.bOffsetCorrection;};

        // image filtering
        unsigned short getPartialMeanFilterLength() //Length of paqtial Mean Filter applied
            {return globalParams.usPartialMeanFilterLength;};//on Lines if =0 not active
        unsigned short getPartialMeanBeforeAfterFilterLength() //Length of partial Mean Filter applied
            {return globalParams.usPartialMeanBeforeAfterFilterLength;};//on Lines if =0 not active
        unsigned short getMeanFilterLength() //Length of Mean Filter applied
            {return globalParams.usMeanFilterLength;};//on Lines if =0 not active
        int correctImageWithCorruptedPixMap()
            {return globalParams.bCorrectCorruptedPixels;};

        // image processing
        vaSegmentationModes getSegmentationMode()           // to get the segmentation mode (edge detection)
            {return globalParams.eSegmentationMode;};       // for the edge detection modes
        bool UseSecondPassBinarization()
            {return globalParams.bUseSecondPassBinarization;};
        float getDefaultBorderTolFor2ndPass()
            {return globalParams.fBorderTolerance2ndPass;};
        bool is2ndPass()
            {return globalParams.bIsSecondPass;}
        void set2ndPass(bool isSecondPass)
            {globalParams.bIsSecondPass=isSecondPass;}
        int getMinimumGrooveSpacing()
            {return globalParams.iMinimumGrooveSpacing;};
        int getNbOfLinesForTraceFinder()
            {return globalParams.nbOfLinesForTraceFinder;};
        int getTraceFinderCenteringMode()
            {return globalParams.eTraceFinderCenteringMode;};
        int getNbOfInitLinesToBeComputed()
            {return globalParams.nbOfInitLinesToBeComputed;};
        float getTraceMemRatio()
            {return globalParams.fTraceMemoryRatio;};
        void setTraceMemRatio(float _traceMemoryRatio)
            {globalParams.fTraceMemoryRatio=_traceMemoryRatio;};
        float getDefaultBorderTol();
        bool useTraceWidthCorrection()
            {return globalParams.bUseTraceWidthCorrection;};
        bool processAllRings()
            {return globalParams.bProcessAllRings;};
        unsigned int getStartRingNo()
            {return globalParams.uiStartRingNo;};
        unsigned int getStopRingNo()
            {return globalParams.uiStopRingNo;};
        bool isStartRing()
            {return globalParams.uiRingNumber==globalParams.uiStartRingNo;};

        // cut discs
        bool getDiscMayBeCut()      // defined in param.ini => pay more attention!
            {return globalParams.bDiscMayBeCut;};
        bool getDiscIsCut()         // defined from image analysis => save traces if it is cut
            {return globalParams.bDiscIsCut;};
        void setDiscIsCut(bool _isCut)
            {globalParams.bDiscIsCut=_isCut;};
        bool getErrorDiscShouldBeTreatedAsCut()
            {return globalParams.bErrorDiscShouldBeTreatedAsCut;};
        void setErrorDiscShouldBeTreatedAsCut(bool _value)
            {globalParams.bErrorDiscShouldBeTreatedAsCut=_value;};

        // cut traces
        int getCutLengthWhenAllIsCut()
            {return  globalParams.iCutLengthWhenAllIsCut;};

        int getCutLengthForSingleTraceCut()
            {return globalParams.iCutLengthForSingleTraceCut;};

        int getMinCutTraceLength()
            {return globalParams.iMinCutTraceLength;};

        // denoise
        int nbOfDenoiseIteration()
            {return globalParams.iNbOfDenoiseIteration;};
        float getImpulsHighThreshold()
            {return globalParams.fImpulsHighThreshold;};
        float getImpulsLowThreshold()
            {return globalParams.fImpulsLowThreshold;};
        int derivativeDenoising()
            {return globalParams.iDerivativeDenoising;};
        bool useChannelsCopyCorrection()
            {return globalParams.bChannelsCopyCorrection;};
        int largerOrderInterpolation()
            {return globalParams.iLargerOrder;};
        int largerOrderInterpolationGapSize()
            {return globalParams.iLargerOrderGapSize;};
        int LMSDenoising()
            {return globalParams.iLMSDenoising;};

        // corrupted map
        int getCorruptedMapTangentialPixExtension()         // large defect cancelation area
            {return globalParams.iCorruptedMapTangentialPixExtension;};
        int getCorruptedMapRadialPixExtension()     // large defect cancelation area
            {return globalParams.iCorruptedMapRadialPixExtension;};
        int getCorruptedMapFilterSize()
            {return globalParams.iCorruptedMapCorruptedMapFilterSize;};
        float getCorruptedMapSmallDefectFixPart()
            {return globalParams.fCorruptedMapSmallDefectFixPart;};
        float getCorruptedMapSmallDefectDynamicPart()
            {return globalParams.fCorruptedMapSmallDefectDynamicPart;};
        int getCorruptedMapMinPixNbForLargeDefect()
            {return globalParams.iMinPixNbForLargeDefect;};
        int getCorruptedMapMaxLargeDefectTangential()
            {return globalParams.iMaxLargeDefectTangential;};
        float getCorruptedMapLargeDefectFixPart()
            {return globalParams.fCorruptedMapLargeDefectFixPart;};
        float getCorruptedMapLargeDefectDynamicPart()
            {return globalParams.fCorruptedMapLargeDefectDynamicPart;};
        bool useCorruptedPixelMap()
            {return globalParams.bUseCorruptedPixelMap;};

        // Debug
        //save Images after Binarisation(.bmp)
        bool showDebugInfo()    // on console and log file
            {return globalParams.bShowDebugInfo;};
        bool showErrorsInConsole()
            {return globalParams.bShowErrorsInConsole;};
        bool saveDebugImageRings()
            {return globalParams.bSaveDebugImageRings;};
        bool saveIntermediateWavFile()
            {return globalParams.bSaveIntermediateWavFile;};
        bool saveWavFileForEachChannel()
            {return globalParams.bSaveWavFileForEachChannel;};
        bool testMotionEstimator()
            {return globalParams.bTestMotionEstimator;};
        
        // Audio Processing Parameter Structure
        unsigned int getLowPassFreq()
            {return globalParams.uiLowPassFreq;};//Final Samplingfrequency in Hz
        unsigned int getAudioBitDepth()
            {return globalParams.uiAudioBitDepth;};//Final AudioBitDepth bits
        unsigned int getOutputFrequency()
            {return globalParams.uiOutputFrequency;};//Final Audio smapling frequency

        float getAudioGain()            //Final Audio Gain in dB
            {return globalParams.fAudioGain;};

        vaTypeOfEqualization equalizeSoundOutput()
            {return globalParams.eEqualize;};
        float getLowBassTurnover()
            {return globalParams.fLowBassTurnover;};
        float getBassTurnover()
            {return globalParams.fBassTurnover;};
        float getTrebleTurnover()
            {return globalParams.fTrebleTurnover;};

        bool applyAudioGaussFilter()
            {return globalParams.iAudioGaussFilterSize>0;};
        int getAudioGaussFilterSize()
            {return globalParams.iAudioGaussFilterSize;};

        ////////////////////////////////////////////////////////////
        /// Get the parameters.
        /// To be able to populate them from ParameterParser
        ///
        /// \return the corresponding parameters
        ////////////////////////////////////////////////////////////
        Param& getGlobalParams()
        {
            return globalParams;
        }

    private:

        void checkRPM();
        void setTheDefaultValues();
    
        unsigned int crtProgModIndex;   ///< Index of the current running program mode
        static Param globalParams;
};

// TODO: get rid of this ugly global var...
extern vaParam vaParameters;

#endif
