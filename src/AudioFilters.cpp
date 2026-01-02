/*-------------------------------------------------------
	AudioFilters.h

	Sylvain Stotzer
	Version 1.0
	created: 03.01.03, Fribourg
	last modified: 08.05.2010, by A. Nicolet, EIA-FR


  implementation of:
  - highpass filters
  - resampling
  - equalizazion for 
			1) flat equalization
			2) RIAA de-emphasis
			3) user defined de-emphasis

  The high-pass filters are defined using Matlab:
	High Pass IIR, Elliptic method

	Fs depends on the sampling frequency
	Fs = Fe * Fd
	ou Fd = tour/min
	Ex: Fs = 100000 * 33/60 = 55000 Hz

	Definition of 8 filters, for:
	- 33 rpm and 78 rpm
	- 4 sampling speeds: 25'000, 50'000, 100'000, 200'000 samples/lap
---------------------------------------------------------*/

#include "AudioProc.h"


//	Fs = 13750		(33t, 25'000)
//  FStop= 1Hz FPass=80Hz AStop=80dB, APass=1dB
static const int iHpassOrder_13750=2;
static double HpassCoeff_13750 [2*(iHpassOrder_13750+1)] = {
     0.8750602890848,   -1.750120459475,   0.8750602890848,
                   1,   -1.963072355281,   0.9642626834606};

//	Fs = 27500		(33t, 50'000)
//  FStop= 1Hz FPass=80Hz AStop=80dB, APass=1dB
static const int iHpassOrder_27500=2;
static double HpassCoeff_27500 [2*(iHpassOrder_27500+1)] = {
     0.8831483820238,   -1.766296734105,   0.8831483820238,
                   1,   -1.981667407036,    0.981967689438};
//	Fs = 55000	(33t, 100'000)
//  FStop= 1Hz FPass=80Hz AStop=80dB, APass=1dB
static const int iHpassOrder_55000 = 2;
double HpassCoeff_55000 [2*(iHpassOrder_55000+1)] = {
      0.887197969815,    -1.77439593211,    0.887197969815,
                   1,   -1.990867279445,   0.9909426911247};

//	Fs = 110000	(33t, 200'000)
//  FStop= 1Hz FPass=80Hz AStop=80dB, APass=1dB
static const int iHpassOrder_110000 = 2;
double HpassCoeff_110000 [2*(iHpassOrder_110000+1)] = {
     0.8892240465244,   -1.778448091165,   0.8892240465244,
                   1,   -1.995442131473,   0.9954610272502};

//	Fs = 32500		(78t, 25'000)
//  FStop= 1Hz FPass=80Hz AStop=80dB, APass=1dB
static const int iHpassOrder_32500 = 2;
double HpassCoeff_32500 [2*(iHpassOrder_32500+1)] = {
     0.8843940345855,   -1.768788047703,   0.8843940345855,
	1,   -1.984505195849,   0.9847204907808};

//	Fs = 65000		(78t, 50'000)
//  FStop= 20Hz FPass=60Hz AStop=80dB, APass=1dB
static const int iHpassOrder_65000 = 5;
double HpassCoeff_65000 [2*(iHpassOrder_65000+1)] = {
     0.9871020310238,   -4.935503303375,    9.870999755014,   -9.870999755014,
      4.935503303375,  -0.9871020310238,
                   1,   -4.974078267539,    9.896559018877,   -9.845205024645,
       4.89704607056,  -0.9743217972042};

//	 Fs = 130000	(78t, 100'000)
//	 FStop=40Hz, FPass=100Hz, AStop = 80 dB, APass = 1 dB
static const int iHpassOrder_130000 = 5;
double HpassCoeff_130000 [2*(iHpassOrder_130000+1)] = {
	0.9892367226958,    -4.94617884504,    9.892352921645,   -9.892352921645,
       4.94617884504,  -0.9892367226958,
    1,   -4.978386039742,    9.913714903852,   -9.870827067197,
				   4.914053585538,  -0.9785553824318};

