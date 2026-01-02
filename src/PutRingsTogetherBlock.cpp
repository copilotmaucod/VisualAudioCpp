/*********************************************************************
* PutRingsTogether
* Visual Audio Project
* Author: Sylvain Stotzer
* Ecole d'Ingenieurs Fribourg 2006
*
* Function: put the results of the ring extractions together
* this process must take the way of reading (inner to outer or outer to inner) into account
**********************************************************************/

#include "wavAccess.h"
#include "fwdInfoFile.h"
#include "va_last_h.h"  //BAPST

//For test purpose only
#define vaTOGETHERFILENAME "together"

/*--------------------------------------------------------
		Declaration of Privat Functions
---------------------------------------------------------*/
/****************************************
	Function Name:vaAddSoundOffset
	Description: This function Adds to ever sample in vaSounTable the vaOffset

	I : vaSoundDataTyp vaOffset
		
	O : vaSoundTable *prSoundData

	returns : no returns
	*/

static void vaAddSoundOffset(vaSoundTable *prSoundData,
							vaSoundDataTyp vaOffset);

/*--------------------------------------------------------
		Definition of Public Functions
---------------------------------------------------------*/

/***************************************************************
	Function Name:vaPutRingsTogether
	Description: This function puts all the consecutive taken 
				 vaINTERFILENAME wavfiles together using the information
				 of vaForwardControl stored in vaFORWCONTFILE 
				 (ForwardControl.bin) at vaINTERPATH
				 !works only for 1 Channel Data

	I:	bChangeWayIfNecessary: to allow the change of way for reading
		(outer->inner or inner->outer)
		This parameter avoids to call indefinitely if errors occur
	O: vaSoundTable *prSoundData: the complete audio data
	
	returns : no returns
	*/

