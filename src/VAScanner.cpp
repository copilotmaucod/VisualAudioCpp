/*-------------------------------------------------------
 VAScanner.cpp

 Version 1.0
 created:  25.07.05, Fribourg
 based on the previous RadialForwardBlock.cpp file

  Controls the scanner: rotation, radial displacement, light,...
---------------------------------------------------------*/

#include <stdio.h>
#include "VAScanner.h"
#include <process.h>
#include <conio.h>  // for getch() function
#include "fwdInfoFile.h"
//#include <ifc.h>
#include <windows.h>  //BAPST instead of <ifc.h>
#include "va_last_h.h"  //BAPST


#define vaRS232EXENAME "SerialPort.exe"
// Commands
#define vaBORDER "b"		//Motors moves camera argv[2] impls to border 
							//if argv[2]='0' go to border homing position
#define vaCENTER "c"		//Motor moves camera argv[2] impls to center
							//if argv[2]='0' go to center homing position
#define vaSETREADY "s"		//sets Digital output
#define vaDELETEREADY "d"	//clears Digital output
#define vaHALT "h"			//stops the motor
#define vaGETSTATUS "g"		//returns acquire status
#define vaROTATION "r"		//set speed of rotation 
#define vaLIGHT "l"			//set power of light 

// Exe commands
#define vaTERMINATOR "0"

// Constants
static const unsigned long int uliImpPerTurn = 28000;	// prototype 2002: réducteur 14, codeur 500/t * 4
static const unsigned int uiUmPerTurn = 5000;	// distance parcourue avec un tour de la vis du moteur radial
static const int uiMinMotorMove=1000;	// Smaller displacements are not possible

unsigned int uiUmFwd; // ces 2 variables vont servir dans la cas de la 
unsigned long int uliMotFwd; //correction du déplacement entre anneau .. voir méthode radialForward

VAScanner vaScanner;

/*--------------------------------------------------------
		Definition of Public Member Functions
---------------------------------------------------------*/
void VAScanner::startScanner()
{
	strcpy(pcFileName,vaParameters.exePath());
	strcat(pcFileName,vaRS232EXENAME);
	setRotationSpeed(vaParameters.getRotationSpeed());
	if(vaParameters.setLightLevel())
		vaCamera->setBestLightLevel();
}

void VAScanner::stopScanner()
{
	setRotationSpeed(vaStopRotation);
	if(vaParameters.setLightLevel())
		setLightLevel(MAXLIGHT);
}
/***************************************************************
	Function Name:waitTillCameraReady
	Description: This function waits maximum iMaxWait secondes till 
				 till camera is ready for acquisition. Returns true
				 if camera ready an no timeout occured, returns false
				 if camera not ready-> timeouted 

	I: int iMaxWait	(in seconds)			 

	Return : bool true-> Camera Ready
					 false-> Timeouted camera not ready
*/
bool VAScanner::waitTillCameraReady(int iMaxWait){

	int iStatus;
	int iAccelerationFactor=10;
	int iTimes=iMaxWait*iAccelerationFactor;
	unsigned long ulSleepTime=1000/iAccelerationFactor;
	bool bRetVal;

	clearReadyForAcquisition();
	//Wait till Camera is unbusy
	iStatus = getAcqStatus();
	while(iStatus && iTimes){
		Sleep(ulSleepTime);
		iTimes--;
		iStatus = getAcqStatus();
	}

	if(iTimes==0){
		vaLog.PrintMsgWithID(Error_CameraNotReadyID_140);
		return false;
	}
	
	//indicate camera that I'm ready
	sendReadyForAcquisition();
	//Wait till camera Ready
	iStatus = getAcqStatus();
	while((!iStatus) && iTimes){
		Sleep(ulSleepTime);
		iTimes--;
		iStatus = getAcqStatus();
	}
	if(iTimes>=0){
		vaLog.Print(vaInfo, "¦  Waited %f seconds till camera ready\n",iMaxWait-(((float)iTimes)/iAccelerationFactor));
		bRetVal = true;
	}
	else{
		vaLog.PrintMsgWithID(Warning_CameraNoReadyID_4);
		bRetVal = false;
	}
	clearReadyForAcquisition();
	return bRetVal;
}

