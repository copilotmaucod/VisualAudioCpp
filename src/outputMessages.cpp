/*********************************************************************
* Visual Audio Project
* Author: Sylvain Stotzer
* Ecole d'Ingenieurs Fribourg 2006
* Function: output messages for errors and warnings
**********************************************************************/

#include "outputMessages.h"
#include "logFile.h"
#include "va_last_h.h"  //BAPST
#include <stdio.h>


static unsigned int MAXMESSAGE=500;
outputMessageClass  outputMessage;

outputMessageClass::outputMessageClass()
{
	init();	// loads the predefined messages
}
outputMessageClass::~outputMessageClass(void ) // BAPST avoid memory leak
{
	delete[] outputMsgArray; 
}

/*********************************************************************
* Access methods
**********************************************************************/
outputLevelType	outputMessageClass::getLevel(IDType currentID)
{
	unsigned int i=0;
	while (i<maxMsgID && outputMsgArray[i].msgID!=currentID)
		i++;
	if(i==maxMsgID)
	{
		vaLog.PrintMsgWithID(Error_UndefinedErrorMessageID_109, currentID);
		return vaError;
	}
	else
		return outputMsgArray[i].msgLevel;
}

string	outputMessageClass::getMessage(IDType currentID)
{
	unsigned int i=0;
	while (i<maxMsgID && outputMsgArray[i].msgID!=currentID)
		i++;
	if(i==maxMsgID)
	{	
		vaLog.PrintMsgWithID(Error_UndefinedErrorMessageID_109, currentID);
		return "\n";
	}
	else
		return outputMsgArray[i].msgString;
}

bool outputMessageClass::showMessageOnConsole(IDType currentID)
{
	unsigned int i=0;
	while (i<maxMsgID && outputMsgArray[i].msgID!=currentID)
		i++;
	if(i==maxMsgID)
	{	
		return false;
	}
	else
		return outputMsgArray[i].bShowOnConsole;
}


/*********************************************************************
* initMessage init the predefined messages
* message are not shown on console by default
**********************************************************************/
void outputMessageClass::initMessage(IDType msgID, outputLevelType level, string msg)
{
	outputMessageClass::initMessage(msgID, level, false,  msg);
}

void outputMessageClass::initMessage(IDType msgID, outputLevelType level, bool showOnConsole, string msg)
{
	outputMsgArray[maxMsgID].msgID=msgID;
	outputMsgArray[maxMsgID].msgLevel=level;
	outputMsgArray[maxMsgID].msgString=msg;
	outputMsgArray[maxMsgID].msgString.append("\n\0");
	outputMsgArray[maxMsgID].bShowOnConsole=showOnConsole;
	maxMsgID++;
	if(maxMsgID> MAXMESSAGE)
		{printf("ERROR!"); fflush(stdout);}
}

