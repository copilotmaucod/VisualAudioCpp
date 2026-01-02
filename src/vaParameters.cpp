/*****************************************************************
 vaParam.cpp

 Sylvain Stotzer
 created: 06.12.02, Fribourg
 *****************************************************************/

#include "vaParameters.h"
#include "outputMessages.h"
#include "VisualAudio.h"

#include <float.h>
#include <stdio.h>
#include "string.h"
#include <conio.h>  // for getch() function
#include <math.h> //BAPST
#include "va_last_h.h"  //BAPST

/*****************************************************************
                    Functions definition
 *****************************************************************/
static const int iMaxExistingRPMRate = 3;
static float aExistingRPMRate[iMaxExistingRPMRate] = {va33RPM, va45RPM, va78RPM};

vaParam vaParameters;
Param vaParam::globalParams;

//----------------------------------------------------------
vaParam::vaParam() :
crtProgModIndex(0)
{

}

void vaParam::setRingNumber(unsigned int seqNumber)
{
    globalParams.uiRingNumber = seqNumber;
}

void vaParam::incrementSequenceNumber()
{
    globalParams.uiRingNumber++;
}

void vaParam::incrementCurrentRingOffset(int newOffset)
{
    globalParams.lRingOffset+=newOffset;
}

void vaParam::setAcqFormat(vaAcquisitionModes _eAcqFormat)
{
    globalParams.eAcqFormat=_eAcqFormat;
}

const char* vaParam::exePath()
{
    return globalParams.pcExePath;
}

const char* vaParam::projectPath()
{
    return globalParams.pcProjectPath;
}

//----------------------------------------------------------
vaProgramModes vaParam::getRunningMode()
{
    return globalParams.programModes[crtProgModIndex];
}

//----------------------------------------------------------
void vaParam::nextRunningMode()
{
    ++crtProgModIndex;
}

//----------------------------------------------------------
bool vaParam::hasNextRunningMode()
{
    return crtProgModIndex < globalParams.programModes.size();
}

float vaParam::getDefaultBorderTol()
{
    if(is2ndPass())
        return globalParams.fBorderTolerance2ndPass;
    else
        return globalParams.fBorderTolerance;   
}

void vaParam::setRingLeftBorders(int nb, vaForwardControl *prForwContTable)
{
    int i;
    unsigned int tmp = 0;

    globalParams.uiRingLeftBorder = new unsigned int[nb];
    globalParams.uiRingLeftBorder[0] = 0;

    for(i=1; i<nb; i++)
    {
        tmp += prForwContTable[i].rProcessingInfo.uiPxlForward;
        globalParams.uiRingLeftBorder[i] = tmp;
    }
}

/************************************************
 * checkRPM:
 * checks the rpm given in the ini file and corrects it if necessary
 *************************************************/
void vaParam::checkRPM()
{
    int i=0;
    while(i<iMaxExistingRPMRate && globalParams.fDiscRPM!=aExistingRPMRate[i])
        i++;

    if(i==iMaxExistingRPMRate)
    {  // if not existing => use the closest value
        float min=9999.9f;
        int minIndex=0;
        for (i=0; i<iMaxExistingRPMRate; i++)
        {   //BAPST fabs 2x
            if(fabs(aExistingRPMRate[i]-globalParams.fDiscRPM)<min)
            {
                min=fabs(aExistingRPMRate[i]-globalParams.fDiscRPM);
                minIndex=i;
            }
        }   
        if(min>0.4)
        {   // to avoid the message when changing from 33 to 33.33333
            printf("\nCorrecting RPM value from %f to %f\n", 
                    globalParams.fDiscRPM, aExistingRPMRate[minIndex]); fflush(stdout);
        }
        globalParams.fDiscRPM=aExistingRPMRate[minIndex];
    }
}

/****************************************************************
 * checkValidityIOfParams: checks whether the parameters
 * are correct. Otherwise displays warning/errors and perform some
 * parameters change if possible
 ****************************************************************/