/***************************************************************
	Function Name:radialForward
	Description: This function controls the camera displacement
				 Ring acquisition are made until no valid Traces are found
				 or Radial End Position is reached.
				 First the ForwardControl is computed.
				 To command the Motor via rs232 the vaRS232EXENAME 
				 (vaRs232.exe) is called with the corresponding parameters,
				 especially the Number of Impuls to move.
				 The computed vaForwardControl is saved in vaFORWCONTFILE 
				 (ForwardControl.bin) at vaINTERPATH.

	I: vaForwardInformation rForwInfo

	O: vaForwardControl is saved in vaFORWCONTFILE (ForwardControl.bin) 
	   at vaINTERPATH

	Return : bool true-> take another ring Acquisition
				false-> no more acquisition to take
*/

bool VAScanner::radialForward(vaForwardInfo rForwInfo){
	vaForwardControl rMyForwControl;
	int iMotorStatus;
	char pcNbOfImpuls[30];
	bool bRetVal = false;

	vaLog.PrintTitle(" RadialForward ");

	if(rForwInfo.bTracesFound){
		computeForwControl(rForwInfo,&rMyForwControl);
		_itoa(rMyForwControl.uliMotorForward,pcNbOfImpuls,10);
		iMotorStatus = 	_spawnl(_P_WAIT,
								pcFileName,
								vaTERMINATOR,
								vaCENTER,
								pcNbOfImpuls,
								NULL);
		/*switch(iMotorStatus){
			case -1 : 
				vaLog.PrintMsgWithID(Error_SerialPortNotFoundID_141);
				bRetVal =  false;
				break;
			case 0 :
				vaLog.Print(vaInfo, "Motor reached end, no more acquisitions\n");
				vaFwdFile.saveForwInformation(rMyForwControl);
				bRetVal =  false;
				break;
			case 1 :
				vaLog.Print(vaInfo, "  Motor moved %i\n",rMyForwControl.uliMotorForward);
				vaFwdFile.saveForwInformation(rMyForwControl);
				bRetVal =  true;
				break;
			default :
				vaLog.PrintMsgWithID(Error_UnexpectedSerialPortReturnValueID_142, iMotorStatus);
				bRetVal =  false;
				break;
		}*/
        switch(iMotorStatus){
            case -1 : 
                vaLog.PrintMsgWithID(Error_SerialPortNotFoundID_141);
                bRetVal =  false;
                break;
            case 0 :
                vaLog.Print(vaInfo, "Motor reached end, no more acquisitions\n");
                if(!vaParameters.isOffsetCorrection()){ // Adrien .. rajouté pour la correction offset
                    vaFwdFile.saveForwInformation(rMyForwControl);
                }
                else{
                    uiUmFwd=rMyForwControl.uiUmForward; // Adrien .. si correction offset, on recupère simplement ces données pour la sauvegarde dans ForwardControl.bin
                    uliMotFwd=rMyForwControl.uliMotorForward;
                }
                bRetVal =  false;
                break;
            case 1 :
                vaLog.Print(vaInfo, "  Motor moved %i\n",rMyForwControl.uliMotorForward);
                if(!vaParameters.isOffsetCorrection()){          
                    vaFwdFile.saveForwInformation(rMyForwControl);
                }
                else{
                    uiUmFwd=rMyForwControl.uiUmForward; 
                    uliMotFwd=rMyForwControl.uliMotorForward;
                }               
                bRetVal =  true;
                break;
            default :
                vaLog.PrintMsgWithID(Error_UnexpectedSerialPortReturnValueID_142, iMotorStatus);
                bRetVal =  false;
                break;
        }
	}
	else{
		vaLog.PrintMsgWithID(Warning_NoValidTraceID_5);
		bRetVal =  false;
	}
	vaLog.PrintLine();

	return bRetVal;
}


