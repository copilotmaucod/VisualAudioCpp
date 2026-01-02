/*-------------------------------------------------------
 AudioProc.cpp

Sylvain Stotzer Version 3.0
 created: 8.11.01
 last modified: 14.09.05
---------------------------------------------------------*/

//Audio Processing class
#include "AudioProc.h"

/*--------------------------------------------------------
        Declaration of Constants
---------------------------------------------------------*/

//Base Name used for Final wav File 
#define vaOUTFILENAME "song"
#define vaTMPFILENAME "tmp"
#define bdrsOUTPUT_WAVFILE "bdrsSong"

//Resampling Anti aliasing FIR filter Order
static const int iLpassOrder = 3000;

AudioProc vaAudioProcessing;

/*--------------------------------------------------------
        Declaration of Private Functions Members
---------------------------------------------------------*/
/********************************************************************
    Function Name:vaAudioProcessWithTable
    Description: This function processes the audio Data in the 
                 vaSoundTable. Following steps are done:
                 * HighPass Filter removes f < 40 Hz
                 * Resampling to desired Samplingratio
                 * RIAA filter if desired
                 After processing the data is stored in vaOUTFILNAMEx.wav
                 (x = vaProjetParams.SequenceNumber) at vaOUTFILEPATH

    I:  vaSoundTable *prAudioData,

    O: processed AudioData stored in vaOUTFILNAMEx.wav

    used function: vaFilterAndResample
    */

void AudioProc::vaAudioProcessWithTable(vaSoundTable *prAudioData){

    
    clock_t         start,stop;         //time mesurement
    double          dDuration;          //time mesurement
    char            fileName[500];

    //Writing Log File
    vaLog.PrintTitle("Audio Processing");
    if(prAudioData->rHeader.uiNbOfSamples<1)
    {
        vaLog.PrintMsgWithID(Error_EmptyIntermediateFileID_184);
        return;
    }

    start=clock();
    printf("----- Filtering and Resampling song %i\n", iSongNb);
    vaFilterAndResample(prAudioData);
 
    printf("----- Writing song %i WAV file\n", iSongNb);
    //Writing Output file
    if(vaParameters.getRunningMode() < bdrsAcquisition){
        sprintf(fileName, "%s_%i", vaOUTFILENAME, iSongNb);
    }
    else{
        sprintf(fileName, "%s_%i", bdrsOUTPUT_WAVFILE, iSongNb);
    }
    vaSaveFinalAudioFile(prAudioData,fileName, true);
    iSongNb++;

    stop = clock();
    dDuration = stop - start;
    vaLog.Print(vaInfo, "¦ Duration in s : %f  \n",dDuration / 1000);

    vaLog.PrintLine();
}

/**********************************************************************
    Function Name:vaAudioProcessWithTmpFile
    Description: This function opens the file to be processd using 
                 readTmpExtractedFile, the returned Data is passed to 
                 the processing function vaAudioProcessWithTable, 
                 the Audio Data will be stored in vaOUTFILENAMEx.wav 
                 (x = vaProjetParams.SequenceNumber)

    O: processed AudioData stored in vaOUTFILNAMEx.wav

    uses function: readTmpExtractedFile, vaAudioProcessWithTable
    */

void AudioProc::vaAudioProcessWithTmpFile(){    
    vaSoundTable *prTempSound=allocateSoundTable();     //Temporary SoundTable
    
    vaLog.Print(vaInfo, "¦[    Opening tmp audio Inputfile                         ]¦\n");
    //Open tmp input file
    readTmpExtractedFile(prTempSound);

    //Process Data and save it to Outputfile
    vaAudioProcessWithTable(prTempSound);
    //free Memory
  free(prTempSound->pvaDataCh1); // BAPST Mem leak
    free(prTempSound);
}

/*--------------------------------------------------------
        Definition of Private Functions
---------------------------------------------------------*/
/*
// roundedNbOfSamples
// rounded the number of sample in order to have an entier 
// sample number after the resampling process
*/
unsigned int AudioProc::roundedNbOfSamples(unsigned int nbOfSamples)
{
    unsigned int value=uiCommonDenom;
    while(value<nbOfSamples)
    {
        value+=uiCommonDenom;
    }
    return value;
}

/****************************************
    Function Name:vaFilterAndResample
    Description: This function Filters and Resamples the Data in prData,(!the 
                 values passed are modified) and returns the processd data
                 Initilise the dlyl components with the first value of the array
                 to avoid irregularities in the beginning of the file

    returns: the number of samples in the resampled data vector

    I/O: vaSoundTable  *prAudioData
*****************************************/

