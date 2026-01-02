/*******************************************************************
Visual Audio Project
Sylvain Stotzer	
Ecole d'Ingenieurs Fribourg 2005

Function: camera encapsulation
Performs:
- data acquisition 
- camera calibration (in the vaCalibrateCamera running mode)
- scanning light adjustment (optional)
- save the ring data
********************************************************************/

#ifndef VACAMERA
#define VACAMERA 

#include "VisualAudio.h"

typedef double vaCalibrateFactorTyp;

class VACamera
{

public:
	VACamera();
	~VACamera();

	// calibration methods
	void					calibrate();	// calibrates the sensor with a wreighting factor
	void					setBestLightLevel();	// set the light level at the beginning of the scanning
	bool					readCalibrationFactors();	// read the weighting factors to calibrate the data
	vaCalibrateFactorTyp	getCalibrationFactor(int sensorNo)
		{return factors[sensorNo];};

	// grab methods
	void grabAndReturnData(vaRingDataTable	*prGrabbedData);
	
	// save methods
	void saveRingData(vaRingDataTable *prData, const char* pcPathName, const char* pcFileName);

private:
	// calibration methods
	int getMaxValue(vaCameraImageTyp* pvaValues, unsigned int uiNbOfLines);
	void getFactorsValues(vaCameraImageTyp* pvaValues,unsigned int uiNbOfLines);
	void saveCalibrationFactors(); // save the weighting factors
	void saveCalibrateRing(vaRingDataTable* pRawImage);

	// grab methods
	bool grabFrames(vaRingDataTable *prData, unsigned int uiNbOfFrames);
	void grabAndReturnFrames(vaRingDataTable *prGrabbedData, unsigned int uiNbOfFrames);
	bool grab(vaRingDataTable *prData);
	void allocateRingTable(vaRingDataTable *prTempData);
    
    unsigned int  nbOfFactors;
	vaCalibrateFactorTyp* factors;	//weighting factor for the camera calibration
};

extern VACamera *vaCamera;

#endif