/***************************************************************
	Function Name:radialMoveForCentering 
	Description: Same as radialForward, but performs two displacements
				(one in each direction) in case of small moves. Otherwise
				the motor doesn't process small displacements

	I: vaForwardInformation rForwInfo

	O: vaForwardControl is saved in vaFORWCONTFILE (ForwardControl.bin) 
	   at vaINTERPATH

	Return : bool true-> move ok
				false-> reach the end
*/
bool VAScanner::radialMoveForCentering(int displacement, bool toCenter){
	int iMotorStatus;
	char pcNbOfImpuls[30];
	bool bRetVal = false;
	const char* cDirection;
	int	 iNbOfImpuls=computeMotorImpulses((unsigned int)(displacement*vaParameters.getOpticalCorrectionFactor()));

	if(iNbOfImpuls<uiMinMotorMove)
	{
		int i=2;
		
		vaLog.Print(vaInfo, "Two directions move to perform small displacement.\n");
		while(i*iNbOfImpuls<uiMinMotorMove)
			i++;
		if(radialMoveForCentering((i+1)*displacement, toCenter))
			return radialMoveForCentering(i*displacement, !toCenter);
		else
			return false;
	}

	if(toCenter)
		cDirection = vaCENTER;
	else
		cDirection = vaBORDER;
	_itoa(iNbOfImpuls,pcNbOfImpuls,10);
	iMotorStatus = _spawnl(_P_WAIT,
								pcFileName,
								vaTERMINATOR,
								cDirection,
								pcNbOfImpuls,
								NULL);
	switch(iMotorStatus){
		case -1 : 
			vaLog.PrintMsgWithID(Error_SerialPortNotFoundID_141);
			bRetVal =  false;
			break;
		case 0 :
			vaLog.Print(vaInfo, "Motor reached end.\n");
			printf("Motor reached end: please move the camera and restart the centering process!\n"); fflush(stdout);
			getch();
			bRetVal =  false;
			break;
		case 1 :
			vaLog.Print(vaInfo, "  Motor moved %i\n",computeMotorImpulses(displacement));
			bRetVal =  true;
			break;
		default :
			vaLog.PrintMsgWithID(Error_UnexpectedSerialPortReturnValueID_142, iMotorStatus);
			bRetVal =  false;
			break;
	}
	return bRetVal;
}

/***************************************************************
	Function Name:correctCentering
	Description: This function centers the film on the glass tray.
				 
	I: vaCenteringCorrection correction: correction to perform with
			     the position in degrees and the amplitue in pixels

	Return : status
*/

bool VAScanner::correctCentering(vaCenteringCorrection correction)
{
	bool ok=false;
	
	vaLog.Print(vaInfo, "Max off-axis at %d degrees, with amplitude: %d\n", correction.position, correction.amplitude);
	stopAtPosition(correction.position);

	printf("\n\n"); fflush(stdout);
	printf("   ||   ||   ||   ||   ||\n"); fflush(stdout);
	printf("   \\/   \\/   \\/   \\/   \\/\n"); fflush(stdout);
	printf("\nLower the arm on the film, then press any key.\n"); fflush(stdout);
	getch();

	ok=radialMoveForCentering(correction.amplitude, true);

	printf("\n"); fflush(stdout);
	printf("   /\\   /\\   /\\   /\\   /\\\n"); fflush(stdout);
	printf("   ||   ||   ||   ||   ||\n"); fflush(stdout);

	printf("\nRaise the arm from the film, then press any key.\n"); fflush(stdout);
	getch();

	return ok;
}

