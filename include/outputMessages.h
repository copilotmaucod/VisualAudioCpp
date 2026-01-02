/*********************************************************************
* Visual Audio Project
* Author: Sylvain Stotzer
* Ecole d'Ingenieurs Fribourg 2006
* Function: output messages for errors and warnings
**********************************************************************/
#ifndef OUTPUTMESSAGES 
#define OUTPUTMESSAGES 

#include <string>

using namespace std;	// used for the STL library

/*   vaInfo: general information
*    vaWarning: warnings
*    vaError: all kinds of errors, optionnally printed on console
*    vaFatalError: still not in used. Should be used to differentiate the processing errors from the fatal errors.
*    vaDebug: debug information: low level, optionnally printed in log file
*/
typedef enum {vaInfo, vaWarning, vaError, vaFatalError, vaDebug}outputLevelType;

//--------------------------------------------------------------------------
typedef enum {	// id tape for the error messages

///////////////////
// messages IDs
///////////////////

// warnings
  Warning_BadAcquisitionFramesID_1                = 1,
  Warning_BadLastFrame_2                          = 2,
  Warning_BadAcquisitionLinesID_3                 = 3,
  Warning_CameraNoReadyID_4                       = 4,
  Warning_NoValidTraceID_5                        = 5,
  Warning_RingIsCutID_6                           = 6,
  Warning_NoTraceFoundID_7                        = 7,
  Warning_LinesWithoutGrooveID_8                  = 8,
  Warning_OddNumberOfTracesID_9                   = 9,
  Warning_NotEnoughTraceInfoID_10                 = 10,
  Warning_AbnormalGrooveBottomWidthID_11          = 11,
  Warning_BadFirstLineID_12                       = 12,
  Warning_FirstLinesTooDarkID_13                  = 13,
  Warning_BadLSQSlopesID_14                       = 14,
  Warning_StatToolNotEnoughValidLinesID_15        = 15,
  Warning_BadNbOfLinesInIniFile_16                = 16,
  Warning_TooLargeTraceWidthID_17                 = 17,
  Warning_HighLevelOfCorruptedPixelsID_18         = 18,
  Warning_BadCalibrationFactorID_19               = 19,
  Warning_MinimumGrooveSpacingAndGrooveWidthID_20 = 20,
  Warning_BadRingNoInIniFileID_21                 = 21,
  Warning_TooManyWrongPixelsID_22                 = 22,
  Warning_TooManyInterpolatedPixelsID_23          = 23,

// general errors
  Error_UndefinedMessageID_100                    =100,
  Error_MemoryAllocationID_101                    =101,
  Error_OpeningFileID_102                         =102,
  Error_ClosingFileID_103                         =103,
  Error_CreatingFileID_104                        =104,
  Error_WritingFileID_105                         =105,
  Error_ReadingFileID_106                         =106,
  Error_UnknownExceptionID_107                    =107,
  Error_EmptyStatToolID_108                       =108,
  Error_UndefinedErrorMessageID_109               =109,

// vaParameters, processing, initialisation
  Error_InitParameterMeanID_111                   =111,
//  Error_InitParameterRadialMedianID_112         =112,
//  Error_InitParameterSquareMedianID_113         =113,
  Error_InitParameterMeanFilterID_114             =114,
  Error_InitParameterPartialmeanID_115            =115,
  Error_InitParameterPartialMeanBeforeAfterID_116 =116,
//  Error_InitParameterSaveCalibrateRingID_117    =117,
  Error_InitParameterOutputFreqID_118           =118,
  Error_InitParameterBadTurnoversID_119         =119,
  Error_CenteringID_120                         =120,
  Error_BadProcessModeID_121                    =121,
  Error_ReachEndOfRadialDisplacementID_122      =122,
  Error_BadNbOfLinesInIniFileID_123             =123,

// vaCamera
  Error_SetLightID_130                          =130,
  Error_CalibrationFactorID_131                 =131,
  Error_NumberOfCalibratingFactorsID_132        =132,
  Error_CalibrationErrorID_133                  =133,
  Error_CannotAcquireID_134                     =134,
  Error_FrameMissedID_135                       =135,

// vaScanner
  Error_CameraNotReadyID_140                    =140,
  Error_SerialPortNotFoundID_141                =141,
  Error_UnexpectedSerialPortReturnValueID_142   =142,

// Image processing
  Error_InvalidForwardValueID_150               =150,
  Error_NoOtherTraceFoundID_151                 =151,
  Error_BadJointID_152                          =152,
  Error_BadJointsTotalID_153                    =153,
  Error_DiscShouldBeCutID_154                   =154,
  Error_BadSupposeedPositionID_155              =155,
  Error_AtTraceConstructionID_156               =156,
  Error_NonValidBordersID_157                   =157,
  Error_Bad78RPMInnerOutterLinkageID_158        =158,
  Error_TraceCorrectionIndexID_159              =159,
  Error_IWrongInDerivativeID_160                =160,
  Error_BadCalibrationBytesID_161               =161,
  Error_BadRingOffsetID_162                     =162,
  Error_BadExtractedPosINSaveDebugRingID_163    =163,

// sound processing
  Error_UnkonwLinesPerRingRateID_180            =180,
  Error_BadCutFrequencyID_181                   =181,
  Error_WavHeaderID_182                         =182,
  Error_NoSoundContentID_183                    =183,
  Error_EmptyIntermediateFileID_184             =184,
  Error_BadValueForSpiralID_185                 =185,
  Error_BadResamplingRatesID_186                =186,
  Error_NSPLibID_187                            =187

} IDType;

//--------------------------------------------------------------------------

// output message structure
typedef struct{
	IDType			msgID;
	outputLevelType	msgLevel;
	string			msgString;
	bool			bShowOnConsole;
} outputMsgType;
	
class outputMessageClass
{
public:

	outputMessageClass();
	~outputMessageClass(void);  // BAPST removed {}

	outputLevelType		getLevel(IDType currentID);
	string				getMessage(IDType currentID);
	bool				showMessageOnConsole(IDType currentID);
	void				init();
	void				initMessage(IDType msgID, outputLevelType level, string msg);
	void				initMessage(IDType msgID, outputLevelType level, bool showOnConsole, string msg);

private:
	outputMsgType		*outputMsgArray;
	unsigned int		maxMsgID;
};

// static object declaration
extern 	outputMessageClass	outputMessage;



#endif
