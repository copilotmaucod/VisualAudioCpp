/********************************************************************
Visual Audio Project
Author: Sylvain Stotzer
Ecole d'Ingenieurs Fribourg 2005

Function: encapsulation of the fwd information file which contains the
        information about the radial shift between two consecutive rings.
		This is fwd file is used for the running modes which deal with
		several ring image files or several intermediate sound files.

*********************************************************************/
#ifndef FWDFILE
#define FWDFILE

#include <vaParameters.h>

class FwdFile
{

public:
	FwdFile(void){}
	~FwdFile(void){}
	
	void saveForwInformation(vaForwardControl rForwCont, char* directory);
	void saveForwInformation(vaForwardControl rForwCont);

	int vaLoadForwControls(vaForwardControl *prForwContTabl, bool readInRingDirectory=false);
	int vaLoadForwControls(vaForwardControl *prForwContTabl, char* directory);

private:
	char pcFileName[vaPATHLENGTH+vaNAMELENGTH];
};

extern FwdFile vaFwdFile;

#endif