//	 Fs = 260'000	(78t, 200'000)
//	 FStop=1Hz, FPass=40Hz, AStop=80dB, APass = 80 dB
static const int iHpassOrder_260000 = 3;
double HpassCoeff_260000 [2*(iHpassOrder_260000+1)] = {
 0.9987835379095,   -2.996350612417,    2.996350612417,  -0.9987835379095,
	 1,   -2.997566136317,    2.995134151244,  -0.9975680130916};

//	 Fs = 18'750	(45, 25'000)
//	 FStop=1Hz, FPass=80Hz, AStop=80dB, APass = 1 dB
static const int iHpassOrder_18750 = 2;
double HpassCoeff_18750 [2*(iHpassOrder_18750+1)] = {
	1,  -1.9999999270621553,  1.0000000000000009 ,
	1,  -1.9730216368443312,  0.97366485682650783};

//	 Fs = 37'500	(45, 50'000)
//	 FStop=1Hz, FPass=80Hz, AStop=80dB, APass = 1 dB
static const int iHpassOrder_37500 = 2;
double HpassCoeff_37500 [2*(iHpassOrder_37500+1)] = {
	 1,  -1.9999999817671767,  1.0000000000000002,  
	 1,  -1.9865822676168647,  0.98674414349372341};

//	 Fs = 75'000	(45, 100'000)
//	 FStop=1Hz, FPass=80Hz, AStop=80dB, APass = 1 dB
static const int iHpassOrder_75000 = 2;
double HpassCoeff_75000 [2*(iHpassOrder_75000+1)] = {
	1,  -1.999999995441897,	  1.0000000000000004, 
	1,  -1.9933093020571491,  0.99334990591110894};

//	 Fs = 150'000	(45, 200'000)
//	 FStop=1Hz, FPass=80Hz, AStop=80dB, APass = 1 dB
static const int iHpassOrder_150000 = 2;
double HpassCoeff_150000 [2*(iHpassOrder_150000+1)] = {
	1,  -1.9999999988604804,  0.99999999999999989,  
	1,  -1.996659231828342,  0.99666939971664881};

// derivative filter
// Discrete-Time FIR Filter (real)    
// Filter Structure  : Direct-Form FIR
// Filter Length     : 11             
// Stable            : Yes            
// Linear Phase      : Yes (Type 3)   
// freq vector: [0 .8 .99 1]

static const int iDerivCoeff = 5;
double DerivCoefficients [2*(iDerivCoeff+1)] = {
 0.014458969366200379,-0.044491499175380027, 0.08432210535474155,
-0.1635430650195161, 0.37927530944090748, 0,-0.37927530944090748, 
0.1635430650195161,-0.08432210535474155, 0.044491499175380027, -0.014458969366200379};

////////////////////////////////////////

// initDelayComponents: initilise the delay components with the first value of the array
// to avoid irregularities in the beginning of the file
// 
// No more used, in order to call the InitHighPassFilter method only one time
// otherwise the coefficients are changed...

//Commented by. A. Nicolet - Dead code?!
/*
void AudioProc::initDelayComponents(double* dlyl, int iArrayLength, 
							vaSoundDataTyp firstData, 
							NSPIirTapState *tapStPtr, 
							NSPIirDlyState *dlylStPtr)
{
	double * oldDlyl= new double[iArrayLength];
	double diff=0;
	for(int k=0;k<iArrayLength;k++){
			oldDlyl[k]=0;
		}
	
	unsigned int i=0;
	do {
		for(unsigned int j=0;j<1000;j++){
			nspdIirl(tapStPtr, dlylStPtr,firstData);
		}
		diff=0;
		for(int k=0;k<iArrayLength;k++){
			diff += fabs(oldDlyl[k] - dlyl[k]);
			oldDlyl[k]=dlyl[k];
		}
		i++;
	}while (i<30 && diff>1);
}
*/

