/*
-----------------------------------------------------------------------
| Visual Audio Project												  | 
| File Name: wavAccess.cpp											  |
| write_wav	: Contains all the access to the wav files                |
|                                   						     	  | 
|readTmpExtractedFile: read the TMP file that contains the            | 
|						extracted data in the edgePosition_t format   |
|writeTmpExtractedFile: write the TMP file with the extracted data    |
|                       in the edgePosition_t format.                 |
-----------------------------------------------------------------------
*/

#include "wavAccess.h"
#include "sndfile.h"
#include <math.h> //BAPST
#include "va_last_h.h"  //BAPST


vaSoundTable* allocateSoundTable()
{
	vaSoundTable* prTempSound;
	//Reserve Memory for SoundTable
	if((prTempSound = (vaSoundTable*)malloc(sizeof(vaSoundTable)))==NULL)
	{
		vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "vaSoundTable in wacAccess");
		exit(EXIT_FAILURE);
	}
	prTempSound->pvaDataCh1=NULL;
	prTempSound->pvaDataCh2=NULL;
	return prTempSound;
}
/********************************************************************
Write_wav: creates a wav file with the extracted values extract_val
			is mainly used to create the intermediate files
			There is a float and a double version.
			Float version is currently not used as edgePosition_t îs defined as double
*********************************************************************/

void Write_wav(float* extract_val, large_index_t nb_val,
		       const char *wav_name,const char *wav_path,
			   large_index_t freq_echant, bool isNormalized)
{
	SNDFILE	*file ;
	SF_INFO	sfinfo =getSfInfo(nb_val, freq_echant);
	 
	int iFlag=SF_FALSE;
	if(isNormalized)
		iFlag=SF_TRUE;

	//Creation of the sound file
	char file_name[vaPATHLENGTH+vaNAMELENGTH];
	strcpy(file_name,wav_path);
	strcat(file_name,wav_name);
	strcat(file_name,".wav");

	file=sf_open(file_name,SFM_WRITE,&sfinfo);

	//If error in Opening 
	if(file==NULL){
		vaLog.PrintMsgWithID(Error_OpeningFileID_102, file_name);
		exit(EXIT_FAILURE);
	}

	sf_command (file, SFC_SET_NORM_FLOAT, NULL, iFlag) ;

	sfinfo.frames=nb_val;
	if(!sf_format_check (&sfinfo))
		vaLog.PrintMsgWithID(Error_WavHeaderID_182, file_name);

	sf_write_float(file,extract_val, sfinfo.frames);
	if(sf_close(file)!=0){
		vaLog.PrintMsgWithID(Error_ClosingFileID_103, file_name);
	}
}

/**********************************************************
Write_wav: double version
************************************************************/
void Write_wav(double* extract_val, large_index_t nb_val,
		       const char *wav_name, const char *wav_path,
			   large_index_t freq_echant, bool isNormalized)
{
	SNDFILE	*file ;
	SF_INFO	sfinfo =getSfInfo(nb_val, freq_echant);
	edgePosition_t* enhancedExtract_val=NULL;

	int iFlag=SF_FALSE;
	if(isNormalized)
		iFlag=SF_TRUE;
	else
	{
		double factor=(float)(pow(2,vaParameters.getAudioBitDepth()-2))/vaParameters.getPxlPerLine();
		enhancedExtract_val = new edgePosition_t[nb_val];
		for(long j=0; j< nb_val; j++)
			enhancedExtract_val[j]=extract_val[j]*factor;
	}

	//Création du fichier son
	char file_name[vaPATHLENGTH+vaNAMELENGTH];
	strcpy(file_name,wav_path);
	strcat(file_name,wav_name);
	if(strstr(wav_name, ".wav")==NULL)
		strcat(file_name,".wav");

	file=sf_open(file_name,SFM_WRITE,&sfinfo);
	sf_command (file, SFC_SET_NORM_DOUBLE, NULL, iFlag);

	sfinfo.frames=nb_val;	// useful because "frames" is set to 0 in sf_open

	if(!sf_format_check (&sfinfo))
		vaLog.PrintMsgWithID(Error_WavHeaderID_182, file_name);
	if(isNormalized)
		sf_write_double(file,extract_val, sfinfo.frames);
	else
		sf_write_double(file,enhancedExtract_val, sfinfo.frames);

	if(sf_close(file)!=0){
		vaLog.PrintMsgWithID(Error_ClosingFileID_103, file_name);
	}
  if (iFlag==SF_FALSE)  //BAPST added if(...)
  	delete[] enhancedExtract_val;
}