void AudioProc::vaFilterAndResample(vaSoundTable *prAudioData){

//---Highpassfilter definitions
    /*NSPIirDlyState dlylSt;
    NSPIirTapState tapSt;*/

    itpp::ARMA_Filter<vaSoundDataTyp, vaSoundDataTyp, vaSoundDataTyp> iirFilter; //A. Nicolet

    //---Resampling
    vaSoundDataTyp *pvaData;
    vaSoundDataTyp* pvaInitData;
    int iNbOfSteps, stepNo;

    int maxNbOfSteps=5;
    float fAmplifyFactor=1.0*vaParameters.getOutputFrequency()/outputFreq44KHz;
    float* tab_CutFreq=new float[maxNbOfSteps];
    int* tab_denominator=new int[maxNbOfSteps];
    int* tab_numerator=new int [maxNbOfSteps];
    float fRatio;
    unsigned int uiNewNbOfSamples =0;//BAPST initialization
    unsigned int uiNbOfSamples;
    unsigned int i,uiChannel;
    long uiNextSampFreq=prAudioData->rHeader.uiSampFreq;

    // gain in dB: 20*log10(10^(g/20))
    // 512 as a constant term relativ to the groove displacement
    double dGainFactor=(((float)vaScale10x)/vaParameters.getScaleFactor())/512;
    if(vaParameters.getRPM()==va78RPM)
        dGainFactor/=3;
    double dGain=pow(10, vaParameters.getAudioGain()/20)*dGainFactor;

    getIntermediateFilePath(wav_path);

    // check sample frequency
    ///////////
    //BAPST fabs
    if(fabs((prAudioData->rHeader.uiSampFreq) - (vaParameters.getTheoreticalLinesPerRing()*vaParameters.getRPM()/60.0))>1000)
    {       
        int newNbOfLines = 0;
        int nbOfLinesFromSampFreq=(int)(
                                prAudioData->rHeader.uiSampFreq*60/vaParameters.getRPM());
        int diff=abs(nbOfLinesFromSampFreq-vaParameters.getTheoreticalLinesPerRing());
        if(abs(nbOfLinesFromSampFreq-theoreticalSamplesPerRing50K)<diff)
        {   //  theoreticalSamplesPerRing50K
            diff=abs(nbOfLinesFromSampFreq-theoreticalSamplesPerRing50K);
            newNbOfLines=theoreticalSamplesPerRing50K;
        }       
        if(abs(nbOfLinesFromSampFreq-theoreticalSamplesPerRing65K)<diff)
        {   //  theoreticalSamplesPerRing65K
            diff=abs(nbOfLinesFromSampFreq-theoreticalSamplesPerRing65K);
            newNbOfLines=theoreticalSamplesPerRing65K;
        }       
        if(abs(nbOfLinesFromSampFreq-theoreticalSamplesPerRing130K)<diff)
        {   //  theoreticalSamplesPerRing130K
            diff=abs(nbOfLinesFromSampFreq-theoreticalSamplesPerRing130K);
            newNbOfLines=theoreticalSamplesPerRing130K;
        }
        vaLog.PrintMsgWithID(Warning_BadNbOfLinesInIniFile_16,
                    vaParameters.getTheoreticalLinesPerRing(), 
                    (int)(prAudioData->rHeader.uiSampFreq*60/vaParameters.getRPM()),
                    newNbOfLines);
        vaParameters.setTheoreticalLinesPerRing(newNbOfLines);
    }

    ///////////////
    // gaussian convolution
    unsigned int maskSize=10;
    double*  mask= new double[maskSize+1];  //BAPST memory leak !
    float sigma=maskSize/10;

    // gaussian convolution
    if(vaParameters.applyAudioGaussFilter())
    {
    delete[] mask; //BAPST
        maskSize=vaParameters.getAudioGaussFilterSize();
        mask= new double[maskSize+1];
        sigma=maskSize/5.0f;
        getGauss(maskSize, mask, sigma);
    }

    //Filter and Resample the Data of Channel 1
    vaLog.Print(vaInfo, "¦[    Filtering and Resampling                            ]¦\n");
    vaLog.Print(vaInfo, "¦  Processed SamplingFrequency %i Hz\n",prAudioData->rHeader.uiSampFreq);
    vaLog.Print(vaInfo, "¦  Final Low-pass Frequency %i Hz\n",vaParameters.getLowPassFreq());

    InitResampleFilter(tab_CutFreq, tab_numerator, tab_denominator, &iNbOfSteps, &uiCommonDenom);

    //InitHighPassFilter(&dlylSt,&tapSt);
    //InitHighPassFilter(&iirSt, iirFilter);
    InitHighPassFilter(iirFilter);

    for(uiChannel=1; uiChannel<= prAudioData->rHeader.uiNbOfChannels;uiChannel++)
    {
        uiNbOfSamples=prAudioData->rHeader.uiNbOfSamples;
        
        if(uiChannel==1)
            pvaData=prAudioData->pvaDataCh1;
        else
            pvaData=prAudioData->pvaDataCh2;

        if(vaParameters.applyAudioGaussFilter())
        {
            // Gaussian convolution
            Convolution(mask, maskSize, pvaData, uiNbOfSamples);
        }
        //------Highpassfilter IIR removes spiral and  bad-centering effects        
        // high-Pass Filter with spiral removal (.....-i*deltaValue)
        vaSoundDataTyp deltaValue=(pvaData[uiNbOfSamples-1]-pvaData[0])/uiNbOfSamples;
        if(deltaValue<-100||deltaValue>100)
        {
            vaLog.PrintMsgWithID(Error_BadValueForSpiralID_185, deltaValue, pvaData[0], pvaData[uiNbOfSamples-1]);
            exit(EXIT_FAILURE);
        }

    //------Resample, including low pass filter
    // Low-Pass is applied with Hamming window, multiple times for antialiasing 

        uiNewNbOfSamples=roundedNbOfSamples(uiNbOfSamples);
        uiPPMC=uiNewNbOfSamples/uiCommonDenom;
        if(uiNewNbOfSamples!=uiPPMC*uiCommonDenom)
            vaLog.PrintMsgWithID(Error_BadResamplingRatesID_186, uiPPMC, uiCommonDenom, uiNewNbOfSamples);

        if((pvaInitData=(vaSoundDataTyp*)malloc(uiNewNbOfSamples*sizeof(vaSoundDataTyp)))==NULL)
        {
            vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "init data for resampling in AudioFilters");
            exit(EXIT_FAILURE);
        }

        double dInitVal=pvaData[0]-(pvaData[1]-pvaData[0]);
        for(i=0;i<uiNbOfSamples;i++){
        	pvaInitData[i]=dGain*iirFilter.operator ()(pvaData[i]-dInitVal-i*deltaValue);
		}


        // if necessary: fill the remaining samples with the last available sample
        for(i=uiNbOfSamples; i<uiNewNbOfSamples; i++)
        {
            pvaInitData[i]=pvaInitData[uiNbOfSamples-1];
        }

        char tmpFileName[vaPATHLENGTH+vaNAMELENGTH];
        getTempFileName(tmpFileName, 0);
        writeTmpFile(pvaInitData, uiNewNbOfSamples, tmpFileName, prAudioData->rHeader.uiSampFreq);
        
        free(pvaInitData);

        uiNbOfSamples=uiNewNbOfSamples;
    
        // initialisation before resampling
        fAmplifyFactor=1.0*vaParameters.getOutputFrequency()/outputFreq44KHz;
        uiNextSampFreq=prAudioData->rHeader.uiSampFreq;

        // multi-rate resampling filter (including low-pass)
        for(stepNo=0; stepNo< iNbOfSteps; stepNo++)
        {
            // define the amplify factor to compensate the downsampling
            fAmplifyFactor*=tab_denominator[stepNo];
            fRatio=(float)tab_numerator[stepNo]/tab_denominator[stepNo];
            vaLog.Print(vaDebug,"Resampling  with ratio: %f and cutFreq %f\n", 
                                fRatio, tab_CutFreq[stepNo]);   //  DEBUG!!!!


            //get the filter coefficients
			//A. Nicolet:
			//the cutoff frequency is 2 times too small, there is a difference
            //in the cutoff definition into ITPP and into NSP (Intel old library)
            itpp::Vec<vaSoundDataTyp>* coeff = new itpp::Vec<vaSoundDataTyp>();
            Resampler::calculateFilterCoef(iLpassOrder + 1, tab_CutFreq[stepNo] * 2, *coeff);

            uiNewNbOfSamples=uiNbOfSamples*tab_numerator[stepNo]/tab_denominator[stepNo];
            uiNextSampFreq=uiNextSampFreq*tab_numerator[stepNo]/tab_denominator[stepNo];
            resample(stepNo, uiNbOfSamples, uiNextSampFreq, uiNewNbOfSamples, 
                        stepNo==iNbOfSteps-1, (int)(fAmplifyFactor),
                        tab_numerator[stepNo], tab_denominator[stepNo], *coeff);
            uiNbOfSamples=uiNewNbOfSamples;

            //delete the coefficients
            delete coeff;

        }

        // in case of upsampling: reallocate memory to have enough space
        if(uiNewNbOfSamples>prAudioData->rHeader.uiNbOfSamples)
        {
            if(uiChannel==1)
            {
       /*
        if (prAudioData->pvaDataCh1==NULL) {  //BAPST
          printf("ooooh\n"); fflush(stdout);
          prAudioData->pvaDataCh1=(vaSoundDataTyp*)
                 malloc(uiNewNbOfSamples*sizeof(vaSoundDataTyp));
        } else
        */		delete [] prAudioData->pvaDataCh1;
				prAudioData->pvaDataCh1=(vaSoundDataTyp*) (new vaSoundDataTyp[uiNewNbOfSamples]);
                if(prAudioData->pvaDataCh1==NULL)
                    {
                        vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "final wav for channel 1");
                        exit(EXIT_FAILURE);
                    }
            	/*
                if((prAudioData->pvaDataCh1=(vaSoundDataTyp*)
                    realloc(prAudioData->pvaDataCh1, uiNewNbOfSamples*sizeof(vaSoundDataTyp)))==NULL)
                    {
                        vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "final wav for channel 1");
                        exit(EXIT_FAILURE);
                    }
                 */  // BAPST: realloc on something allocated with new[]
                // TODO: BAPST: unfortunately, this piece of memory is allocated
                //              with realloc in the "non-cracked" processing
                //              and with new[] in the "cracked" processing
                //              To be changed to be consistent !
                pvaData=prAudioData->pvaDataCh1;
            }
            else
            {
                if((prAudioData->pvaDataCh2=(vaSoundDataTyp*)
                    realloc(prAudioData->pvaDataCh2, uiNewNbOfSamples*sizeof(vaSoundDataTyp)))==NULL)
                    {
                        vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "final wav for channel 2");
                        exit(EXIT_FAILURE);
                    }
                pvaData=prAudioData->pvaDataCh2;
            }
        }

        getTempFileName(tmpFileName, iNbOfSteps);
        // read resampled data file and put it in pvaData
        readOneChannelWav(pvaData, uiNewNbOfSamples, tmpFileName);

    //------ optional equlization (RIAA, ...)
        if(vaParameters.equalizeSoundOutput()==vaRIAA 
            || vaParameters.equalizeSoundOutput()==vaUserDefinedEq){
            Equalize(pvaData, uiNbOfSamples, vaParameters.getOutputFrequency(), vaParameters.getLowBassTurnover(), 
                    vaParameters.getBassTurnover(), vaParameters.getTrebleTurnover());
        }
        else if(vaParameters.equalizeSoundOutput()==vaFlatVelocity)
            EqualizeToFlatVelocity(pvaData, uiNbOfSamples);
    }
    pvaData=NULL;
    delete[] tab_CutFreq;
    delete[] tab_denominator;
    delete[] tab_numerator;
    delete[] mask; //BAPST
  
    prAudioData->rHeader.uiNbOfSamples=uiNewNbOfSamples;
    prAudioData->rHeader.uiSampFreq = vaParameters.getOutputFrequency();
}

