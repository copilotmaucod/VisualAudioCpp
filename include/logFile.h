/*********************************************************************
* Visual Audio Project
* Author: Sylvain Stotzer
*
* Function: log file encapsulation
*		
* 
* the output levels are defined in OutputMessages.h:
*    vaInfo:       general information
*    vaWarning:    warnings
*    vaError:      all kinds of errors, optionnally printed on console
*    vaFatalError: still not in used. Should be used to differentiate the processing errors from the fatal errors.
*    vaDebug:      debug information: low level, optionnally printed in log file
**********************************************************************/

#ifndef LOGFILE
#define LOGFILE 

#include "outputMessages.h"

#define MAXLOGTEXTSIZE 200

class logFile
{
private:
	FILE *pLogFile;
	long lTotalErrors, lTotalWarnings;
	long lTotalErrorsOnRing, lTotalWarningsOnRing;

public:
	logFile(void);
	~logFile(void);

	void InitLog();
	void CloseLogFile();
	void Print(const char* logText);
	void PrintTitle(const char* titleText);
	void PrintTitleWithRingNo(const char* titleText);
	void Print(outputLevelType level, const char* logText,...);
	void PrintMsgWithID(IDType msgID,...);
	void PrintLine();
	void PrintEmptyLine();
	void EndRingCounters();

	long getTotalErrorsPerRing()
	{return lTotalErrorsOnRing;};

private:
	//char* currentLogText;
  char currentLogText[MAXLOGTEXTSIZE];
};

extern logFile vaLog;

#endif