/***********************************************************
writeTmpExtractedFile: creates the *.tmp file that contains:
- the sfinfo data, defining the sound properties of the extracted data
- the extracted data in the edgePosition_t format
using the tmp format, we can work with 32 bits (instead of 16 or 24 for wav files)
***********************************************************/
void writeTmpExtractedFile(edgePosition_t* extract_val, 
						   large_index_t nb_val, 
						   const char *wav_name,
						   const char *wav_path,
						   large_index_t f_echant)
{
	FILE *tpmFile;
	size_t numWritten;
	SF_INFO	sfinfo = getSfInfo(nb_val,f_echant);

	char temp_name[vaPATHLENGTH+vaNAMELENGTH];
	strcpy(temp_name,wav_path);
	strcat(temp_name,wav_name);
	strcat(temp_name,".tmp");
   /* Open file in bin mode: */
   if( (tpmFile = fopen( temp_name, "w+b" )) != NULL )
   {
      fwrite(&sfinfo, sizeof(SF_INFO), 1, tpmFile);
	  numWritten = fwrite( extract_val, sizeof(edgePosition_t), sfinfo.channels*nb_val, tpmFile );
      fclose( tpmFile );

	  if((signed)numWritten!=sfinfo.channels*nb_val)
	  {
		  vaLog.PrintMsgWithID(Error_WritingFileID_105, temp_name);
		  vaLog.Print(vaDebug, "%i samples written instead of %i. Check if the harddisk is full.\n",
						numWritten, sfinfo.channels*nb_val);
	  }
   }
}

/**********************************************************
readTmpExtractedFile: read the *.tmp file that contains:
- the sfinfo data, defining the sound properties of the extracted data
- the extracted data in the edgePosition_t format
using the tmp format, we can work with 32 bits (instead of 16 or 24 for wav files)
***********************************************************/
void readTmpExtractedFile(vaSoundTable *prAudioData)
{	
	long			i;
	FILE			*tpmFile ;
	SF_INFO			sfinfo ;
	edgePosition_t	*pInBuffer;
	size_t			numRead;

	char temp_name[vaPATHLENGTH+vaNAMELENGTH];
	getIntermediateFilePathAndName(temp_name);
	strcat(temp_name,".tmp");

   if( (tpmFile = fopen(temp_name, "r+b" )) != NULL )
   {
		fread( &sfinfo, sizeof(SF_INFO), 1, tpmFile);

		if((pInBuffer=(edgePosition_t*)malloc(
			sfinfo.channels*sfinfo.frames*sizeof(edgePosition_t)))==NULL)
		{
			vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "temporary sound in readTmpExtractedFile");
			exit(EXIT_FAILURE);
		}
	
		numRead = fread(pInBuffer, sizeof(edgePosition_t), sfinfo.channels*sfinfo.frames, tpmFile );

		if(numRead!=sfinfo.channels*sfinfo.frames)
		{
			vaLog.PrintMsgWithID(Error_ReadingFileID_106, temp_name);
		}
		fclose( tpmFile );

		//Copy Header Information
		prAudioData->rHeader.uiNbOfChannels = sfinfo.channels;
		prAudioData->rHeader.uiNbOfSamples = sfinfo.frames;
		prAudioData->rHeader.uiSampFreq = sfinfo.samplerate;

		if(sfinfo.frames==0)
			return;	// no data to copy...

		//if 2 channels
		if(sfinfo.channels==2){
			//init Channel 1
			if((prAudioData->pvaDataCh1 = 
				(vaSoundDataTyp*)realloc(prAudioData->pvaDataCh1, sfinfo.frames*sizeof(vaSoundDataTyp)))==NULL)
			{
				vaLog.PrintMsgWithID(Error_MemoryAllocationID_101,	"channel 1 in readTmpExtractedFile");
				exit(EXIT_FAILURE);
			}
			//init Channel 2
			if((prAudioData->pvaDataCh2 = 
				(vaSoundDataTyp*)realloc(prAudioData->pvaDataCh2, sfinfo.frames*sizeof(vaSoundDataTyp)))==NULL)
			{
				vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "channel 2 in readTmpExtractedFile");
				exit(EXIT_FAILURE);
			}

			for(i=0;i<sfinfo.frames;i++)
			{
			//get ch1 & ch2 values and convert to vaSoundDataTyp
				prAudioData->pvaDataCh1[i] = (vaSoundDataTyp)pInBuffer[2*i];
				prAudioData->pvaDataCh2[i] = (vaSoundDataTyp)pInBuffer[2*i+1];
			}
		}
		//if 1 channel
		else{
			//init Channel 1
			if((prAudioData->pvaDataCh1 = 
				(vaSoundDataTyp*)realloc(prAudioData->pvaDataCh1, sfinfo.frames*sizeof(vaSoundDataTyp)))==NULL)
			{
				vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "channel 1 in readTmpExtractedFile");
				exit(EXIT_FAILURE);
			}
			//get ch1 values and convert to vaSoundDataTyp
			for(i=0;i<sfinfo.frames;i++)
				prAudioData->pvaDataCh1[i] = (vaSoundDataTyp)pInBuffer[i];
		}
	}
   else
   {
	   vaLog.PrintMsgWithID(Error_OpeningFileID_102, temp_name);
	   exit(EXIT_FAILURE);
   }

 //close file
   fclose( tpmFile );
   free(pInBuffer);
}

