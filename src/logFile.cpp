/*********************************************************************
* Visual Audio Project
* Author: Sylvain Stotzer
*
* Function: log file encapsulation
*   		accesses to the logfile are made using the vaLog static object
**********************************************************************/

#include "logfile.h"
#include "vaParameters.h"
#include "va_last_h.h"  //BAPST

#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>

#define vaLOGFILENAME "LogFile.txt"

#define line "+----------------------------------------------------------+\n"


//FILE*	logFile::pLogFile;	// File pointer
logFile vaLog;

logFile::logFile(void)
{
	//currentLogText= new char[MAXLOGTEXTSIZE];
    lTotalErrorsOnRing=0;
    lTotalWarningsOnRing=0;
    lTotalErrors=0;
    lTotalWarnings=0;
}

logFile::~logFile(void)
{
	//delete[] currentLogText; // BAPST memory leak;
	CloseLogFile();
}

/*********************************************************************
* InitLog: init the log using the project path and vaLOGFILENAME
*          writes the initial log info: date and version No
**********************************************************************/
void logFile::InitLog()
{
	char date[9];
	char time[9];
	char tmpDate[3];

	//get Date
	_strdate(date);
	//get Time
	_strtime(time);
	
	char pcLogFile[vaPATHLENGTH+vaNAMELENGTH];
	// create log file name with the current date
  const char *cProjectPath = vaParameters.projectPath();
	strcpy(pcLogFile,cProjectPath);
  //delete[] cProjectPath;
	//strcat(pcLogFile,"/");
	tmpDate[0]=date[6];
	tmpDate[1]=date[7];
	tmpDate[2]=date[8];
	strcat(pcLogFile,tmpDate);
	tmpDate[0]=date[0];
	tmpDate[1]=date[1];
	strcat(pcLogFile,tmpDate);
	tmpDate[0]=date[3];
	tmpDate[1]=date[4];
	strcat(pcLogFile,tmpDate);
	strcat(pcLogFile,"_");

	strcat(pcLogFile,vaLOGFILENAME);
	
	//Open File in Append Mode
	pLogFile=fopen(pcLogFile,"at+");
	if (pLogFile==NULL)
		{printf("ERROR while opening log file!"); fflush(stdout);}

	fprintf(pLogFile,"************************************************************\n\n");

	PrintLine();
	fprintf(pLogFile,"¦     VisualAudio LogFile  \t %s\n", vaCURRENTVERSION);

	fprintf(pLogFile,"¦     Date %s       Time %s\n",date,time);

	PrintLine();
	fprintf(pLogFile,"\n");
	PrintLine();
}

/*********************************************************************
* PrintLine:  prints an horizontal separation line
**********************************************************************/
void logFile::PrintLine()
{
	fprintf(pLogFile,line);
}

/*********************************************************************
* PrintEmptyLine:  prints an empty line
**********************************************************************/
void logFile::PrintEmptyLine()
{
//	fprintf(pLogFile,"¦                                                          ¦\n");
	fprintf(pLogFile,"  \n");
}

/*********************************************************************
* Print:  prints the text passed in parameters with the info level
**********************************************************************/
void logFile::Print(const char* logText)
{
	Print(vaInfo,logText);
}

/*********************************************************************
* PrintTitle: prints the text passed in parameters as a title
**********************************************************************/

void logFile::PrintTitle(const char* titleText)
{
    char temp[strlen(line)+1];
    strcpy(temp,line);
    temp[4]=' ';
    memcpy(temp+5,titleText,strlen(titleText));
    temp[5+strlen(titleText)]=' ';
    fprintf(pLogFile,temp);
	//delete[] temp;
}

/*********************************************************************
* PrintTitle: prints the text passed in parameters as a title with the ring No
**********************************************************************/
void logFile::PrintTitleWithRingNo(const char* titleText)
{
	char ringNo[4];
	char temp[strlen(line)+1];
    strcpy(temp,line);
	temp[4]=' ';
	memcpy(temp+5,titleText,strlen(titleText));
	memcpy(temp+strlen(titleText)+5," Ring ",6);
	itoa(vaParameters.getRingNumber(),ringNo,10);
	memcpy(temp+strlen(titleText)+11,ringNo,strlen(ringNo));
	temp[strlen(titleText)+11+strlen(ringNo)]=' ';
	fprintf(pLogFile,temp);
	//delete[] temp; delete[] ringNo;
}

/****************************************************************
* Function  Print(outputLevelType level, char* logText,...)
* to be used directly with the corresponding level
* the "..." allows to access to unspecified unnamed arguments
****************************************************************/
void logFile::Print(outputLevelType level, const char* logText,...)
{
	if(level==vaDebug && !vaParameters.showDebugInfo())
		return;
	
	va_list ap; /* points to each unnamed arg in turn */
	char* p,*sval;
	int ival;
	double dval;
	bool bShowOnConsole= (level==vaError || level==vaFatalError) && vaParameters.showErrorsInConsole();
	va_start(ap,logText); /* make ap point to first unnamed arg */

	if(level==vaError)
	{
		fprintf(pLogFile," *** ERROR: ");
		lTotalErrorsOnRing++;
		if(bShowOnConsole)
			{printf("\nERROR: "); fflush(stdout);}
	} else if(level==vaWarning)
	{
		fprintf(pLogFile," *** WARNING: ");
		lTotalWarningsOnRing++;
	}
	else
		fprintf(pLogFile," ");

	for(p=(char *)logText;*p;p++) {
		if(*p!='%'){
		putc(*p, pLogFile);
		if(bShowOnConsole)
			{printf("%c",*p); fflush(stdout);}	//	Print also on console
		continue;
		}
		p++;
		switch(*p){
//	int
		case 'd':		
		case 'i':
			ival=va_arg(ap,int);
			fprintf(pLogFile, "%d",ival);
			if(bShowOnConsole)
				{printf("%d",ival); fflush(stdout);}	//	Print on console
			break;
// unsigned int
		case 'u':
			ival=va_arg(ap,int);
			fprintf(pLogFile, "%u",ival);
			if(bShowOnConsole)
				{printf("%u",ival); fflush(stdout);}	//	Print on console
			break;
// double
		case 'e':		
		case 'f':
			dval=va_arg(ap,double);
			fprintf(pLogFile, "%f",dval);
			if(bShowOnConsole)
				{printf("%f",dval); fflush(stdout);}	//	Print on console
			break;
// string
		case 's':
			for(sval=va_arg(ap,char*);*sval;sval++)
			{	
				putc(*sval, pLogFile);
				if(bShowOnConsole)
					{printf("%c",sval[0]); fflush(stdout);}	//	Print on console
			}
			break;
		default:
			putc('%', pLogFile);
			p--;
			if(bShowOnConsole)
			{	
				printf("%c",37); fflush(stdout);	//	Print also on console
			}
			break;
		}
	}

	va_end(ap); /* clean up when done */

	fflush(pLogFile);	// write the buffer on file
}

