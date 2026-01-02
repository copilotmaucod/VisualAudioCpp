/*-------------------------------------------------------
	wavAccess.h

	Sylvain Stotzer
	Version 1.0
	created: 05.10.04, Fribourg

	Access to the sound file, either *.wav or *.tmp
	*.wav files: used for debugging and final output
	*.tmp: used for intermediate storage with 32 bit depth
---------------------------------------------------------*/
#ifndef WAVACCESS
#define WAVACCESS 

#include "VisualAudio.h"
#include <sndfile.h>

//Constants of WAV File Header information
#define vaSECTIONS 0
#define vaSEEKABLE 1

// Methods

// allocation of a vaSoundTable* object
vaSoundTable* allocateSoundTable();

/*
Write_wav:		Writes the wav sound file using the extracted samples 
extract_val:	I	samples table pointer
nb_val	:		I	number of samples
wav_name:		I	name of the output wav file
wav_path:		I	path of the output wav file (wav)
freq_echant:	I	sampling frequency
*/

void Write_wav(float*		 extract_val, 
			   large_index_t nb_val,
			   const char*   wav_name,
			   const char *  wav_path,
			   large_index_t freq_echant, 
			   bool isNormalized);

void Write_wav(double*		 extract_val, 
			   large_index_t nb_val,
			   const char*	 wav_name,
			   const char *	 wav_path,
			   large_index_t freq_echant, 
			   bool isNormalized);

/********************************************************************
	Function Name:vaSaveFinalAudioFile
	FileName : AudioProcBlock.cpp
	Block : Audio processing
	Description: This function saves the AudioSamples in vaSoundTable
				 in pcBaseNamex.wav where x is vaProjectParams.uiRingNumber
				 at vaOUTFILEPATH

	I :
		vaSoundTable *prAudioData
		const char *pcBaseName
		
	O:  wav File saved to disc

	*/

void vaSaveFinalAudioFile(vaSoundTable *prAudioData, const char *pcBaseName, bool isNormalized);

/*
writeTmpExtractedFile: Writes the tmp sound file with the samples extracted from the image (extract_val)
extract_val:	I	tableau contenant les échantillons
nb_val	:		I	nombre d'échantillons
wav_name:		I	file name for the output file (tmp file)
wav_path:		I	path for the output file (tmp file)
freq_echant:	I	sampling frequency
*/
void writeTmpExtractedFile(edgePosition_t* extract_val, 
						   large_index_t nb_val, 
						   const char *wav_name,
						   const char *wav_path,
						   large_index_t freq_echant);

/*
readTmpExtractedFile: read the sound from the tmp file
prAudioData:	O	output datat (from the tmp file)
*/
void readTmpExtractedFile(vaSoundTable *prAudioData);

/*
getSfInfo: returns a SF_INFO structure which defines the wav file content
uiNbOfChannels:	I	number of channels (1=mono, 2= stereo)
uiNbOfSamples:	I	number of samples
uiSampFreq:		I	sampling frequency

or: 
soundHeader:	I	containing the number of channels, number of samples and the sampling frequency
*/
SF_INFO getSfInfo(vaSoundHeader soundHeader);

SF_INFO getSfInfo(unsigned int uiNbOfSamples,
				  unsigned int uiSampFreq,
				  int		iChannels);
SF_INFO getSfInfo(unsigned int uiNbOfSamples,
				  unsigned int uiSampFreq);

/*
getIntermediateFileName:	Name of the standard intermediate file
getIntermediateFilePath:	file path for the the standard intermediate file
getIntermediateFilePathAndName:	name and pathe of the standard intermediate file 
These names are defined with the current sequence number (provided
by the function vaParameters.getRingNumber())
*/
void getIntermediateFileName(char* intFileName);

void getIntermediateFilePath(char* intFilePath);

void getIntermediateFilePathAndName(char* intFilePathAndName);

unsigned int vaGetNextTmpFileSize();

#endif