/******************************************
* init: loads the predefined messages
******************************************/
void outputMessageClass::init()
{
	maxMsgID=0;
	outputMsgArray = new outputMsgType[MAXMESSAGE];

	// Warnings
	initMessage(Warning_BadAcquisitionFramesID_1, vaWarning, "Bad acquisition: %i frames grabbed");
	initMessage(Warning_BadLastFrame_2, vaWarning, "Last frame could not be completed and downloaded.");
	initMessage(Warning_BadAcquisitionLinesID_3, vaWarning, "Bad acquisition: %i lines grabbed instead of (around) %i +/- %i");
	initMessage(Warning_CameraNoReadyID_4, vaWarning, "Camera not Ready Timeouted");
	initMessage(Warning_NoValidTraceID_5, vaWarning, "No valid Traces found, end of acquisition");
	initMessage(Warning_RingIsCutID_6, vaWarning, "Ring is cut. %i traces saved");
	initMessage(Warning_NoTraceFoundID_7, vaWarning, "No Trace Found");
	initMessage(Warning_LinesWithoutGrooveID_8, vaWarning, "Nbr of lines without any groove detected: %i");
	initMessage(Warning_OddNumberOfTracesID_9, vaWarning, "Odd number of traces: %i. Some trace is missing...");
	initMessage(Warning_NotEnoughTraceInfoID_10, vaWarning, "Not enough trace information to define 78 rpm traces linkage");
	initMessage(Warning_AbnormalGrooveBottomWidthID_11, vaWarning, "Abnormal groove bottom width %f, at line %i between traces %i  (%f, %f) and %i (%f, %f).");
	initMessage(Warning_BadFirstLineID_12, vaWarning, "Correcting 1st line with mean of surrounding lines");
	initMessage(Warning_FirstLinesTooDarkID_13, vaWarning, "First lines are too dark");
	initMessage(Warning_BadLSQSlopesID_14, vaWarning, "Number of bad LSQ slopes: %d");
	initMessage(Warning_StatToolNotEnoughValidLinesID_15, vaWarning, "Not enough valid values to initialise StatTool!");
	initMessage(Warning_BadNbOfLinesInIniFile_16, vaWarning, "AcquisitionSamplingRate parameter (%i) do not match the value in bin file (%i). Correcting to: %i");
	initMessage(Warning_TooLargeTraceWidthID_17, vaWarning, "Trace %i is too large at pos %i. Current width: %f, mean width: %f");
	initMessage(Warning_HighLevelOfCorruptedPixelsID_18, vaWarning, "High level of corrupted pixels detected: %i pixels (%f %).\n   Please turn off the corrupted pixel map or change its parameters\n");
	initMessage(Warning_BadCalibrationFactorID_19, vaWarning, "%i bad calibration factors: please check the illumination and clean the CCD sensors. If it happends again, check if the sensors are no deficient.\n");
	initMessage(Warning_MinimumGrooveSpacingAndGrooveWidthID_20, vaWarning, true, "Init parameters: it is not adviced to use the MinimumGrooveSpacing with the TraceWidthCorrection\n");
	initMessage(Warning_BadRingNoInIniFileID_21, vaWarning, true, "Init parameters: startRingNo>stopRingNo => process all the rings\n");
	initMessage(Warning_TooManyWrongPixelsID_22, vaWarning, true, "Too many wrong pixels during trace extraction (%s%)\n       Check the image quality and the parameters\n");
	initMessage(Warning_TooManyInterpolatedPixelsID_23, vaWarning, true, "Too many interpolated pixels in acquisition (%s%)\n       Check the image quality and the parameters\n");

	// General messages
	initMessage(Error_UndefinedMessageID_100, vaError, "Undefined error message");
	initMessage(Error_MemoryAllocationID_101, vaFatalError, "Not enough memory to allocate %s");
	initMessage(Error_OpeningFileID_102, vaError, "Error While opening file: %s");
 	initMessage(Error_ClosingFileID_103, vaError, "Error While closing file: %s");
	initMessage(Error_CreatingFileID_104, vaError, "ERROR while creating file: %s");
 	initMessage(Error_WritingFileID_105, vaError, "ERROR while writing file: %s");
 	initMessage(Error_ReadingFileID_106, vaError, "ERROR while reading file: %s");
	initMessage(Error_UnknownExceptionID_107, vaError, "ERROR while writing file: %s");
	initMessage(Error_EmptyStatToolID_108, vaFatalError, "Not enough valid values: StatTool is empty");
	initMessage(Error_UndefinedErrorMessageID_109, vaError, "Undefined error message ID in VisualAudioCode: %i");

	// vaParameters, processing, initialisation
	initMessage(Error_InitParameterMeanID_111, vaError, true, "Init parameter correction: CorrectCorruptedPixels cannot be performed with the CorruptedPixelMap. Use only the mean.");
//	initMessage(Error_InitParameterRadialMedianID_112, vaError, true, "Init parameter correction: usRadialMedianFilterLength cannot be performed with the CorruptedPixelMap");
//	initMessage(Error_InitParameterSquareMedianID_113, vaError, true, "Init parameter correction: usSquareMedianFilterLength cannot be performed with the CorruptedPixelMap");
	initMessage(Error_InitParameterMeanFilterID_114, vaError, true, "Init parameter correction: usMeanFilterLength cannot be performed with the CorruptedPixelMap");
	initMessage(Error_InitParameterPartialmeanID_115, vaError, true, "Init parameter correction: usPartialMeanFilterLength cannot be performed with the CorruptedPixelMap");
	initMessage(Error_InitParameterPartialMeanBeforeAfterID_116, vaError, true, "Init parameter correction: usPartialMeanBeforeAfterFilterLength cannot be performed with the CorruptedPixelMap");
//	initMessage(Error_InitParameterSaveCalibrateRingID_117, vaError, "Init parameter correction: SaveCalibrateRingImage cannot be performed when the camera calibration is set to false");
	initMessage(Error_InitParameterOutputFreqID_118, vaError, true, "Init parameter correction: Output frequency corrected from %iHz to 44100Hz");
	initMessage(Error_InitParameterBadTurnoversID_119, vaError, true, "Init parameter correction: Equalization turnovers badly set. No equalization applied on output.");
	initMessage(Error_CenteringID_120, vaError, "Center performed with errors" );
	initMessage(Error_BadProcessModeID_121, vaFatalError, true, "Bad values in ini file. Process mode: %i");
	initMessage(Error_ReachEndOfRadialDisplacementID_122, vaError, "Could not performe radial displacement: reached end of record");
	initMessage(Error_BadNbOfLinesInIniFileID_123, vaError, "AcquisitionSamplingRate ini parameter (%i) do not match the value in bin file (%i)");
	
	// vaCamera
	initMessage(Error_SetLightID_130, vaError, "Problem while setting light level");
	initMessage(Error_CalibrationFactorID_131, vaError, "Calibration factor error: max value= %f, factor[%i]=%f");
	initMessage(Error_NumberOfCalibratingFactorsID_132, vaError, "Number of sensors (%d) does not match the number of calibration factors (%d)");
	initMessage(Error_CalibrationErrorID_133, vaError, "Calibration errors: %i values greater than %i");
	initMessage(Error_CannotAcquireID_134, vaError, "Could not perform acquisition after %i try");
	initMessage(Error_FrameMissedID_135, vaError, "Frame missed, lost or locked");

	// vaScanner
	initMessage(Error_CameraNotReadyID_140, vaError, "Camera not Ready Timeouted");
	initMessage(Error_SerialPortNotFoundID_141, vaError, true, "SerialPort.exe not found");
	initMessage(Error_UnexpectedSerialPortReturnValueID_142, vaError, " Error Unexpected SerialPort.exe return value: %i");

	// image processing
	initMessage(Error_InvalidForwardValueID_150, vaError, "Ring %i: Invalid pixel forward value: %f");
	initMessage(Error_NoOtherTraceFoundID_151, vaError, "No other trace found for trace %s when putting traces together");
	initMessage(Error_BadJointID_152, vaError, "Bad joint between traces %i (%f,%f) and trace %i (%f, %f)  start/stop: %i, %i");
	initMessage(Error_BadJointsTotalID_153, vaError, "%i bad joints for %i grooves in ring %i");
	initMessage(Error_DiscShouldBeCutID_154, vaError, "Disc should be treated as cut!!!! Re-execute the program with the DiscImageMayBeCut option set to 1");
	initMessage(Error_BadSupposeedPositionID_155, vaError, "Bad supposed positions at %i for trace %i: (%f, %f)");
	initMessage(Error_AtTraceConstructionID_156, vaError, " Error while constructing trace %i at position %i: sample.start > sample.stop  (%f > %f)");
	initMessage(Error_NonValidBordersID_157, vaError, "Non-valid borders for trace %i, position %i, border (%f,%f) neighbor borders (%f, %f)");
	initMessage(Error_Bad78RPMInnerOutterLinkageID_158, vaError, "78rpm inner/outter linkage problem between traces %i and %i");
	initMessage(Error_TraceCorrectionIndexID_159, vaError, "Error in trace correction: Index problem: back: %i, future: %i");
	initMessage(Error_IWrongInDerivativeID_160, vaError, "Error in trace correction: iWrongPixelValue in derivative estimation at index %i");
	initMessage(Error_BadCalibrationBytesID_161, vaError, "Bad calibration: %i bytes greater than %i in initRing");
	initMessage(Error_BadRingOffsetID_162, vaError, true, "Too high ring offset (%i) between ring %i and ring %i: ring acquisition should be performed again");
	initMessage(Error_BadExtractedPosINSaveDebugRingID_163, vaError, true, "Bad edge position while saving ringAndEdges%i.raw file: (%i, %f)");

	// sound processing
	initMessage(Error_UnkonwLinesPerRingRateID_180, vaError, "Unknown lines per ring rates: %u");
	initMessage(Error_BadCutFrequencyID_181, vaError, "Bad cut frequency for low-pass filter: %f"); 
	initMessage(Error_WavHeaderID_182, vaError, "wav file header not correct for file: %s");
	initMessage(Error_NoSoundContentID_183, vaError, "No sound content (no rings) to put together");
	initMessage(Error_EmptyIntermediateFileID_184, vaError, "Empty intermediate data: No audio processing");
	initMessage(Error_BadValueForSpiralID_185, vaError, "Bad values for spiral evaluation: %f, intermediate wav values: (%f, %f)");
	initMessage(Error_BadResamplingRatesID_186, vaError, "Bad resampling rates. uiPPMC:%i , uiCommonDenom:%i, uiNewNbOfSamples: %i");

}
