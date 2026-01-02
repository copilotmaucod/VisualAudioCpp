/*-----------------------------------------------------------------------------
 BDRSDoubleTraceCharacteristics.cpp

 Alain Benninger
 Version 1.0
 created: 2012 Fribourg
 last modified: 14.05.2012

 Functions: calculate the signal characteristics in the beginning and the
            end of the traces (pieces of groove).
------------------------------------------------------------------------------*/

#include "BDRSDoubleTraceCharacteristics.h"
#include "va_last_h.h"
#include "vaParameters.h"
#include <stdio.h>

//assure that static pInstance is NULL at startup
BDRStraceCharCalculator* BDRStraceCharCalculator::pInstance = NULL;

 /////////////////////////////////////////////////////////////////////////
 //BDRSsigCharCalculator class
 /////////////////////////////////////////////////////////////////////////

/*************************************************************************
 * Singleton Instanciater
 * **********************************************************************/
BDRStraceCharCalculator* BDRStraceCharCalculator::getInstance(){

	if(pInstance == NULL){
		pInstance = new BDRStraceCharCalculator();
	}

	return pInstance;
}

/*************************************************************************
 * Constructor: 
 * **********************************************************************/
BDRStraceCharCalculator::BDRStraceCharCalculator(void){
	nbOfSamples = vaParameters.getNbOfConsideredSamples();
	outerRaisingBuf = new double[nbOfSamples];
	outerFallingBuf = new double[nbOfSamples];
	innerRaisingBuf = new double[nbOfSamples];
	innerFallingBuf = new double[nbOfSamples];
	averageTraceBuf = new double[nbOfSamples];
	invalidInnerTrace = false;
	invalidOuterTrace = false;
	slope = 0.0;
	yintercept = 0.0;
}
/*************************************************************************
 * Destructor: 
 * **********************************************************************/
BDRStraceCharCalculator::~BDRStraceCharCalculator(void){
	delete[] outerRaisingBuf;
	delete[] outerFallingBuf;
	delete[] innerRaisingBuf;
	delete[] innerFallingBuf;
	delete[] averageTraceBuf;
}


/*************************************************************************
 * loadDoubleTraceFile:     returns 0 or nbOfSamples (0 -> error)
 * 							Traces must not be NULL
 * **********************************************************************/
int BDRStraceCharCalculator::loadDoubleTraceFile(pBDRStraceExtracted outerTrace,
										 pBDRStraceExtracted innerTrace,
                                         TraceSide topOrBottom){

	int status = 0;
	long outerOffset = 0;
	long innerOffset = 0;
	invalidOuterTrace = false;
	invalidInnerTrace = false;
	slope = 0.0;
	yintercept = 0.0;

	if(topOrBottom == bdrsTop){
		loadTopSamples(outerTrace, innerTrace, &outerOffset, &innerOffset);
    }
	else if(topOrBottom == bdrsBottom){
		loadBottomSamples(outerTrace, innerTrace, &outerOffset, &innerOffset);
    }
	else{
		printf("ERROR: traceSide type unknown\n");
		vaLog.Print(vaError,"ERROR: traceSide type unknown\n");
		return (0);
	}

	// load the values into the buffers
	memcpy(outerRaisingBuf, &(outerTrace->getRaisingEdge()[outerOffset]),
	       nbOfSamples*sizeof(double));
	memcpy(outerFallingBuf, &(outerTrace->getFallingEdge()[outerOffset]),
	       nbOfSamples*sizeof(double));
	memcpy(innerRaisingBuf, &(innerTrace->getRaisingEdge()[innerOffset]),
	       nbOfSamples*sizeof(double));
	memcpy(innerFallingBuf, &(innerTrace->getFallingEdge()[innerOffset]),
	       nbOfSamples*sizeof(double));

	// 0th order interpolation for unknown samples
	interp0thOrder(outerRaisingBuf, bdrsOuter);
	interp0thOrder(outerFallingBuf, bdrsOuter);
	interp0thOrder(innerRaisingBuf, bdrsInner);
	interp0thOrder(innerFallingBuf, bdrsInner);

	// averaging of all 4 edges
	averageTraceSamples(outerRaisingBuf);
	averageTraceSamples(outerFallingBuf);
	averageTraceSamples(innerRaisingBuf);
	averageTraceSamples(innerFallingBuf);

	// averaging all 4 edges together
	status = averageTraces();
	if(status != 1)
		return 0;

	// calculation linear regression
	calculateLinearRegression();

	return nbOfSamples;
}

/*************************************************************************
 * loadSingleTraceFile:     returns 0 or nbOfSamples (0 -> error)
 * **********************************************************************/
