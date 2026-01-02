/**************************************************************
* VAtraceInOut.h
* Sylvain Stotzer
* created: 21.04.05 Fribourg
*
* Functions: save and load traces in intermediates files:
*           - one general file(traces.txt), which define the number of traces, 
*                as well as some info about each trace
*           - one file for each trace, with all the extracted edges (binary file)
*
*			VAtraceInOut is used for cut traces (mainly on shrinked records)
*           that need a post-processing to be put together
****************************************************************/

#ifndef VATRACEINOUT
#define VATRACEINOUT

#include "VAtrace.h"
//#include "BDRSTraceCollection.h"
#include "BDRStraceExtraction.h"

#define vaTRACEFILETAG "Trace"
#define vaTRACEFILEVERSION "V2.0"
#define vaTRACEFILENAME "traces.txt"
#define vaBDRSTRACEFILENAME "chunk"

#define vaMAXSTRINGLENGTH 2048
#define vaTRACECOMMENTLENGTH 512
#define vaTRACEFILENAMESIZE 500
#define vaMAXSTRINGLENGTH 2048


static const int vaLENGTH_FOR_MEANING=80;

class VA_traceInOut
{
public:	
	VA_traceInOut();
	~VA_traceInOut();

	void			saveTrace(pVATrace trace);
	void			initTraceFile(const char* comment);
	void			updateNumberOfTraces(long nbOfTraces);
	void			loadTraceFile();
	
	//lionel added for BDRS
    int             saveTracesForBDRS(BDRSdoubleTraceListType *traces);
    void            saveTraceBinaryFileForBDRS(pBDRSdoubleTrace doubleTrace);
    void            saveTraceForBDRS(pBDRSdoubleTrace trace);
    void            initTraceFileForBDRS();
    const char*     getTraceFileNameForBDRS();
	
private:
	const char*		getTraceFilePath();
	void			saveTraceBinaryFile(pVATrace trace);
	const char*		getTraceFileName();
	void			loadTrace(FILE *pTraceFile);
	char*			getNextToken(char* stringValue, char *returnValue);
	char*			getNextInt(char* stringValue, int* returnValue);
  
  	char   pcTraceFilePath[vaPATHLENGTH];
  	char   pcTraceFileBDRS[vaTRACEFILENAMESIZE];
  	char   pcTraceFile[vaPATHLENGTH+vaNAMELENGTH];
};

#endif