void AudioProc::resample(int stepNo, unsigned int uiNbOfSamples,
                         unsigned int uiNextSampFreq, unsigned int uiNextNbOfSamples, 
                         bool bAmplify, int iAmplifyFactor,
                         int upFact, int downFact, const itpp::Vec<vaSoundDataTyp> coeff)
{
    iInputNbSamples=uiNbOfSamples/uiPPMC;
    iOutputNbSamples=uiNextNbOfSamples/uiPPMC;

    if(iInputNbSamples*uiPPMC!=uiNbOfSamples ||
        iOutputNbSamples*uiPPMC!=uiNextNbOfSamples)
    {
        // should never happend if the up and down sampling parameters
        // are correctly set in file AudioFilters.cpp
        vaLog.Print(vaDebug, "ERROR: Wrong number of samples at step %i\n", stepNo);
        vaLog.Print(vaDebug, "      iOutputNbSamples: %i, uiNextNbOfSamples: %i, uiPPMC:%i\n",
                        iOutputNbSamples, uiNextNbOfSamples, uiPPMC);
        vaLog.Print(vaDebug, "      iInputNbSamples: %i, uiNbOfSamples: %i, uiPPMC:%i\n",
                        iInputNbSamples, uiNbOfSamples, uiPPMC);
    }

    openCurrentTmpFiles(stepNo, uiNextSampFreq, uiNextNbOfSamples);

    if(((pdInBuffer=(vaSoundDataTyp*)
            realloc(pdInBuffer, iInputNbSamples*sizeof(vaSoundDataTyp)))==NULL) ||
        ((pdOutBuffer=(vaSoundDataTyp*)
            realloc(pdOutBuffer, iOutputNbSamples*sizeof(vaSoundDataTyp)))==NULL))
    {
        vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, "in and out buffers in AudioProc");
        exit(EXIT_FAILURE);
    }

    for(unsigned int i=0; i< uiPPMC; i++)
    {
        getNextSubTable();

        //the first time, the delay of the FIR filtering needs to appear, after, not anymore
        static bool first = true;
        bool removeDelay = true;
        if(first){
        	first = false;
        	removeDelay = false;
        }

        itpp::Vec<vaSoundDataTyp>* yn = new itpp::Vec<vaSoundDataTyp>();
		Resampler::performResampling(pdInBuffer, iInputNbSamples, coeff,
				upFact, downFact, iLpassOrder + 1, removeDelay, *yn);


		//copy the calculated samples into the VisualAudio buffer
		int ynLength = (*yn).length();
		for(int i = 0; i < ynLength; i++){
			pdOutBuffer[i] = (*yn)[i];
		}

		//free the memory
		delete yn;


        // amplify to compensate the downsampling
        if(bAmplify)
        {
            for(int j=0;j< iOutputNbSamples;j++)
                pdOutBuffer[j]*=iAmplifyFactor;
        }
        writeNextSubTable();
    }
    closeCurrentTmpFiles();
}