int BDRStraceCharCalculator::loadSingleTraceFile(pBDRStraceExtracted singleTrace,
										 TraceSide outerOrInner,
                                         TraceSide topOrBottom){

	int status = 0;
	long offset = 0;
	slope = 0.0;
	yintercept = 0.0;


	if(outerOrInner == bdrsOuter){
		invalidOuterTrace = false;
		invalidInnerTrace = true;
		loadSingleTraceSamples(singleTrace, topOrBottom, &offset);

		memcpy(outerRaisingBuf, &(singleTrace->getRaisingEdge()[offset]),
				nbOfSamples*sizeof(double));
		memcpy(outerFallingBuf, &(singleTrace->getFallingEdge()[offset]),
				nbOfSamples*sizeof(double));

		// 0th order interpolation for unknown samples
		interp0thOrder(outerRaisingBuf, bdrsOuter);
		interp0thOrder(outerFallingBuf, bdrsOuter);

		// averaging the 2 edges of the outer trace
		averageTraceSamples(outerRaisingBuf);
		averageTraceSamples(outerFallingBuf);
	}
	else if(outerOrInner == bdrsInner){
		invalidOuterTrace = true;
		invalidInnerTrace = false;
		loadSingleTraceSamples(singleTrace, topOrBottom, &offset);

		memcpy(innerRaisingBuf, &(singleTrace->getRaisingEdge()[offset]),
				nbOfSamples*sizeof(double));
		memcpy(innerFallingBuf, &(singleTrace->getFallingEdge()[offset]),
						nbOfSamples*sizeof(double));

		// 0th order interpolation for unknown samples
		interp0thOrder(innerRaisingBuf, bdrsInner);
		interp0thOrder(innerFallingBuf, bdrsInner);

		// averaging the 2 edges of the inner trace
		averageTraceSamples(innerRaisingBuf);
		averageTraceSamples(innerFallingBuf);
	}
	else{
		printf("ERROR: traceSide type unknown\n");
		vaLog.Print(vaError,"ERROR: traceSide type unknown\n");
		return (0);
	}

	// averaging two edges together
	status = averageTraces();
	if(status != 1)
		return 0;

	// calculating linear regression
	calculateLinearRegression();

	// return value OK
	return nbOfSamples;
}



/*************************************************************************
 * getCompensatedStdDev: 		returns 0 or 1 (0 -> error / 1 -> OK)
 *
 *
 *   								     -------------------------------\
 *										/   1    \---|n-1
 * 							stddev = _  / -----   >     (yi - comp(y))^2
 * 								      \ /  n-1   /---|i=0
 * 								       \/
 *
 * 							yi = value in the averageTraceBuf
 * 							compavg = linear regression compensated
 * 									  averageTraceBuf value
 *
 * 							(compavg = ax + b = slope*x + yintercept)
 *
 * **********************************************************************/
double BDRStraceCharCalculator::getCompensatedStdDev(){

	double var = 0.0;
	double compy = 0.0;
	int i = 0;

	// No valid trace and therefore no average trace
	if(invalidOuterTrace && invalidInnerTrace){
		return -1.0;
	}

	// calculate variance
	for(i=0; i<nbOfSamples; i++){
		compy = slope*i + yintercept;
		var += pow((averageTraceBuf[i] - compy), 2);
	}
	var = var/(nbOfSamples - 1);

	// determine and return the standard deviation
	return sqrt(var);
}


/*************************************************************************
 * getMaxMagnitude: calculates the maximal minus the minimal magnitude
 * 					of the signal over nbOfSamples samples
 * **********************************************************************/
double BDRStraceCharCalculator::getMaxMagnitude(){

	double min = DBL_MAX;
	double max = dWrongPixelValue;
	int i = 0;

	// No valid trace and therefore no average trace
	if(invalidOuterTrace && invalidInnerTrace){
		return -1.0;
	}

	// find the maximal and minimal value in the trace
	for(i=0; i<nbOfSamples; i++){
		if(averageTraceBuf[i] > max)
			max = averageTraceBuf[i];
		else if(averageTraceBuf[i] < min)
			min = averageTraceBuf[i];
	}

	// determine and return maximal magnitude
    return (max - min);
}



/*************************************************************************
 * loadTopSamples:			Define offset for the top samples of the
 * 							inner and outer trace
 * **********************************************************************/
void BDRStraceCharCalculator::loadTopSamples(pBDRStraceExtracted outerTrace,
												pBDRStraceExtracted innerTrace,
												long *outerOffset,
												long *innerOffset){

	// determine the difference of the traces beginnings
	int startDelta = outerTrace->getStartIndex() - innerTrace->getStartIndex();
	// get number of samples to consider from project.ini
	nbOfSamples = vaParameters.getNbOfConsideredSamples();

	// outer trace begins later
	if(startDelta >= 0){
		*outerOffset = 0;
		*innerOffset = startDelta;
		//trace shorter as bdrsDEFAULT_NBOFSAMPLES
		if(outerTrace->getTraceLength() < vaParameters.getNbOfConsideredSamples()){
			nbOfSamples = outerTrace->getTraceLength();
		}
	}
	// inner trace begins later
	else{
		*outerOffset = -startDelta;
		*innerOffset = 0;
		//trace shorter as bdrsDEFAULT_NBOFSAMPLES
		if(innerTrace->getTraceLength() < vaParameters.getNbOfConsideredSamples()){
			nbOfSamples = innerTrace->getTraceLength();
		}
	}

	return;
}