void AudioProc::InitHighPassFilter(itpp::ARMA_Filter<vaSoundDataTyp, vaSoundDataTyp, vaSoundDataTyp> & iirFilter)
{

	int iFilterOrder;

	if(vaParameters.getRPM()==va33RPM)
	{
		switch(vaParameters.getTheoreticalLinesPerRing())
		{
		case 25000:
			//	 Fs = 13750		(33t, 25'000)
			iFilterOrder = iHpassOrder_13750;

			{
				itpp::Vec<vaSoundDataTyp> coeffA(HpassCoeff_13750, iFilterOrder + 1);
				itpp::Vec<vaSoundDataTyp> coeffB(HpassCoeff_13750 + iFilterOrder + 1, iFilterOrder + 1);
				iirFilter.set_coeffs(coeffA, coeffB);
			}


			break;
		case theoreticalSamplesPerRing65K:
		case theoreticalSamplesPerRing50K:
			//	 Fs = 27500	(33t, 50'000)
			iFilterOrder = iHpassOrder_27500;

			{
				itpp::Vec<vaSoundDataTyp> coeffA(HpassCoeff_27500, iFilterOrder + 1);
				itpp::Vec<vaSoundDataTyp> coeffB(HpassCoeff_27500 + iFilterOrder + 1, iFilterOrder + 1);
				iirFilter.set_coeffs(coeffA, coeffB);
			}

			break;
		case theoreticalSamplesPerRing130K:
		case 100000:
			//	 Fs = 55000	(33t, 100'000)
			iFilterOrder = iHpassOrder_55000;

			{
				itpp::Vec<vaSoundDataTyp> coeffA(HpassCoeff_55000, iFilterOrder + 1);
				itpp::Vec<vaSoundDataTyp> coeffB(HpassCoeff_55000 + iFilterOrder + 1, iFilterOrder + 1);
				iirFilter.set_coeffs(coeffA, coeffB);
			}
			break;
		case 200000:
			//	 Fs = 110000	(33t, 200'000)
			iFilterOrder = iHpassOrder_110000;

			{
				itpp::Vec<vaSoundDataTyp> coeffA(HpassCoeff_110000, iFilterOrder + 1);
				itpp::Vec<vaSoundDataTyp> coeffB(HpassCoeff_110000 + iFilterOrder + 1, iFilterOrder + 1);
				iirFilter.set_coeffs(coeffA, coeffB);
			}
			break;
		default:
			vaLog.PrintMsgWithID(Error_UnkonwLinesPerRingRateID_180, 
						vaParameters.getTheoreticalLinesPerRing());
			iFilterOrder = iHpassOrder_55000;

			{
				itpp::Vec<vaSoundDataTyp> coeffA(HpassCoeff_55000, iFilterOrder + 1);
				itpp::Vec<vaSoundDataTyp> coeffB(HpassCoeff_55000 + iFilterOrder + 1, iFilterOrder + 1);
				iirFilter.set_coeffs(coeffA, coeffB);
			}
			break;
		}
	}
	else
	{
		// 78t
		switch(vaParameters.getTheoreticalLinesPerRing())
		{
		case 25000:
			//	 Fs = 32'500	(78t, 25'000)
			iFilterOrder = iHpassOrder_32500;

			{
				itpp::Vec<vaSoundDataTyp> coeffA(HpassCoeff_32500, iFilterOrder + 1);
				itpp::Vec<vaSoundDataTyp> coeffB(HpassCoeff_32500 + iFilterOrder + 1, iFilterOrder + 1);
				iirFilter.set_coeffs(coeffA, coeffB);
			}

			break;
		case theoreticalSamplesPerRing65K:
		case theoreticalSamplesPerRing50K:
			//	 Fs = 65'000	(78t, 50'000)
			iFilterOrder = iHpassOrder_65000;

			{
				itpp::Vec<vaSoundDataTyp> coeffA(HpassCoeff_65000, iFilterOrder + 1);
				itpp::Vec<vaSoundDataTyp> coeffB(HpassCoeff_65000 + iFilterOrder + 1, iFilterOrder + 1);
				iirFilter.set_coeffs(coeffA, coeffB);
			}


			break;
		case theoreticalSamplesPerRing130K:
		case 100000:
			//	 Fs = 130'000	(78t, 100'000)
			iFilterOrder = iHpassOrder_130000;

			{
				itpp::Vec<vaSoundDataTyp> coeffA(HpassCoeff_130000, iFilterOrder + 1);
				itpp::Vec<vaSoundDataTyp> coeffB(HpassCoeff_130000 + iFilterOrder + 1, iFilterOrder + 1);
				iirFilter.set_coeffs(coeffA, coeffB);
			}
			break;
		case 200000:
			//	 Fs = 260'000	(78t, 200'000)
			iFilterOrder = iHpassOrder_260000;

			{
				itpp::Vec<vaSoundDataTyp> coeffA(HpassCoeff_260000, iFilterOrder + 1);
				itpp::Vec<vaSoundDataTyp> coeffB(HpassCoeff_260000 + iFilterOrder + 1, iFilterOrder + 1);
				iirFilter.set_coeffs(coeffA, coeffB);
			}
			break;
		default:
			vaLog.PrintMsgWithID(Error_UnkonwLinesPerRingRateID_180,
						vaParameters.getTheoreticalLinesPerRing());
			iFilterOrder = iHpassOrder_65000;
			{
				itpp::Vec<vaSoundDataTyp> coeffA(HpassCoeff_65000, iFilterOrder + 1);
				itpp::Vec<vaSoundDataTyp> coeffB(HpassCoeff_65000 + iFilterOrder + 1, iFilterOrder + 1);
				iirFilter.set_coeffs(coeffA, coeffB);
			}
			break;
		}
	}
	/*delete[] dlyl;
  dlyl = new double[iFilterOrder];*/   // BAPST mem leak (40 bytes) !
	//nspdIirlInitDlyl(tapStPtr, dlyl, dlylStPtr);	
//	initDelayComponents(dlyl, iFilterOrder, firstData, tapStPtr, dlylStPtr);
}