/////////////////////////////////////////////////////
// tmp wav file handling for resampling
// use of bin files with double => 32 bits precision
/////////////////////////////////////////////////////

void AudioProc::openCurrentTmpFiles(int stepNo, unsigned int uiNextSampFreq, 
                                    unsigned int uiNextNbOfSamples)
{
    char pcInputFileName[vaPATHLENGTH+vaNAMELENGTH];
    char pcOutputFileName[vaPATHLENGTH+vaNAMELENGTH];
    SF_INFO     outputSfInfo;

    getTempFileName(pcInputFileName, stepNo);
    getTempFileName(pcOutputFileName, stepNo+1);

    vaLog.Print(vaDebug, "saving tmp file %s resampled at %i Hz.\n", 
                                pcOutputFileName, uiNextSampFreq);
    // input file
    if((inputTmpFile = fopen(pcInputFileName, "rb" )) != NULL )
    {
        fread(&outputSfInfo, sizeof(SF_INFO), 1, inputTmpFile);
        if(!sf_format_check (&outputSfInfo))
            vaLog.PrintMsgWithID(Error_WavHeaderID_182, pcInputFileName);
    }
    else
    {
        vaLog.PrintMsgWithID(Error_OpeningFileID_102, pcInputFileName);
        exit(EXIT_FAILURE);
    }

    // output file 
    outputSfInfo=getSfInfo(uiNextNbOfSamples, uiNextSampFreq, 1);
    if(!sf_format_check (&outputSfInfo))
        vaLog.PrintMsgWithID(Error_WavHeaderID_182,  pcOutputFileName);

    if( (outputTmpFile = fopen(pcOutputFileName, "wb" )) != NULL )
    {
        fwrite(&outputSfInfo, sizeof(SF_INFO), 1, outputTmpFile);
    }
    else
    {
        vaLog.PrintMsgWithID(Error_OpeningFileID_102, pcOutputFileName);
        exit(EXIT_FAILURE);
    }
    //delete[] pcInputFileName; delete[] pcOutputFileName;
}

