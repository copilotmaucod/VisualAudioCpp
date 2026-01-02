/*-------------------------------------------------------
 fwdInfoFile.cpp

 Version 1.0
 created:  25.10.05, Fribourg

  Controls the fwd information file: save, load...
  The fwd info file is saved/read according to the processing mode
---------------------------------------------------------*/

#include "fwdInfoFile.h"
#include "VisualAudio.h"
#include "va_last_h.h"  //BAPST
#include <string.h>

FwdFile vaFwdFile;

/****************************************
	Function Name:saveForwInformation
	Description: This function saves vaForwardControl struct to file 
				 ForwardControll.bin file in RingProc/Intermediate/ folder

	I : vaForwardControll rForwCont		
	O:	save to file ForwardControl.bin
*/

void FwdFile::saveForwInformation(vaForwardControl rForwCont){
	char directory[vaPATHLENGTH];	//File name& path

	vaProgramModes runningMode=vaParameters.getRunningMode();

	if(runningMode==bdrsAcquisition || runningMode==vaAcquireDisc || 
       (runningMode==vaRunEntierDisc && vaParameters.saveBinFile()))
	{	// store in \RingAcquisition\data directory
		strcpy(directory,vaRINGDATAPATH);
		saveForwInformation(rForwCont, directory);
	}
	
	if(runningMode==vaRunEntierDisc || runningMode==vaProcessDiscFromFiles)
	{	// store in intermediate directory
		strcpy(directory,vaINTERFILEPATH);
		saveForwInformation(rForwCont, directory);
	}
}

void FwdFile::saveForwInformation(vaForwardControl rForwCont, char* directory){

	FILE *pSaveFile;
	int iStatus;
	const char* cProjectPath=vaParameters.projectPath();

	strcpy(pcFileName,cProjectPath);
	//strcat(pcFileName,"/");
	strcat(pcFileName,directory);
	strcat(pcFileName,vaFORWCONTFILE);

	//If First Time  open File in create and write mode
	if(rForwCont.rProcessingInfo.uiRingNumber==vaParameters.getStartRingNo()){
		pSaveFile = fopen(pcFileName,"wb+");
    }
	else{ 		//else open File in append Mode 
		pSaveFile = fopen(pcFileName,"ab+");
    }

	if(pSaveFile==NULL){
		vaLog.PrintMsgWithID(Error_OpeningFileID_102, pcFileName);
		exit(EXIT_FAILURE);
	}
	else{
		iStatus = fwrite(&rForwCont,sizeof(vaForwardControl),1,pSaveFile);
		if(iStatus){
			vaLog.Print(vaInfo, "¦    Number of bytes saved %i\n",sizeof(vaForwardControl));
		}
		else{
			vaLog.PrintMsgWithID(Error_CreatingFileID_104, pcFileName);
		}
	}
	// delete[] cProjectPath;
	fclose(pSaveFile);
}

/****************************************
	Function Name:vaLoadForwControls

  readInRingDirectory: true: read in the ring directory 
                       false: read in the intermediate sound directory
*****************************************/
int FwdFile::vaLoadForwControls(vaForwardControl *prForwContTabl, bool readInRingDirectory){
	char directory[vaPATHLENGTH];	//File name& path

	if(readInRingDirectory)
	{	// process disc from files
		strcpy(directory,vaRINGDATAPATH);
	}
	else
	{	// audio process from files
		strcpy(directory,vaINTERFILEPATH);
	}

	return vaLoadForwControls(prForwContTabl, directory);
}

int FwdFile::vaLoadForwControls(vaForwardControl *prForwContTabl, char* directory){

	FILE *pReadFile;
	int iCounter;
	int iRetVal=0;

	strcpy(pcFileName,vaParameters.projectPath());
	//strcat(pcFileName,"/");
	strcat(pcFileName,directory);
	strcat(pcFileName,vaFORWCONTFILE);

	//Open File in Read Mode
	if((pReadFile = fopen(pcFileName,"rb"))==NULL){
		vaLog.PrintMsgWithID(Error_OpeningFileID_102, pcFileName);
		iRetVal=0;
		exit(EXIT_FAILURE);
	}
	else{	
		for(iCounter=0;
			fread(&prForwContTabl[iCounter],
			sizeof(vaForwardControl),
			1,
			pReadFile);
			iCounter++){}

		vaLog.Print(vaInfo, "¦   Number of Structs Read %i\n",iCounter);
		iRetVal = iCounter;
	}
	//delete[] cProjectPath;
	return iRetVal;
}
