/**************************************************************
* Visual Audio Project
* Author: Sylvain Stotzer
* Ecole d'Ingenieurs Fribourg 2005
* Function: scanner encapsulation
*			based on the previsou radialForwardBlock.cpp file
***************************************************************/
#ifndef VASCANNER
#define VASCANNER 

#include "vaCenter.h"

#define MAXLIGHT 127
#define MINLIGHT 0
#define MINROTATIONSPEED 0
#define MAXROTATIONSPEED 10

extern unsigned int uiUmFwd;
extern unsigned long int uliMotFwd;

class VAScanner
{

public:
	VAScanner(void){}
	~VAScanner(void){}

	void startScanner();
	void stopScanner();
	bool waitTillCameraReady(int iMaxWait);
	bool radialForward(vaForwardInfo rForwInfo);
	bool radialMoveForCentering(int displacement, bool toCenter);
	bool correctCentering(vaCenteringCorrection correction);
	void setLightLevel(int iLightLevel);
	void setRotationSpeed(vaScanningSpeed iRotationSpeed);
	void goToBorder();

private:
	void computeForwControl(vaForwardInfo rForwInfo, 
								vaForwardControl *prForwCont);
	unsigned long int computeMotorImpulses(unsigned int uiPxlForward);
	int sendReadyForAcquisition();
	int clearReadyForAcquisition();
	int getAcqStatus();
	void stopAtPosition(int position);

	char pcFileName[vaPATHLENGTH+vaNAMELENGTH];
};

extern VAScanner vaScanner;

#endif