void AudioProc::getNextSubTable()
{
    size_t numRead = fread(pdInBuffer, sizeof(vaSoundDataTyp), iInputNbSamples, inputTmpFile);
    if(numRead!=(unsigned)iInputNbSamples)
    {
        vaLog.PrintMsgWithID(Error_ReadingFileID_106, "tmp sound file for resampling");
        vaLog.Print(vaDebug,
                    "AudioProc::getNextSubTable: read %i samples read instead of %i\n", 
                    numRead, iInputNbSamples);
    }
}

void AudioProc::writeNextSubTable()
{
    size_t numWritten;
    numWritten = fwrite( pdOutBuffer, sizeof(vaSoundDataTyp), iOutputNbSamples, outputTmpFile);
    if(numWritten!=(unsigned)iOutputNbSamples)
    {   
        vaLog.PrintMsgWithID(Error_WritingFileID_105, "tmp sound file for resampling");
        vaLog.Print(vaDebug, "AudioProc::writeNextSubTable: %i samples written instead of %i. Check if the harddisk is full.\n", 
            numWritten, iOutputNbSamples);
    }
}

void AudioProc::closeCurrentTmpFiles()
{
    if(fclose(inputTmpFile)!=0)
        vaLog.PrintMsgWithID(Error_ClosingFileID_103, "tmp input Wav File");

    if(fclose(outputTmpFile)!=0)
        vaLog.PrintMsgWithID(Error_ClosingFileID_103,"output Wav File");
}

