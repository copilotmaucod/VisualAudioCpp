#include "ParametersParser.h"

#include <float.h>
#include <string.h>
#include <fstream>

#include <boost/tokenizer.hpp>
#include <boost/lexical_cast.hpp>

namespace po = boost::program_options;

const std::string ParametersParser::LIST_SEPARATOR(",");

//----------------------------------------------------------
std::istream& operator >>(std::istream& stream, vaProgramModes& mode)
{
    unsigned int iVal;
    stream >> iVal;

    if(iVal > 13)
        throw po::validation_error(po::validation_error::invalid_option_value);

    mode = static_cast<vaProgramModes>(iVal);

    return stream;
}

//----------------------------------------------------------
void validate(boost::any& v, const std::vector<std::string>& values, std::vector<vaProgramModes>*, int)
{
    // Make sure no previous assignment to the option was made
    po::validators::check_first_occurrence(v);
    const std::string& value = po::validators::get_single_string(values);

    boost::char_separator<char> separator(ParametersParser::LIST_SEPARATOR.c_str());
    boost::tokenizer<boost::char_separator<char> > tokens(value, separator);
    std::vector<vaProgramModes> intValues;

    typedef boost::tokenizer<boost::char_separator<char> >::const_iterator it;

    for(it t = tokens.begin(); t != tokens.end(); ++t)
       intValues.push_back(boost::lexical_cast<vaProgramModes>(*t));

    v = intValues;
}

//----------------------------------------------------------
ParametersParser::ParametersParser() :
generalOpt("General options"),
debugOpt("Debug options"),
cmdLineOpt("Allowed options"),
fileOpt("Configuration file options")
{
    createOptions();
}