void AudioProc::InitResampleFilter(float* tab_CutFreq, int* tab_numerator, int* tab_denominator, int *iNbOfSteps, unsigned int *uiCommonDenom)
{
	// These factors have been determined with the "factor" command from Matlab
	// uiCommonDenom represents the common denominator  used to get an entire number of samples
	int iMinLinesPerRing, i, iScanningSpeedFactor, iFreqFactor=1;

	if(vaParameters.getTheoreticalLinesPerRing()==theoreticalSamplesPerRing50K)
		iMinLinesPerRing=theoreticalSamplesPerRing25K;
	else
		iMinLinesPerRing=theoreticalSamplesPerRing65K;
	iScanningSpeedFactor=vaParameters.getTheoreticalLinesPerRing()/iMinLinesPerRing;

	if(vaParameters.getOutputFrequency()==outputFreq44KHz)
	{ 
		if(vaParameters.getTheoreticalLinesPerRing()==theoreticalSamplesPerRing50K)
		{	//theoreticalSamplesPerRing50K
			iMinLinesPerRing=25000;		
			if(vaParameters.getRPM()==va33RPM)
			{	// 33 rpm
				// passage de 25000 samples/tour a 79380 samples/tour pour 44,1 Hz
				// should be up: 8, down: 5
				// ... but it doesn't work...
				*iNbOfSteps=4;
				tab_numerator[0]=9;
				tab_denominator[0]=5;
				tab_numerator[1]=9;
				tab_denominator[1]=5;
				tab_numerator[2]=7;
				tab_denominator[2]=10;
				tab_numerator[3]=7;
				tab_denominator[3]=5*iScanningSpeedFactor;
			}
			else if(vaParameters.getRPM()==va45RPM)
			{	// 45 rpm
				// passage de 25000 samples/tour a 58800 samples/tour pour 44,1 Hz
				*iNbOfSteps=3;
				tab_numerator[0]=7;
				tab_denominator[0]=5;
				tab_numerator[1]=6;
				tab_denominator[1]=5;
				tab_numerator[2]=7;
				tab_denominator[2]=5*iScanningSpeedFactor;
			}
			else //if(vaParameters.getRPM()==va78RPM)
			{	// 78 rpm
				// passage de 25000 samples/tour a 33800 samples/tour pour 44,1 Hz
				*iNbOfSteps=3;
				tab_numerator[0]=13;
				tab_denominator[0]=5;
				tab_numerator[1]=13;
				tab_denominator[1]=5;
				tab_numerator[2]=1;
				tab_denominator[2]=5*iScanningSpeedFactor;
			}
		}
		else
		{	// theoreticalSamplesPerRing65K or theoreticalSamplesPerRing130K
			if(vaParameters.getRPM()==va33RPM)
			{	// 33 rpm
				// passage de 65536 samples/tour a 79380 samples/tour pour 44,1 Hz
				*iNbOfSteps=5;
				tab_numerator[0]=7;
				tab_denominator[0]=4;
				tab_numerator[1]=7;
				tab_denominator[1]=4;
				tab_numerator[2]=15;
				tab_denominator[2]=16;
				tab_numerator[3]=9;
				tab_denominator[3]=16;
				tab_numerator[4]=3;
				tab_denominator[4]=4*iScanningSpeedFactor;
			}
			else if(vaParameters.getRPM()==va45RPM)
			{	// 45 rpm
				// passage de 65536 samples/tour a 58800 samples/tour pour 44,1 Hz
				*iNbOfSteps=5;
				tab_numerator[0]=5;
				tab_denominator[0]=4;
				tab_numerator[1]=5;
				tab_denominator[1]=4;
				tab_numerator[2]=3;
				tab_denominator[2]=4*iScanningSpeedFactor;
				tab_numerator[3]=7;
				tab_denominator[3]=8;
				tab_numerator[4]=7;
				tab_denominator[4]=8;
			}
			else //if(vaParameters.getRPM()==va78RPM)
			{	// 78 rpm
				// passage de 65536 samples/tour a 33792 samples/tour pour 44,1 Hz
				*iNbOfSteps=2;
				tab_numerator[0]=3;
				tab_denominator[0]=4*iScanningSpeedFactor;
				tab_numerator[1]=11;
				tab_denominator[1]=16;
			}
		}
	}
	else	//	outputFreq48KHz or outputFreq96KHz
	{ 
		// iFreqFactor is between 1 and 2 and adapts the sampling freq 
		// according to the desired output freq: 48 or 96KHz
		iFreqFactor=(vaParameters.getOutputFrequency()/outputFreq48KHz);

		if(vaParameters.getTheoreticalLinesPerRing()==theoreticalSamplesPerRing50K)
		{	//theoreticalSamplesPerRing50K
			iMinLinesPerRing=25000;		
			if(vaParameters.getRPM()==va33RPM)
			{	// 33 rpm
				// passage de 25000 samples/tour a 86400 samples/tour pour 48 Hz
				*iNbOfSteps=3;
				tab_numerator[0]=12;
				tab_denominator[0]=5;
				tab_numerator[1]=9*iFreqFactor;
				tab_denominator[1]=5;
				tab_numerator[2]=4;
				tab_denominator[2]=5*iScanningSpeedFactor;
			}
			else if(vaParameters.getRPM()==va45RPM)
			{	// 45 rpm
				// passage de 25000 samples/tour a 64000 samples/tour pour 48 Hz
				*iNbOfSteps=2;
				tab_numerator[0]=8*iFreqFactor;
				tab_denominator[0]=5;
				tab_numerator[1]=8;
				tab_denominator[1]=5*iScanningSpeedFactor;
			}
			else
			{	// 78 rpm
				// passage de 25000 samples/tour a 36800 samples/tour pour 48 Hz
				*iNbOfSteps=3;
				tab_numerator[0]=23;
				tab_denominator[0]=5*iScanningSpeedFactor;
				tab_numerator[1]=4;
				tab_denominator[1]=5;
				tab_numerator[2]=2*iFreqFactor;
				tab_denominator[2]=5;
			}
		}
		else
		{	// theoreticalSamplesPerRing65K or theoreticalSamplesPerRing130K
			if(vaParameters.getRPM()==va33RPM)
			{	// 33 rpm
				// passage de 65536 samples/tour a 86400 samples/tour pour 48 Hz
				*iNbOfSteps=4;
				tab_numerator[0]=5;
				tab_denominator[0]=4;
				tab_numerator[1]=5;
				tab_denominator[1]=4;
				tab_numerator[2]=9;
				tab_denominator[2]=8;
				tab_numerator[3]=3*iFreqFactor;
				tab_denominator[3]=4*iScanningSpeedFactor;
			}
			else if(vaParameters.getRPM()==va45RPM)
			{	// 45 rpm
				// passage de 65536 samples/tour a 64000 samples/tour pour 48 Hz
				*iNbOfSteps=3;
				tab_numerator[0]=5;
				tab_denominator[0]=4;
				tab_numerator[1]=5;
				tab_denominator[1]=4;
				tab_numerator[2]=5*iFreqFactor;
				tab_denominator[2]=8*iScanningSpeedFactor;
			}
			else
			{	// 78 rpm
				// passage de 65536 samples/tour a 36800 samples/tour pour 48 Hz
				*iNbOfSteps=3;
				tab_numerator[0]=23;
				tab_denominator[0]=16;
				tab_numerator[1]=5*iFreqFactor;
				tab_denominator[1]=8;
				tab_numerator[2]=5;
				tab_denominator[2]=8*iScanningSpeedFactor;
			}
		}
	}

	tab_CutFreq[0]=vaParameters.getLowPassFreq()*60.0
			/(vaParameters.getTheoreticalLinesPerRing()*vaParameters.getRPM()*tab_numerator[0]);

	*uiCommonDenom=tab_denominator[0];
	for(i=1; i<*iNbOfSteps; i++)
	{
		// keep tab_numerator and tab_denominator eachother primes
		if(tab_numerator[i]%2==0 && tab_denominator[i]%2==0)
		{
			tab_numerator[i]/=2;
			tab_denominator[i]/=2;
		}
		
		// common denominator
		*uiCommonDenom*=tab_denominator[i];
		
		// cut frequencies for the low-pass filtering (anti-aliasing)
		tab_CutFreq[i]=tab_denominator[i-1]*tab_CutFreq[i-1]/tab_numerator[i];
		if(tab_CutFreq[i]<=0 || tab_CutFreq[i]>=0.5)
		{
			vaLog.PrintMsgWithID(Error_BadCutFrequencyID_181, tab_CutFreq[i]);
			tab_CutFreq[i]=0.49999f;
		}
	}
}