/****************************************************************
* Function PrintMsgWithID(IDType msgID,...):
* to be used with the msgID defined in the outputMessages class
****************************************************************/
void logFile::PrintMsgWithID(IDType msgID,...)
{
	va_list ap; /* points to each unnamed arg in turn */
	char* p,*sval;
	int ival;
	double dval;
	outputLevelType level;
	bool bShowOnConsole;
	va_start(ap,msgID); /* make ap point to first unnamed arg */

	string msg=outputMessage.getMessage(msgID);

	for(unsigned int i=0; i<msg.size();i++)
		currentLogText[i]=msg[i];

	level=outputMessage.getLevel(msgID);
	bShowOnConsole = (((level==vaError || level==vaFatalError) && vaParameters.showErrorsInConsole())
					||	outputMessage.showMessageOnConsole(msgID));


	if(level==vaDebug && !vaParameters.showDebugInfo())
		return;

	if(level==vaError || level==vaFatalError)
	{
		fprintf(pLogFile,"ERROR %i : ", msgID);
		lTotalErrorsOnRing++;
		if(bShowOnConsole)
			{printf("\nERROR %i : ", msgID); fflush(stdout);}
	} else if(level==vaWarning)
	{
		fprintf(pLogFile,"WARNING %i : ", msgID);
		lTotalWarningsOnRing++;
		if(bShowOnConsole)
			{printf("\nWARNING %i : ", msgID); fflush(stdout);}
	}
	else
		fprintf(pLogFile," ");

	for(p=currentLogText;p<currentLogText+msg.size();p++) {
		if(*p!='%'){
		putc(*p, pLogFile);
		if(bShowOnConsole)
			{printf("%c",*p); fflush(stdout);}	//	Print also on console
		continue;
		}
		p++;
		switch(*p){
//	int
		case 'd':		
		case 'i':
			ival=va_arg(ap,int);
			fprintf(pLogFile, "%d",ival);
			if(bShowOnConsole)
				{printf("%d",ival); fflush(stdout);}	//	Print on console
			break;
// unsigned int
		case 'u':
			ival=va_arg(ap,int);
			fprintf(pLogFile, "%u",ival);
			if(bShowOnConsole)
				{printf("%u",ival); fflush(stdout);}	//	Print on console
			break;
// double
		case 'e':		
		case 'f':
			dval=va_arg(ap,double);
			fprintf(pLogFile, "%f",dval);
			if(bShowOnConsole)
				{printf("%f",dval); fflush(stdout);}	//	Print on console
			break;
// string
		case 's':
			for(sval=va_arg(ap,char*);*sval;sval++)
			{	
				putc(*sval, pLogFile);
				if(bShowOnConsole)
					{printf("%c",sval[0]); fflush(stdout);}	//	Print on console
			}
			break;
		default:
			putc('%', pLogFile);
			p--;
			if(bShowOnConsole)
			{	
				{printf("%c",37); fflush(stdout);}	//	Print also on console
			}
			break;
		}
	}

	va_end(ap); /* clean up when done */

	fflush(pLogFile);	// write the buffer on file
}

void logFile::EndRingCounters()
{
	lTotalWarnings += lTotalWarningsOnRing;
	lTotalErrors += lTotalErrorsOnRing;
	
	//print on console
	printf("\r\t\t\t\t\t\t\r-------------\n"); fflush(stdout);
	printf("Status Ring %i: \n", vaParameters.getRingNumber()); fflush(stdout);
	printf("   %li warnings\n", lTotalWarningsOnRing); fflush(stdout);
	printf("   %li errors\n", lTotalErrorsOnRing); fflush(stdout);
	printf("-------------\n"); fflush(stdout);

	lTotalWarningsOnRing=0;
	lTotalErrorsOnRing=0;
}

void logFile::CloseLogFile()
{
	// for all the exits with errors, or executions that were not on a ring (eg: audio processing)
	if(lTotalWarningsOnRing>0 || lTotalErrorsOnRing>0)
	{
		lTotalWarnings += lTotalWarningsOnRing;
		lTotalErrors += lTotalErrorsOnRing;
		lTotalWarningsOnRing=0;
		lTotalErrorsOnRing=0;
	}
	
	if(pLogFile)
	{
		// in log file
		PrintTitle("Final Error Status");
		Print(vaInfo, "¦  %i warnings\n", lTotalWarnings);
		Print(vaInfo, "¦  %i errors\n", lTotalErrors);
		PrintLine();

		fclose(pLogFile);
	}
	pLogFile=NULL;
}