void vaParam::checkValidityIOfParams()
{
    checkRPM();

    // check for centering params
    if(globalParams.iCenterNbOfSamplesByBlock>
                globalParams.lTheoreticalLinesPerRing/globalParams.iCenterNbOfBlocks)
    {
        globalParams.iCenterNbOfSamplesByBlock=globalParams.lTheoreticalLinesPerRing/globalParams.iCenterNbOfBlocks;
        printf("Init parameter correction: Correcting iCenterNbOfSamplesByBlock to %i\n", 
                (int)(globalParams.lTheoreticalLinesPerRing/globalParams.iCenterNbOfBlocks)); fflush(stdout);
    }

    if((!(globalParams.programModes[0] == vaProcessDiscFromFiles) || globalParams.bProcessAllRings) ||
            globalParams.programModes[0] >= bdrsAcquisition) //lionel added last statement for BDRS
        // BAPST: why not allow the BDRS user to choose ??
    {
        globalParams.uiStartRingNo=0;
    }
    else
    {
        if(globalParams.uiStopRingNo<globalParams.uiStartRingNo)
        {
            vaLog.PrintMsgWithID(Warning_BadRingNoInIniFileID_21);
            globalParams.bProcessAllRings=true;
            globalParams.uiStartRingNo=0;
        }
    }
    globalParams.uiRingNumber=globalParams.uiStartRingNo;   //Init Sequence Number


    // check iMinimumGrooveSpacing and bUseTraceWidthCorrection
    if(globalParams.bUseTraceWidthCorrection && globalParams.iMinimumGrooveSpacing>0)
        vaLog.PrintMsgWithID(Warning_MinimumGrooveSpacingAndGrooveWidthID_20);

    // denoise
    if(!UseSecondPassBinarization() && (useCorruptedPixelMap() || correctImageWithCorruptedPixMap()))
    {
        if(useCorruptedPixelMap() && correctImageWithCorruptedPixMap())
        {
            vaLog.PrintMsgWithID(Error_InitParameterMeanID_111);
            globalParams.bUseCorruptedPixelMap=false;
        }

        if(globalParams.usMeanFilterLength>0)
        {
            vaLog.PrintMsgWithID(Error_InitParameterMeanFilterID_114);
            globalParams.usMeanFilterLength=0;
        }
        if(globalParams.usPartialMeanFilterLength>0)
        {
            vaLog.PrintMsgWithID(Error_InitParameterPartialmeanID_115);
            globalParams.usPartialMeanFilterLength=0;
        }
        if(globalParams.usPartialMeanBeforeAfterFilterLength>0)
        {
            vaLog.PrintMsgWithID(Error_InitParameterPartialMeanBeforeAfterID_116);
            globalParams.usPartialMeanBeforeAfterFilterLength=0;
        }
    }

    if(globalParams.fImpulsHighThreshold<globalParams.fImpulsLowThreshold)
        globalParams.fImpulsHighThreshold=globalParams.fImpulsLowThreshold+1;
    if(globalParams.iDerivativeDenoising<0)
        globalParams.iDerivativeDenoising=0;
    if(globalParams.iDerivativeDenoising<0)
        globalParams.iDerivativeDenoising=0;
    if(globalParams.iDerivativeDenoising>5)
        globalParams.iDerivativeDenoising=5;
    if(globalParams.iLMSDenoising<0)
        globalParams.iLMSDenoising=0;
    if(globalParams.iLMSDenoising>5)
        globalParams.iLMSDenoising=5;

    if(globalParams.uiAudioBitDepth!=8 && globalParams.uiAudioBitDepth!=16 && 
            globalParams.uiAudioBitDepth!=24 && globalParams.uiAudioBitDepth!=32)
        globalParams.uiAudioBitDepth=16;    // default value!

    if(globalParams.uiOutputFrequency==48)
        globalParams.uiOutputFrequency=outputFreq48KHz;
    else if(globalParams.uiOutputFrequency==96)
        globalParams.uiOutputFrequency=outputFreq96KHz;
    else if(globalParams.uiOutputFrequency==44 || globalParams.uiOutputFrequency==44.1)
        globalParams.uiOutputFrequency=outputFreq44KHz;
    else
    {   
        vaLog.PrintMsgWithID(Error_InitParameterOutputFreqID_118, globalParams.uiOutputFrequency);
        globalParams.uiOutputFrequency=outputFreq44KHz;
    }

    // stereo for va33RPM or va45RPM only
    if(globalParams.bIsStereo && 
            floor(globalParams.fDiscRPM)!=floor(va33RPM) &&
            floor(globalParams.fDiscRPM)!=floor(va45RPM))
    {
        globalParams.bIsStereo=false;
        printf("\nCorrecting sound content from stereo to mono\n"); fflush(stdout);
    }

    // equalization
    if((globalParams.eEqualize==vaRIAA || globalParams.eEqualize==vaUserDefinedEq )
            && (globalParams.fLowBassTurnover>=globalParams.fBassTurnover ||
                    globalParams.fBassTurnover>=globalParams.fTrebleTurnover))
    {
        vaLog.PrintMsgWithID(Error_InitParameterBadTurnoversID_119);
        globalParams.eEqualize=vaFlatAmplitude;
    }
}

void vaParam::setTheDefaultValues()
{
    // Default initialisation
    globalParams.lRingOffset=0;
    globalParams.bDiscIsCut=false;
    globalParams.bErrorDiscShouldBeTreatedAsCut=false;
    globalParams.bReadFromInside=false;  //lionel: was =0
    globalParams.bIsSecondPass=false;

    if (globalParams.eScaleFactor==vaScale4x)
        globalParams.fOpticalCorrectionFactor=2.3f/3;    //lionel. pas clair et certainement faux. a revoir
    else
        globalParams.fOpticalCorrectionFactor=0.93f;

    globalParams.iNbOfConsiderdSamples=512;
    globalParams.iReliabilityLimit = 4.2;
}