void AudioProc::getGauss(unsigned int maskSize, double*  mask, float sigma)
{
	int halfIndex = (short)maskSize/2;
	double expFactor;
	double ssq=sigma*sigma;
	int i;

	double sumOfMask=0;

	for(i=-halfIndex ; i<=halfIndex ; i++)
	{
		expFactor=exp(-i*i/(2*ssq));
		mask[i+halfIndex]=expFactor/(2*PI*ssq);
		sumOfMask+=mask[i+halfIndex];
	}
	for(i=0; i<=(int)maskSize ; i++)
	{
		mask[i]/=sumOfMask;
	}
}

void AudioProc::Convolution(vaSoundDataTyp*  mask, unsigned int maskSize, vaSoundDataTyp*  sound, unsigned int soundSize)
{
	unsigned int i, j;
	vaSoundDataTyp* oldSound;

	if((oldSound=(vaSoundDataTyp*)malloc(soundSize*sizeof(vaSoundDataTyp)))==NULL)
	{
		vaLog.PrintMsgWithID(Error_MemoryAllocationID_101, " sound for convolution in AudioProc");
		exit(EXIT_FAILURE);
	}

	memcpy(oldSound, sound, soundSize*sizeof(vaSoundDataTyp));

	for (i=maskSize/2; i< soundSize-maskSize/2; i++)
	{
		sound[i]=mask[maskSize/2]*oldSound[i];
		for (j=1; j< maskSize/2; j++)
			sound[i]+=mask[maskSize/2-j]*(oldSound[i-j]+oldSound[i+j]);
	}
	free(oldSound);
}