/*************************************************************************
 * loadBottomSamples:		Define offset for the top samples of the
 * 							inner and outer trace
 * **********************************************************************/
void BDRStraceCharCalculator::loadBottomSamples(pBDRStraceExtracted outerTrace,
												 pBDRStraceExtracted innerTrace,
												 long *outerOffset,
												 long *innerOffset){

	// determine the difference between the trace lengths
	int lengthDelta = outerTrace->getTraceLength() - innerTrace->getTraceLength();

	// both traces contain more samples than number of considered samples
	if((outerTrace->getTraceLength() >= vaParameters.getNbOfConsideredSamples()) &&
			(innerTrace->getTraceLength() >= vaParameters.getNbOfConsideredSamples())){
		nbOfSamples = vaParameters.getNbOfConsideredSamples();
		*outerOffset = outerTrace->getTraceLength() - nbOfSamples;
		*innerOffset = innerTrace->getTraceLength() - nbOfSamples;
	}
	else {
		//less samples than bdrsDEFAULT_NBOFSAMPLES and outer trace longer or equal
		if(lengthDelta >= 0){
			*outerOffset = lengthDelta;
			*innerOffset = 0;
			nbOfSamples = innerTrace->getTraceLength();
		}
		//less samples than bdrsDEFAULT_NBOFSAMPLES and inner trace longer
		else {
			*outerOffset = 0;
			*innerOffset = -lengthDelta;
			nbOfSamples = outerTrace->getTraceLength();
		}
	}
	return;
}


/*************************************************************************
 * loadSingleTraceSamples: 	Define offset for the top samples of the
 * 							inner or outer trace
 * **********************************************************************/
void BDRStraceCharCalculator::loadSingleTraceSamples(pBDRStraceExtracted trace,
													 	TraceSide topOrBottom,
														long *offset){

	// Short trace treatment
	if(trace->getTraceLength() < vaParameters.getNbOfConsideredSamples()){
		nbOfSamples = trace->getTraceLength();
		*offset = 0;
		return;
	}

	// Normal treatment
	if(topOrBottom == bdrsTop){
		nbOfSamples = vaParameters.getNbOfConsideredSamples();
		*offset = 0;
	}
	else if(topOrBottom == bdrsBottom){
		nbOfSamples = vaParameters.getNbOfConsideredSamples();
		*offset = trace->getTraceLength() - vaParameters.getNbOfConsideredSamples();
	}
	else{
		printf("ERROR: traceSide type unknown\n");
		vaLog.Print(vaError,"ERROR: traceSide type unknown\n");
	}

	return;
}


/*************************************************************************
 * interp0thOrder:  replace the -1 values with 0th order interpolation
 * 					!! if trace contains only -1 -> nothing is done
 * **********************************************************************/
void BDRStraceCharCalculator::interp0thOrder(double *edgeBuffer,
												TraceSide outerOrInner){
	int nS = 0;
	int i = 0;
	bool noValidSample = true;

	// 0th order interpolation for unknown samples
	while(nS < nbOfSamples && edgeBuffer[nS] <= 0){
		nS++;
	}

	//interpolate the first wrong values
    if(nS < nbOfSamples){
        for(i=0; i<nS; i++){
        	edgeBuffer[i] = edgeBuffer[nS];
        }
	}
	//interpolate in the middle of the trace
	for(i=nS; i<nbOfSamples; i++){
		noValidSample = false;
   		if (edgeBuffer[i] <= 0){
   			edgeBuffer[i] = edgeBuffer[i-1];
   		}
	}

	// set trace invalid if no valid sample in edge
	if(noValidSample)
		setTraceInvalid(outerOrInner);

	return;
}


/*************************************************************************
 * averageTraceSamples:			The values in the edgeBuffer are averaged
 * **********************************************************************/