//----------------------------------------------------------
void ParametersParser::parse(int argc, const char* const argv[], Param& params)
{
    po::store(po::command_line_parser(argc, argv).options(generalOpt).positional(posPath).run(), varMap);

    // If help option, print the usage
    if(varMap.count("help"))
    {
        std::cout << "Usage: VisualAudio [options]" << std::endl;
        std::cout << cmdLineOpt << std::endl;

        exit(0);
    }

    po::notify(varMap);

    // Parse all options in config file
    std::string filename = varMap["config"].as<std::string>();
    std::ifstream configFile(filename.c_str());
    if(!configFile)
    {
        throw po::error("cannot open config file '" + filename + "'");
    }
    else
    {
        po::store(po::parse_config_file(configFile, allOpt), varMap);
        po::notify(varMap);
    }

    // Equivalent of old vaParams.setPaths() method
    // TODO: improve this old code (portable way to find exe current path, use of std::string, etc.)
    strcpy(params.pcIniPath, varMap["path"].as<std::string>().c_str());
    strcpy(params.pcIniFile, varMap["path"].as<std::string>().c_str());
    strcat(params.pcIniFile, vaINITFILENAME);
    char* index = strrchr(argv[0], '\\');
    if (index != NULL)
        strncpy(params.pcExePath, argv[0], (int)index-(int)argv[0]+1);
    else
        strcpy(params.pcExePath, argv[0]);

    // Get project path
    strcpy(params.pcProjectPath, varMap["path"].as<std::string>().c_str());

    // Default initialisation
    params.lRingOffset = 0;
    params.bDiscIsCut = false;
    params.bErrorDiscShouldBeTreatedAsCut = false;
    params.bReadFromInside = false;  //lionel: was =0
    params.bIsSecondPass = false;

    // Processing types (set the member variable)
    params.programModes = varMap["proctype"].as<std::vector<vaProgramModes> >();

    // Disc Properties
    params.fDiscRPM = varMap["disc.rpm"].as<int>();
    int reading = varMap["disc.reading"].as<int>();
    params.bDetermineWayOfReading = (reading == 0);
    params.bReadFromInside = (reading == 2);
    params.bIsStereo = varMap["disc.stereo"].as<int>();
    int traces = varMap["disc.tracesPerGroup"].as<int>();
    params.bHasOneTracePerGroove = (traces != 2);  // 1 trace is the default
    params.bAutomaticallyDetectNbOfTraces = (traces == 0);
    int edges = varMap["disc.edgesToUse"].as<int>();
    params.bUseOnlyTopEdges = (edges == 1);
    params.bUseOnlyBottomEdges = (edges == 2);

    // Centering param
    params.iCenterIncrement = varMap["center.increment"].as<int>();
    params.iCenterNbOfBlocks = varMap["center.nbBlocks"].as<int>();
    params.iCenterNbOfSamplesByBlock = varMap["center.nbSamples"].as<int>();    //should be smaller or equal to lTheoreticalLinesPerRing/iCenterNbOfBlocks

    // Acquisition param
    int samplingRate = varMap["acquisition.samplingRate"].as<int>();
    switch(samplingRate)
    {
        case 1:
            params.eRotationSpeed = va130K;
            params.lTheoreticalLinesPerRing = theoreticalSamplesPerRing130K;
            break;
        case 2:
            // 50K is still used to read old files
            // no more acquisition are performed at this speed, only offline (using files)
            params.eRotationSpeed = vaStopRotation;
            params.lTheoreticalLinesPerRing = theoreticalSamplesPerRing50K;
            break;
        default:
            params.eRotationSpeed = va65K;
            params.lTheoreticalLinesPerRing = theoreticalSamplesPerRing65K;
            break;
    }

    params.lLinesPerRing = params.lTheoreticalLinesPerRing; // could be set to unvalid value at start
    params.iLinesPerRingTolerance = varMap["acquisition.linesPerRingTol"].as<int>();
    params.bCameraCalibration = varMap["acquisition.cameraCalib"].as<int>();

    if(params.programModes[0] == bdrsAcquisition)
        params.bCameraCalibration = true;

    params.bAutomaticLight = varMap["acquisition.autoLight"].as<int>();
    params.usPxlPerLine = varMap["acquisition.lineLength"].as<int>();
    params.eAcqFormat = static_cast<vaAcquisitionModes>(varMap["acquisition.imageType"].as<int>());
    params.eScaleFactor = static_cast<vaScaleFactors>(varMap["acquisition.scaleFact"].as<int>());

    if(params.eScaleFactor == vaScale4x)
        params.fOpticalCorrectionFactor = 2.3f / 3.f;    //lionel. pas clair et certainement faux. a revoir
    else
        params.fOpticalCorrectionFactor = 0.93f;

    params.bFilmIsNegative = varMap["acquisition.isNegative"].as<int>();
    params.fUmPerPixel = varMap["acquisition.umPerPixel"].as<int>();
    params.uiDefaultPixelsForward = varMap["acquisition.defPxForward"].as<int>();
    params.bOffsetCorrection = varMap["acquisition.offsetCorr"].as<int>();

    // BDRS param
    params.iNbLinesForHistogram = varMap["bdrs.nbLinesHisto"].as<int>();
    params.iDecimationFactor = varMap["bdrs.decimationFactor"].as<int>();
    params.iDecimatedNbCol = params.usPxlPerLine / params.iDecimationFactor;
    params.iDecimatedNbLines = params.lLinesPerRing / params.iDecimationFactor;
    params.iCracksNbLines = params.iDecimatedNbLines;
    int groovePeriod = varMap["bdrs.meanGroovePeriod"].as<int>();
    params.iMeanGroovePeriod = groovePeriod;
    params.iDecimatedMeanGroovePeriod = groovePeriod / params.iDecimationFactor;
    params.fBinaryImageThreshold = varMap["bdrs.binImageThreshold"].as<float>();
    params.iMaxShiftingBetweenChunks = varMap["bdrs.maxShifting"].as<int>();

    // Manual linking param
    params.bOverwriteShiftTable = varMap["manualLinking.overwriteShiftTable"].as<int>();
    double defaultRelThreshold =  varMap["manualLinking.defReliabilityThreshold"].as<float>();
    int reliability = varMap["manualLinking.reliabilityLimit"].as<int>();
    switch(reliability)
    {
        case 0:
            params.iReliabilityLimit = DBL_MAX;
            break;
        case 2:
            params.iReliabilityLimit = -DBL_MAX;
            break;
        default:
        case 1:
            params.iReliabilityLimit = defaultRelThreshold;
            break;
    }

    params.iNbOfConsiderdSamples = varMap["manualLinking.nbOfSamplesUsedForStdDev"].as<int>();

    params.iMaxNbLinksToDisplay = varMap["manualLinking.maxLinksGui"].as<int>();
    params.iHmarginForGUI = varMap["manualLinking.horMarginGui"].as<int>();
    params.iVmarginForGUI = varMap["manualLinking.vertMarginGui"].as<int>();

    // Filtering  param
    params.usPartialMeanFilterLength = varMap["filtering.partMeanSize"].as<unsigned short>();
    params.usPartialMeanBeforeAfterFilterLength = varMap["filtering.partMeanBeforeAfterSize"].as<unsigned short>();
    params.usMeanFilterLength = varMap["filtering.timeMeanFilter"].as<unsigned short>();
    params.bCorrectCorruptedPixels = varMap["filtering.correctCorruptedPixels"].as<int>();

    // Image Processing param
    params.eSegmentationMode = static_cast<vaSegmentationModes>(varMap["imgProcessing.imgBin"].as<int>());
    params.bUseSecondPassBinarization = varMap["imgProcessing.secPassBin"].as<int>();
    params.fBorderTolerance2ndPass = varMap["imgProcessing.secPassBorderTol"].as<int>();
    params.fBorderTolerance2ndPass = params.eScaleFactor * params.fBorderTolerance2ndPass / params.fUmPerPixel;
    params.iMinimumGrooveSpacing = varMap["imgProcessing.minGrooveSpacing"].as<int>();
    params.nbOfLinesForTraceFinder = varMap["imgProcessing.nbLines"].as<int>();
    params.eTraceFinderCenteringMode = static_cast<vaTraceFinderCenteringModes>(varMap["imgProcessing.centeringMode"].as<int>());
    params.nbOfInitLinesToBeComputed = varMap["imgProcessing.nbInitLines"].as<int>();
    params.fTraceMemoryRatio = varMap["imgProcessing.memRatio"].as<int>() / 100.f;

    if(params.fTraceMemoryRatio > 0.99)
        params.fTraceMemoryRatio = 0.9f;
    else if(params.fTraceMemoryRatio <= 0)
        params.fTraceMemoryRatio = 0.1f;

    params.fBorderTolerance = varMap["imgProcessing.borderTol"].as<int>();
    params.fBorderTolerance = params.eScaleFactor * params.fBorderTolerance / params.fUmPerPixel;
    params.bUseTraceWidthCorrection = varMap["imgProcessing.traceWidthCorr"].as<int>();
    params.bProcessAllRings = varMap["imgProcessing.allRings"].as<int>();
    params.uiStartRingNo = varMap["imgProcessing.startRing"].as<int>();
    params.uiStopRingNo = varMap["imgProcessing.stopRing"].as<int>();

    // Corrupted map
    params.bUseCorruptedPixelMap = varMap["corruptedPxMap.use"].as<int>();
    params.iCorruptedMapCorruptedMapFilterSize = varMap["corruptedPxMap.filterSize"].as<int>();
    params.fCorruptedMapSmallDefectFixPart = varMap["corruptedPxMap.smallFixPart"].as<float>();
    params.fCorruptedMapSmallDefectDynamicPart = varMap["corruptedPxMap.smallDynPart"].as<float>();
    params.fCorruptedMapLargeDefectFixPart = varMap["corruptedPxMap.largeFixPart"].as<float>();
    params.fCorruptedMapLargeDefectDynamicPart = varMap["corruptedPxMap.largeDynPart"].as<float>();
    params.iMinPixNbForLargeDefect = varMap["corruptedPxMap.minLargeWidth"].as<int>();
    params.iMaxLargeDefectTangential = varMap["corruptedPxMap.maxLargeTangential"].as<int>();
    params.iCorruptedMapTangentialPixExtension = varMap["corruptedPxMap.tangentialExt"].as<int>();
    params.iCorruptedMapRadialPixExtension = varMap["corruptedPxMap.radialExt"].as<int>();

    // Cut Disks
    params.bDiscMayBeCut = varMap["cutDiscs.imgMayBeCut"].as<int>();
    params.iCutLengthForSingleTraceCut = varMap["cutDiscs.minCutLenSingle"].as<int>();
    params.iCutLengthWhenAllIsCut = varMap["cutDiscs.minCutLenAll"].as<int>();
    params.iMinCutTraceLength = varMap["cutDiscs.minCutTraceLen"].as<int>();

    // Denoise param
    params.iLMSDenoising = varMap["denoise.lmsDenoise"].as<int>();
    params.iNbOfDenoiseIteration = varMap["denoise.denoiseItr"].as<int>();
    params.fImpulsHighThreshold = varMap["denoise.highThreshold"].as<float>();
    params.fImpulsLowThreshold = varMap["denoise.lowThreshold"].as<float>();
    params.iDerivativeDenoising = varMap["denoise.derivDenoise"].as<int>();
    params.bChannelsCopyCorrection = varMap["denoise.chanelsCopyCorr"].as<int>();
    params.iLargerOrder = varMap["denoise.largOrderInterp"].as<int>();
    params.iLargerOrderGapSize = varMap["denoise.largOrderGapInterp"].as<int>();

    // Debug param
    params.bShowDebugInfo = varMap["printdebug"].as<int>();
    params.bShowErrorsInConsole = varMap["printerror"].as<int>();
    params.bSaveDebugImageRings = varMap["dringimg"].as<int>();
    params.bSaveImages = varMap["rings"].as<int>();
    params.vaSaveRingsWithEdges = static_cast<vaSaveRingsWithEdgesType>(varMap["ringedges"].as<int>());
    params.bSaveIntermediateWavFile = varMap["interwave"].as<int>();
    params.bSaveWavFileForEachChannel = varMap["channelwave"].as<int>();

    // Audio Processing vaParam
    params.uiLowPassFreq = varMap["audio.lowFilter"].as<int>();
    params.uiAudioBitDepth = varMap["audio.bitDepth"].as<int>();
    params.uiOutputFrequency = varMap["audio.outFreq"].as<int>();
    params.fAudioGain = varMap["audio.gainDb"].as<float>();
    params.iAudioGaussFilterSize = varMap["audio.gaussFilterSize"].as<int>();

    if(params.iAudioGaussFilterSize % 2 > 0)
        params.iAudioGaussFilterSize++;

    params.eEqualize = static_cast<vaTypeOfEqualization>(varMap["audio.equalization"].as<int>());
    params.fLowBassTurnover = varMap["audio.lowBassTurnover"].as<float>();
    params.fBassTurnover = varMap["audio.bassTurnover"].as<float>();
    params.fTrebleTurnover = varMap["audio.trebleTurnover"].as<float>();

    if(params.eEqualize == vaRIAA)
    {
        params.fLowBassTurnover = fRIAALowBassTurnover;
        params.fBassTurnover = fRIAABassTurnover;
        params.fTrebleTurnover = fRIAATrebleTurnover;
    }

    // lionel added for BDRS
    if(params.programModes[0] >= bdrsAcquisition)
        params.discIsShrunk = true;
    else
        params.discIsShrunk = false;
}