/**********************************************************
vaGetNextTmpFileSize:  returns the size of the next intermediate tmp file
************************************************************/
unsigned int vaGetNextTmpFileSize(){
	SF_INFO	sfinfo ;
	FILE *tpmFile;

	//Open tmp file
	char temp_name[vaPATHLENGTH+vaNAMELENGTH];
	getIntermediateFilePathAndName(temp_name);
	strcat(temp_name,".tmp");

   if( (tpmFile = fopen( temp_name, "r+b" )) != NULL )
   {
		fread( &sfinfo, sizeof(SF_INFO), 1, tpmFile);
		fclose(tpmFile);
		return sfinfo.frames;
   }
   return 0;
}

/********************************************************************
	Function Name:vaSaveFinalAudioFile
	Description: This function saves the AudioSamples in vaSoundTable
				 in pcBaseNamex.wav where x is vaProjectParams.uiRingNumber
				 at vaOUTFILEPATH
				 Used for the final sound file

	I : vaSoundTable *prAudioData
		const char *pcBaseName
		
	O:  wav File saved to disc

	*/

void vaSaveFinalAudioFile(vaSoundTable *prAudioData,
						const char *pcBaseName, 
						bool isNormalized){

	char pcOutputFileName [vaPATHLENGTH+vaNAMELENGTH];
	char pcSeqNum [vaCHARNUMLENGTH];
	const char* pcProjectPath=vaParameters.projectPath();

	SNDFILE	*wavfile ;				//wav file pointer
	SF_INFO	sfinfo = getSfInfo(prAudioData->rHeader);//wav file Properties

	int iFlag=SF_FALSE;
	if(isNormalized)
		iFlag=SF_TRUE;

	unsigned int i;							//loop variable
	vaSoundDataTyp pvaTempTab[2];	//stereo Temp table, used to save stereo data
	strcpy(pcOutputFileName,pcProjectPath);
	//strcat(pcOutputFileName,"/");
	strcat(pcOutputFileName,vaOUTFILEPATH);
	strcat(pcOutputFileName,pcBaseName);

	_itoa(vaParameters.getRingNumber(),pcSeqNum,10);
	strcat(pcOutputFileName,pcSeqNum);
	strcat(pcOutputFileName,".wav");

	wavfile=sf_open(pcOutputFileName,SFM_WRITE,&sfinfo);
	sf_command (wavfile, SFC_SET_NORM_DOUBLE, NULL, iFlag);
	sfinfo.frames=prAudioData->rHeader.uiNbOfSamples;

	if(!sf_format_check (&sfinfo))
		vaLog.PrintMsgWithID(Error_WavHeaderID_182, pcOutputFileName);

	//If error in Opening Outputfile
	if(wavfile==NULL){
		vaLog.PrintMsgWithID(Error_OpeningFileID_102, pcOutputFileName);
		exit(EXIT_FAILURE);
	}

	//if no error in Opening 
	else if(prAudioData->rHeader.uiNbOfChannels==2){
		vaLog.Print(vaInfo, "¦[    Writing Output wav File containing 2 channels       ]¦\n");

		for(i=0;i<prAudioData->rHeader.uiNbOfSamples;i++){
			//copy the Data in a Temp Table
			pvaTempTab[0] = prAudioData->pvaDataCh1[i];
			pvaTempTab[1] = prAudioData->pvaDataCh2[i];

			//write it to the file
			sf_write_double(wavfile,pvaTempTab,2);
		}
	}else{
		vaLog.Print(vaInfo, "¦[    Writing Output wav File containing 1 channel        ]¦\n");

		sf_write_double(wavfile,prAudioData->pvaDataCh1,sfinfo.frames);
	}
	sf_close(wavfile);
	//delete[] pcProjectPath;
	//delete[] pcOutputFileName;
	//delete[] pcSeqNum;
}