/****************************************
	Function Name:stopAtPosition
	Description: stops the glass tray at the correct position for 
				 centering correction

	I : int position (in degrees)		
*/
void VAScanner::stopAtPosition(int position)
{
	unsigned long	ulSleepTime= (10000*position)/360;	//sleep time to be at the correct position

	setRotationSpeed(va130K);

	waitTillCameraReady(30);
	//wait to reach position
	Sleep(ulSleepTime);
	// set the speed to 0 = stop
	setRotationSpeed(vaStopRotation);
}

/*--------------------------------------------------------
		Definition of Privat Member Functions
---------------------------------------------------------*/
/****************************************
	Function Name:computeForwControl
	Description: This function computes Motor and um ForwardControl information
				 based on a vaForwardInfo Struct and the used Scalefactor

	I : vaForwardInfo rForwInfo
		
	O : vaForwardControl rForwCont
*/
void VAScanner::computeForwControl(vaForwardInfo rForwInfo,
								  vaForwardControl *prForwCont){

	prForwCont->rProcessingInfo = rForwInfo;
	rForwInfo.uiPxlForward=(unsigned int)(rForwInfo.uiPxlForward*vaParameters.getOpticalCorrectionFactor());	// locally modified for the um and motor impuls calculation
	prForwCont->uiUmForward = (unsigned int)(rForwInfo.uiPxlForward*vaParameters.getUmPerPixel()/vaParameters.getScaleFactor());

	prForwCont->uliMotorForward = computeMotorImpulses(rForwInfo.uiPxlForward);
}

unsigned long int VAScanner::computeMotorImpulses(unsigned int uiPxlForward){

	return (unsigned long int)(
	     (float)uliImpPerTurn/(vaParameters.getScaleFactor()*uiUmPerTurn)*
								uiPxlForward*vaParameters.getUmPerPixel()
							   );
}
/***************************************************************
	Function Name:sendReadyForAcquisition
*/
int VAScanner::sendReadyForAcquisition(){
	return _spawnl(_P_WAIT,
				pcFileName,
				vaTERMINATOR,
				vaSETREADY,
				vaTERMINATOR,
				NULL);
}

/***************************************************************
	Function Name:clearReadyForAcquisition
*/
int VAScanner::clearReadyForAcquisition(){

	return _spawnl(_P_WAIT,
				pcFileName,
				vaTERMINATOR,
				vaDELETEREADY,
				vaTERMINATOR,
				NULL);
}

/***************************************************************
	Function Name:getAcqStatus
*/
int VAScanner::getAcqStatus(){
	return _spawnl(_P_WAIT,
				pcFileName,
				vaTERMINATOR,
				vaGETSTATUS,
				vaTERMINATOR,
				NULL);
}

/***************************************************************
	Function Name:setLightLevel
	Description: Set the light level of the scanner
				 ranging from 0 (max) to 128 (min)
*/
void VAScanner::setLightLevel(int iLightLevel)
{
	char	pcLightLevel[3];
	_itoa(iLightLevel,pcLightLevel,10);

	_spawnl(_P_WAIT,
		pcFileName,
		vaTERMINATOR,
		vaLIGHT,
		pcLightLevel,
		NULL);
}

void VAScanner::setRotationSpeed(vaScanningSpeed iRotationSpeed)
{
	char	pcRotationSpeed[3];
	_itoa(iRotationSpeed,pcRotationSpeed,10);

	int	iMotorStatus = 	_spawnl(_P_WAIT,
			pcFileName,
			vaTERMINATOR,
			vaROTATION,
			pcRotationSpeed,
			NULL);

	// this check wether the SerialPort.exe appication is reachable
	// this check is only performed here, as the speed is adjust 
	//prior to any scanner acquisition
	if (iMotorStatus<0)
	{
			vaLog.PrintMsgWithID(Error_SerialPortNotFoundID_141);
			exit(EXIT_FAILURE);
	}
}

void VAScanner::goToBorder()
{
	_spawnl(_P_WAIT,
		pcFileName,
		vaTERMINATOR,
		vaBORDER,
		vaTERMINATOR,
		NULL);
}