void vaPutRingsTogether(vaSoundTable *prSoundData, bool bChangeWayIfNecessary){

	vaForwardControl *prForwContTable = new vaForwardControl[vaMAXSTRUCTS];
	int iNumberOfStruct = 0;
	vaSoundTable *prTempSound=allocateSoundTable();	// temp storage for each ring
	long lCurrentAdress=0;
	unsigned int uiTotalSize=0;
	vaSoundDataTyp vaOffset=0.0;

	vaLog.PrintTitle(" Put Rings Together ");

	//Load Forward informations
	iNumberOfStruct = vaFwdFile.vaLoadForwControls(prForwContTable);

	if(iNumberOfStruct==0)
	{
		vaLog.PrintMsgWithID(Error_NoSoundContentID_183);
		exit(EXIT_FAILURE);
	}

	// get size of final sound file
	uiTotalSize = getTotalintermediateSize();
	if((prSoundData->pvaDataCh1 = (vaSoundDataTyp*)
		malloc(uiTotalSize*sizeof(vaSoundDataTyp)))==NULL)
	{
		vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "data for channel 1 in vaPutRingsTogether");
		exit(EXIT_FAILURE);
	}

	//Open first AudioFile -> Reference
	vaParameters.setRingNumber(prForwContTable[0].rProcessingInfo.uiRingNumber);
	vaLog.Print(vaDebug, "¦ Opening intermediate%i.tmp\n",vaParameters.getRingNumber());
	readTmpExtractedFile(prTempSound);

	// check for the way of reading (outer -> inner / inner -> outer)
	if(bChangeWayIfNecessary)
	{
		if(vaParameters.readFromInnerToOuter())
		{
			if(prTempSound->pvaDataCh1[10]<prTempSound->pvaDataCh1[prTempSound->rHeader.uiNbOfSamples-10])
			{	//	spiral going up => from outer to inner
				vaLog.Print(vaInfo,"Changing way of reading to \"from outer to inner\"\n");
				vaParameters.setReadFromCenterToBorder(false);
				free(prTempSound);
				delete [] prSoundData->pvaDataCh1;
				vaPutRingsTogether(prSoundData, false);
				return;
			}
		}
		else 
		{	if(prTempSound->pvaDataCh1[10]>prTempSound->pvaDataCh1[prTempSound->rHeader.uiNbOfSamples-10])
			{	//	spiral going down => from inner to outer
				vaLog.Print(vaInfo,"Changing way of reading to \"from inner to outer\"\n");
				vaParameters.setReadFromCenterToBorder(true);
				free(prTempSound);
				delete [] prSoundData->pvaDataCh1;
				vaPutRingsTogether(prSoundData, false);
				return;
			}
		}
	}

	// allocate memory for 2nd channel
	if(prTempSound->rHeader.uiNbOfChannels==2)
	{
		if((prSoundData->pvaDataCh2 = (vaSoundDataTyp*)
			malloc(uiTotalSize*sizeof(vaSoundDataTyp)))==NULL)
		{
			vaLog.PrintMsgWithID(Error_MemoryAllocationID_101,	"data for channel 2 in vaPutRingsTogether");
			exit(EXIT_FAILURE);
		}
	}

	if(vaParameters.readFromInnerToOuter())
	{
		lCurrentAdress = uiTotalSize-prTempSound->rHeader.uiNbOfSamples;
	}
	else
	{
		lCurrentAdress = 0;
	}
	//attach the samples to the final table
	memcpy(prSoundData->pvaDataCh1+lCurrentAdress,
			prTempSound->pvaDataCh1,
			prTempSound->rHeader.uiNbOfSamples*
			sizeof(vaSoundDataTyp));
	if(prTempSound->rHeader.uiNbOfChannels==2)
	{	// 2nd channel (stereo)
		memcpy(prSoundData->pvaDataCh2+lCurrentAdress,
				prTempSound->pvaDataCh2,
				prTempSound->rHeader.uiNbOfSamples*
				sizeof(vaSoundDataTyp));
	}
	prSoundData->rHeader=prTempSound->rHeader;

	//As long as there are more Audio Files do
	for(int i=1;i<iNumberOfStruct;i++){		
		//Open next Audio File in temporary table
		vaParameters.setRingNumber(prForwContTable[i].rProcessingInfo.uiRingNumber);
		vaLog.Print(vaDebug, "¦ Opening intermediate%i.tmp\n",
						vaParameters.getRingNumber());

		readTmpExtractedFile(prTempSound);
		//Add Offset to Values
		vaOffset+=(vaSoundDataTyp)prForwContTable[i-1].rProcessingInfo.uiPxlForward*2;
		vaAddSoundOffset(prTempSound, vaOffset);

		if(vaParameters.readFromInnerToOuter())
		{
			lCurrentAdress = uiTotalSize -prSoundData->rHeader.uiNbOfSamples-prTempSound->rHeader.uiNbOfSamples;
		}
		else
		{
			lCurrentAdress = prSoundData->rHeader.uiNbOfSamples;
		}

		vaLog.Print(vaDebug, "¦ Adding Offset: %e pixels\n",vaOffset);

		//Set Data Header Sampleperchannel information
		prSoundData->rHeader.uiNbOfSamples +=
									prTempSound->rHeader.uiNbOfSamples;
		//attach the samples to the final table
		memcpy(prSoundData->pvaDataCh1+lCurrentAdress,
				prTempSound->pvaDataCh1,
				prTempSound->rHeader.uiNbOfSamples*
				sizeof(vaSoundDataTyp));
		if(prTempSound->rHeader.uiNbOfChannels==2)
		{	// 2nd channel (stereo)
			memcpy(prSoundData->pvaDataCh2+lCurrentAdress,
					prTempSound->pvaDataCh2,
					prTempSound->rHeader.uiNbOfSamples*
					sizeof(vaSoundDataTyp));
		}
	}

	//Saving put together File for test purpose
	vaSaveFinalAudioFile(prSoundData,vaTOGETHERFILENAME,false);

	vaLog.PrintLine();

	free(prTempSound);
	delete[] prForwContTable;
}

unsigned int getTotalintermediateSize(){
	vaForwardControl *prForwContTable = new vaForwardControl[vaMAXSTRUCTS];
	int iNumberOfStruct = 0;
	unsigned int uiTotalSample=0;

	//Load Forward informations
	iNumberOfStruct = vaFwdFile.vaLoadForwControls(prForwContTable);

	//As long as there are more Audio Files do
	for(int i=0;i<iNumberOfStruct;i++){
		// set the ring number: it is used to open the intermediate file
		vaParameters.setRingNumber(prForwContTable[i].rProcessingInfo.uiRingNumber);
		uiTotalSample += vaGetNextTmpFileSize();
	}

	delete[] prForwContTable;
	return uiTotalSample;
}

/*--------------------------------------------------------
		Definition of Privat Functions
---------------------------------------------------------*/
static void vaAddSoundOffset(vaSoundTable *prSoundData,
							 vaSoundDataTyp vaOffset){

	for(unsigned int i=0;i<prSoundData->rHeader.uiNbOfSamples;i++){
		prSoundData->pvaDataCh1[i]+=vaOffset;
	}
}