/*******************************************
* Equalization functions
*
* Equalization is performed with IIR filters 
* of the first order
*******************************************/

/*******************************************
* RIAAEqualization:
* Groove extraction returns the position of the groove
* Sound is contained in the velocity (derivative of the position)
* Thus this equalization is a derivative filter combined with the RIAA equalization
*******************************************/
/*
3 poles filter equalization + derivation:
__                  /                  __
  \__      +       /		=       __/
     \            /                /

*/
void AudioProc::Equalize(vaSoundDataTyp* sound, unsigned int uiNbOfSamples, unsigned int uiSampFreq,
							 float lowBassTurnover, float bassTurnover, float trebleTurnover)
{
	double a0,a1,a2,b0,b1,b2;	//	filter coefficients
	double fcn1, fcn2, fcn3;	//	frequence de coupure numerique
	double fca1, fca2, fca3;	//	frequence de coupure predeformee
	double t1, t2, t3;

	fcn1=lowBassTurnover/uiSampFreq;
	fcn2=bassTurnover/uiSampFreq;
	fcn3=trebleTurnover/uiSampFreq;

	fca1=uiSampFreq*tan(PI*fcn1)/PI;
	fca2=uiSampFreq*tan(PI*fcn2)/PI;
	fca3=uiSampFreq*tan(PI*fcn3)/PI;

	t1=uiSampFreq/(2*PI*fca1);
	t2=uiSampFreq/(2*PI*fca2);
	t3=uiSampFreq/(2*PI*fca3);

	// Coefficients
	a0=1+2*t1+2*t3+4*t1*t3;
	a1=2-8*t1*t3;
	a2=1-2*t1-2*t3+4*t1*t3;

	b0=2*t1*(2*t2+1);
	b1=-8*t1*t2;
	b2=2*t1*(2*t2-1);

	// normalize
	b2/=a0;
	b1/=a0;
	b0/=a0;
	a2/=a0;
	a1/=a0;
	a0=1;

	//NSPIirState iirSt;
	const int iFilterOrder = 2;
	//double *dlyl = new double[iFilterOrder];  // BAPST Mem Leak (16 bytes)
	/*delete[] dlyl;
	 dlyl = new double[iFilterOrder];*/
	double filterCoeff[2 * (iFilterOrder + 1)] = { b0, b1, b2, a0, a1, a2 };

	itpp::Vec<vaSoundDataTyp> coeffA(filterCoeff, iFilterOrder + 1);
	itpp::Vec<vaSoundDataTyp> coeffB(filterCoeff + iFilterOrder + 1, iFilterOrder + 1);
	itpp::ARMA_Filter<vaSoundDataTyp, vaSoundDataTyp, vaSoundDataTyp> iirFilter(coeffA, coeffB);

	for(unsigned long i=0;i<uiNbOfSamples;i++){
		sound[i] = iirFilter.operator ()(sound[i]);
	}
}

/*******************************************
* Equalize with a derivative filter and amplify by 20dB
* Discrete-Time FIR Filter (real)    
* Filter Structure  : Direct-Form FIR
* Filter Length     : 11             
* Stable            : Yes            
* Linear Phase      : Yes (Type 3)   
*http://www.dotnetguru.org/articles/Comparatifs/benchJ2EEDotNET/J2EEvsNETBench.html freq vector: [0 .8 .99 1]
*******************************************/
void AudioProc::EqualizeToFlatVelocity(vaSoundDataTyp* sound, unsigned int uiNbOfSamples)
{

	unsigned long i;

	itpp::Vec<vaSoundDataTyp> taps(DerivCoefficients, 2*iDerivCoeff+1);
	itpp::MA_Filter<vaSoundDataTyp, vaSoundDataTyp, vaSoundDataTyp> firFilter(taps);

	for (i=0; i < uiNbOfSamples; i++) {
		sound[i]= 10*firFilter.operator ()(sound[i]);
	}

}