/*
getSfInfo: returns a SF_INFO structure which defines the wav file content
*/
SF_INFO getSfInfo(vaSoundHeader soundHeader)
{
	return getSfInfo(soundHeader.uiNbOfSamples, 
					soundHeader.uiSampFreq);
}

/*
getSfInfo: returns a SF_INFO structure which defines the wav file content
uiNbOfChannels:	I	number of channels (1=mono, 2= stereo)
uiNbOfSamples:	I	number of samples
uiSampFreq:		I	sampling frequency
*/
SF_INFO getSfInfo(unsigned int uiNbOfSamples,
				  unsigned int uiSampFreq,
				  int		iChannels)
{
	SF_INFO sfinfo;

	sfinfo.channels=iChannels;

	sfinfo.frames = uiNbOfSamples;
	sfinfo.samplerate = uiSampFreq;

	if(vaParameters.getAudioBitDepth()==8)
		sfinfo.format = SF_FORMAT_WAV+SF_FORMAT_PCM_U8;
	else if(vaParameters.getAudioBitDepth()==24)
		sfinfo.format = SF_FORMAT_WAV+SF_FORMAT_PCM_24;
	else if(vaParameters.getAudioBitDepth()==32)
		sfinfo.format = SF_FORMAT_WAV+SF_FORMAT_PCM_32;
	else 
		sfinfo.format = SF_FORMAT_WAV+SF_FORMAT_PCM_16;

	sfinfo.sections = vaSECTIONS;
	sfinfo.seekable = vaSEEKABLE;
	return sfinfo;
}

/*
getSfInfo: returns a SF_INFO structure which defines the wav file content
uiNbOfSamples:	I	number of samples
uiSampFreq:		I	sampling frequency
*/
SF_INFO getSfInfo(unsigned int uiNbOfSamples,
				  unsigned int uiSampFreq)
{
	if(vaParameters.isStereo())
		return getSfInfo(uiNbOfSamples,uiSampFreq, 2);
	else
		return getSfInfo(uiNbOfSamples,uiSampFreq, 1);
}
/*
getIntermediateFileName:	Name of the standard intermediate file
getIntermediateFilePath:	file path for the the standard intermediate file
getIntermediateFilePathAndName:	name and pathe of the standard intermediate file 
These names are defined with the current sequence number (provided
by the function vaParameters.getRingNumber())
*/
void getIntermediateFileName(char* intFileName)
{
	char pcSeqNum[vaCHARNUMLENGTH];

	strcpy(intFileName,vaINTERFILENAME);
	_itoa(vaParameters.getRingNumber(),pcSeqNum,10);
	strcat(intFileName,pcSeqNum);
	//delete[] pcSeqNum;
}

void getIntermediateFilePath(char* intFilePath)
{
	const char* cProjectPath=vaParameters.projectPath();
	strcpy(intFilePath,cProjectPath);
	//strcat(intFilePath,"/");
	strcat(intFilePath,vaINTERFILEPATH);
	//delete[] cProjectPath;
}

void getIntermediateFilePathAndName(char* intFilePathAndName)
{
	char	wav_name[vaNAMELENGTH];
	char	wav_path[vaPATHLENGTH];

	getIntermediateFilePath(wav_path);
	getIntermediateFileName(wav_name);
	
	strcpy(intFilePathAndName,wav_path);
	strcat(intFilePathAndName,wav_name);
}