void BDRStraceCharCalculator::averageTraceSamples(double *edgeBuffer){

	double sum = 0.0;
	double newEdgeBuf[nbOfSamples];

	// border treatment of averaging
	for(int i=0; i < bdrsDEFAULT_SAMPLE_AVERAGING; i++){
		sum = 0.0;

		for(int k = 0; k <= i; k++){
			sum += edgeBuffer[k];
		}
		newEdgeBuf[i] = sum/(i+1);
	}

	// averaging in the middle and end of the edge
	for(int j=bdrsDEFAULT_SAMPLE_AVERAGING; j<nbOfSamples; j++){

		sum = 0.0;
		for(int k = (j - bdrsDEFAULT_SAMPLE_AVERAGING + 1); k <= j; k++){
			sum += edgeBuffer[k];
		}
		newEdgeBuf[j] = sum/bdrsDEFAULT_SAMPLE_AVERAGING;
	}

	// copy the calculated local buffer to edgeBuffer
	memcpy(edgeBuffer, &newEdgeBuf[0],
	           nbOfSamples*sizeof(double));

	return;
}


/*************************************************************************
 * averageTraces: 		average the traces of a double trace together
 * 						return 0 (error, no averaging possible) or 1 (OK)
 * **********************************************************************/
int BDRStraceCharCalculator::averageTraces(){

	int nbOfEdges = 4;
	int i = 0;

	// treatment for invalid inner trace
	if(!invalidOuterTrace && invalidInnerTrace){
		nbOfEdges = 2;
		for(i=0; i<nbOfSamples; i++){
			averageTraceBuf[i] = (outerRaisingBuf[i] + outerFallingBuf[i]) / nbOfEdges;
		}
	}
	// treatment for invalid outer trace
	else if(!invalidInnerTrace && invalidOuterTrace){
		nbOfEdges = 2;
		for(i=0; i<nbOfSamples; i++){
			averageTraceBuf[i] = (innerRaisingBuf[i] + innerFallingBuf[i]) / nbOfEdges;
		}
	}
	// treatment for no invalid trace
	else if(!invalidInnerTrace && !invalidOuterTrace){
		for(i=0; i<nbOfSamples; i++){
			averageTraceBuf[i] = (outerRaisingBuf[i] + outerFallingBuf[i] +
								innerRaisingBuf[i] + innerFallingBuf[i]) / nbOfEdges;
		}
	}
	// if both traces invalid return invalid statement
	else{
		return 0;
	}

	return 1;
}

/*************************************************************************
 * calculateLinearRegression:        Function: y = ax + b
 *
 *
 * 									a = rxy(sy/sx)         //slope
 * 									b = avg(y) - a*avg(x)  //yintercept
 *
 * 											  sxy
 * 									rxy =  ---------
 * 											 sx*sy
 *
 *											1    \---|n-1
 * 									sxy = -----	  >		 (xi - avg(x))(yi - avg(y))
 * 										   n-1   /---|i=0
 *
 *
 * 										     -------------------------------\
 *											/   1    \---|n-1
 * 									sx = _  / -----   >     (xi - avg(x))^2
 * 									      \ /  n-1   /---|i=0
 * 									       \/
 *
 *
 * 										     -------------------------------\
 *											/   1    \---|n-1
 * 									sy = _  / -----   >     (yi - avg(y))^2
 * 									      \ /  n-1   /---|i=0
 * 									       \/
 *
 *
 * **********************************************************************/
void BDRStraceCharCalculator::calculateLinearRegression(){

	double avgx = 0.0;
	double avgy = 0.0;
	double sx = 0.0;
	double sy = 0.0;
	double sxy = 0.0;
	double rxy = 0.0;
	int i = 0;

	// no valid trace and therefore no average trace
	if(invalidOuterTrace && invalidInnerTrace)
		return;

	// calculate mean x
	avgx = ((double)(nbOfSamples - 1))/2;

	// calculate mean y
	for(i=0; i<nbOfSamples; i++){
		avgy += averageTraceBuf[i];
	}
	avgy = avgy/nbOfSamples;

	// calculate sx, sy, sxy
	for(i=0; i<nbOfSamples; i++){
		sxy += (i - avgx)*(averageTraceBuf[i] - avgy);
		sx += pow((i - avgx), 2);
		sy += pow((averageTraceBuf[i] - avgy), 2);
	}
	sxy = sxy/(nbOfSamples - 1);
	sx = sqrt(sx/(nbOfSamples - 1));
	sy = sqrt(sy/(nbOfSamples - 1));

	// calculate rxy
	rxy = sxy/(sx*sy);

	// calculate slope and y-intercept
	slope = rxy*(sy/sx);
	yintercept = avgy - slope*avgx;

	return;
}


/*************************************************************************
 * setTraceInvalid: 		Is used to set traces with to much
 * 							dWrongPixelvalues invalid
 * **********************************************************************/
void BDRStraceCharCalculator::setTraceInvalid(TraceSide outerOrInner){

	if(outerOrInner == bdrsOuter){
		invalidOuterTrace = true;
	}
	else if(outerOrInner == bdrsInner){
		invalidInnerTrace = true;
	}
	else{
		printf("ERROR: traceSide type unknown\n");
		vaLog.Print(vaError,"ERROR: traceSide type unknown\n");
	}

	return;
}