//----------------------------------------------------------
void ParametersParser::createOptions()
{
    // Create general options
    generalOpt.add_options()
        ("help,h", "print this help message")
        ("path,p", po::value<std::string>()->default_value("./"), "project path")
        ("config,c", po::value<std::string>()->default_value("config.ini"), "config file")
        ("proctype,t", po::value<std::vector<vaProgramModes> >(), "processing type")
        ;

    // Add the path as a position option (retro-compatibility)
    posPath.add("path", 1);

    // Create debug options
    debugOpt.add_options()
        ("printdebug", po::value<int>()->required(), "show debug info log")
        ("printerror", po::value<int>()->required(), "show errors on console")
        ("dringimg", po::value<int>()->required(), "save debug image rings")
        ("rings", po::value<int>()->required(), "save rings")
        ("ringedges", po::value<int>()->required(), "save rings with edges")
        ("interwave", po::value<int>()->required(), "save intermediate wav file")
        ("channelwave", po::value<int>()->required(), "save wav file for each channel")
        ;

    // Create config file options
    fileOpt.add_options()

        // Disc section
        ("disc.rpm", po::value<int>()->required(), "disc rotation per min.")
        ("disc.reading", po::value<int>()->required(), "way of reading")
        ("disc.stereo", po::value<int>()->required(), "stereo recording")
        ("disc.tracesPerGroup", po::value<int>()->required(), "number of traces per groove")
        ("disc.edgesToUse", po::value<int>()->required(), "specifies which edges to use")

        // Center section
        ("center.increment", po::value<int>()->required(), "center increment")
        ("center.nbBlocks", po::value<int>()->required(), "number of blocks")
        ("center.nbSamples", po::value<int>()->required(), "number of samples per block")

        // Acquisition section
        ("acquisition.samplingRate", po::value<int>()->required(), "acquisition sampling rate")
        ("acquisition.linesPerRingTol", po::value<int>()->required(), "lines per ring tolerance")
        ("acquisition.cameraCalib", po::value<int>()->required(), "camera calibration")
        ("acquisition.autoLight", po::value<int>()->required(), "automatic light")
        ("acquisition.lineLength", po::value<int>()->required(), "acquisition line length")
        ("acquisition.imageType", po::value<int>()->required(), "acquisition image type bit")
        ("acquisition.scaleFact", po::value<int>()->required(), "acquisition scale factor")
        ("acquisition.isNegative", po::value<int>()->required(), "film is a negative")
        ("acquisition.umPerPixel", po::value<int>()->required(), "um per pixel")
        ("acquisition.defPxForward", po::value<int>()->required(), "default pixels forward")
        ("acquisition.offsetCorr", po::value<int>()->required(), "offset correction")

        // BDRS section
        ("bdrs.nbLinesHisto", po::value<int>()->required(), "number of lines for histogram")
        ("bdrs.decimationFactor", po::value<int>()->required(), "decimation factor")
        ("bdrs.meanGroovePeriod", po::value<int>()->required(), "mean groove period")
        ("bdrs.binImageThreshold", po::value<float>()->required(), "binary image threshold")
        ("bdrs.maxShifting", po::value<int>()->required(), "max shifting between chunks")

        // Manual linking section
        ("manualLinking.overwriteShiftTable", po::value<int>()->required(), "overwrite shift table without asking")
        ("manualLinking.defReliabilityThreshold", po::value<float>()->required(), "reliability threshold for manual links")
        ("manualLinking.reliabilityLimit", po::value<int>()->required(), "reliability limit mode for manual links (0=allManual, 1=suppliedThreshold, 2=allAutomatic")
        ("manualLinking.nbOfSamplesUsedForStdDev", po::value<int>()->required(), "nb of samples considered in std deviation computation")
        ("manualLinking.maxLinksGui", po::value<int>()->required(), "max number of links to display in GUI")
        ("manualLinking.horMarginGui", po::value<int>()->required(), "horizontal margin to display in GUI")
        ("manualLinking.vertMarginGui", po::value<int>()->required(), "vertical margin to display in GUI")

        // Filtering section
        ("filtering.partMeanSize", po::value<unsigned short>()->required(), "partial mean filter size")
        ("filtering.partMeanBeforeAfterSize", po::value<unsigned short>()->required(), "partial mean before after filter size")
        ("filtering.timeMeanFilter", po::value<unsigned short>()->required(), "time mean filter")
        ("filtering.correctCorruptedPixels", po::value<int>()->required(), "correct corrupted pixels")


        // Image processing section
        ("imgProcessing.imgBin", po::value<int>()->required(), "image binarization")
        ("imgProcessing.secPassBin", po::value<int>()->required(), "second pass binarization")
        ("imgProcessing.secPassBorderTol", po::value<int>()->required(), "second pass trace construction border tolerance")
        ("imgProcessing.minGrooveSpacing", po::value<int>()->required(), "minimum groove spacing")
        ("imgProcessing.nbLines", po::value<int>()->required(), "number of lines for trace finder")
        ("imgProcessing.centeringMode", po::value<int>()->required(), "trace finder centering mode")
        ("imgProcessing.nbInitLines", po::value<int>()->required(), "number of init lines to be computed")
        ("imgProcessing.memRatio", po::value<int>()->required(), "trace construction memory ratio")
        ("imgProcessing.borderTol", po::value<int>()->required(), "first pass trace construction border tolerance")
        ("imgProcessing.traceWidthCorr", po::value<int>()->required(), "trace width correction")
        ("imgProcessing.allRings", po::value<int>()->required(), "process all rings")
        ("imgProcessing.startRing", po::value<int>()->required(), "start ring no")
        ("imgProcessing.stopRing", po::value<int>()->required(), "stop ring no")

        // Corrupted pixel map section
        ("corruptedPxMap.use", po::value<int>()->required(), "use corrupted pixel map")
        ("corruptedPxMap.filterSize", po::value<int>()->required(), "corrupted map filter size")
        ("corruptedPxMap.smallFixPart", po::value<float>()->required(), "small defect fix part")
        ("corruptedPxMap.smallDynPart", po::value<float>()->required(), "small defect dynamic part")
        ("corruptedPxMap.largeFixPart", po::value<float>()->required(), "large defect fix part")
        ("corruptedPxMap.largeDynPart", po::value<float>()->required(), "large defect dynamic part")
        ("corruptedPxMap.minLargeWidth", po::value<int>()->required(), "min width pix number for large defect")
        ("corruptedPxMap.maxLargeTangential", po::value<int>()->required(), "max large defect pix tangential")
        ("corruptedPxMap.tangentialExt", po::value<int>()->required(), "tangential extension")
        ("corruptedPxMap.radialExt", po::value<int>()->required(), "radial extension")

        // Cut discs section
        ("cutDiscs.imgMayBeCut", po::value<int>()->required(), "disc image may be cut")
        ("cutDiscs.minCutLenSingle", po::value<int>()->required(), "min cut length for single trace cut")
        ("cutDiscs.minCutLenAll", po::value<int>()->required(), "min cut length when all is cut")
        ("cutDiscs.minCutTraceLen", po::value<int>()->required(), "min cut trace length")

        // Denoise section
        ("denoise.lmsDenoise", po::value<int>()->required(), "LMS denoising")
        ("denoise.denoiseItr", po::value<int>()->required(), "denoise iterations")
        ("denoise.highThreshold", po::value<float>()->required(), "impulse high threshold")
        ("denoise.lowThreshold", po::value<float>()->required(), "impulse low threshold")
        ("denoise.derivDenoise", po::value<int>()->required(), "derivative denoising")
        ("denoise.chanelsCopyCorr", po::value<int>()->required(), "channels copy correction")
        ("denoise.largOrderInterp", po::value<int>()->required(), "larger order interpolation")
        ("denoise.largOrderGapInterp", po::value<int>()->required(), "larger order gap size interpolation")

        // Audio section
        ("audio.lowFilter", po::value<int>()->required(), "low pass filter")
        ("audio.bitDepth", po::value<int>()->required(), "audio bit depth")
        ("audio.outFreq", po::value<int>()->required(), "output frequency")
        ("audio.gainDb", po::value<float>()->required(), "audio gain dB")
        ("audio.gaussFilterSize", po::value<int>()->required(), "audio gauss filter size")
        ("audio.equalization", po::value<int>()->required(), "audio equalization")
        ("audio.lowBassTurnover", po::value<float>()->required(), "low bass turnover")
        ("audio.bassTurnover", po::value<float>()->required(), "bass turnover")
        ("audio.trebleTurnover", po::value<float>()->required(), "treble turnover")
        ;

        // Options displayed on command line (in usage)
        cmdLineOpt.add(generalOpt).add(debugOpt);

        // All options together
        allOpt.add(cmdLineOpt).add(fileOpt);
}