void AudioProc::getTempFileName(char* tmpFileName, int tmpNo)
{
    char pcSeqNum[vaCHARNUMLENGTH];

    getIntermediateFileName(tmpFileName);

    strcpy(tmpFileName,wav_path);
    strcat(tmpFileName, vaTMPFILENAME);
    _itoa(tmpNo,pcSeqNum,10);
    strcat(tmpFileName,pcSeqNum);
    strcat(tmpFileName,".tmp");
}

void AudioProc::writeTmpFile(vaSoundDataTyp* pdOutArray, unsigned int uiNewNbOfSamples, 
                               char *tmpFileName, unsigned int uiNewSampFreq)
{
    // output file 
    SF_INFO outputSfInfo=getSfInfo(uiNewNbOfSamples, uiNewSampFreq, 1);

    if(!sf_format_check (&outputSfInfo))
        vaLog.PrintMsgWithID(Error_WavHeaderID_182, tmpFileName);
    if( (outputTmpFile = fopen(tmpFileName, "wb" )) != NULL )
    {
        fwrite(&outputSfInfo, sizeof(SF_INFO), 1, outputTmpFile);
    }
    else
    {
        vaLog.PrintMsgWithID(Error_OpeningFileID_102, tmpFileName);
        exit(EXIT_FAILURE);
    }

    // write data
    size_t numWritten;
    numWritten = fwrite(pdOutArray, sizeof(vaSoundDataTyp), uiNewNbOfSamples, outputTmpFile);
    if(numWritten!=uiNewNbOfSamples)
    {
        vaLog.PrintMsgWithID(Error_WritingFileID_105, "tmp sound file for resampling");
        vaLog.Print(vaDebug, "AudioProc::writeTmpFile: %i samples written instead of %i. Check if the harddisk is full.\n", 
            numWritten, uiNewNbOfSamples);
    }
    if(fclose(outputTmpFile)!=0)
        vaLog.PrintMsgWithID(Error_ClosingFileID_103, tmpFileName);
}

void AudioProc::readOneChannelWav(double* outputArray, large_index_t nb_val,
                                  char *file_name)
{
    SF_INFO sfInfo;
    // input file
    if((inputTmpFile = fopen(file_name, "rb" )) != NULL )
    {
        fread(&sfInfo, sizeof(SF_INFO), 1, inputTmpFile);
        if(!sf_format_check (&sfInfo))
            vaLog.PrintMsgWithID(Error_WavHeaderID_182, file_name);
    }
    else
    {
        vaLog.PrintMsgWithID(Error_OpeningFileID_102, file_name);
        exit(EXIT_FAILURE);
    }
    
    size_t numRead = fread(outputArray, sizeof(vaSoundDataTyp), nb_val, inputTmpFile);
    if(numRead!=(unsigned)nb_val)
    {
        vaLog.PrintMsgWithID(Error_ReadingFileID_106, "tmp sound file for ling");
        vaLog.Print(vaDebug, 
                    "AudioProc::getNextSubTable: read %i samples read instead of %i\n", 
                    numRead, iInputNbSamples);
    }
    if(fclose(inputTmpFile)!=0)
        vaLog.PrintMsgWithID(Error_ClosingFileID_103, file_name);
}
