////////////////////////////////////////////////////////////
// OpenCL code for Boosting VisualAudio
//
// EIA-FR / Jérémy Singy
// Spring 2012
////////////////////////////////////////////////////////////

// Constant parameters (in whole program)
typedef struct ConstParams
{
    int width;                      ///< Width of the ring image (from config)
    int resizeFactor;               ///< From config (decimationFactor)
    int cracksNbCol;                ///< From BDRS
} ConstParams;

//----------------------------------------------------------
int getLocalisatorNextMin(__global float* localisator, int currentIndex, int iLocalisatorMaxIndex, int iLocalisatorTolerance)
{
    while(localisator[currentIndex+1] >= localisator[currentIndex] && currentIndex < iLocalisatorMaxIndex)
        currentIndex++;

    while(currentIndex<iLocalisatorMaxIndex)
    {
        if(localisator[currentIndex+1] > localisator[currentIndex] && localisator[currentIndex] < -iLocalisatorTolerance)
        {
            return currentIndex;
        }

        currentIndex++;
    }

    return iLocalisatorMaxIndex;
}

//----------------------------------------------------------
int getLocalisatorNextMax(__global float* localisator, int currentIndex, int iLocalisatorMaxIndex, int iLocalisatorTolerance)
{
    while(localisator[currentIndex+1] <= localisator[currentIndex] && currentIndex < iLocalisatorMaxIndex)
        currentIndex++;
    
    while(currentIndex<iLocalisatorMaxIndex)
    {
        if(localisator[currentIndex+1] < localisator[currentIndex] && localisator[currentIndex] > iLocalisatorTolerance)
        {
            return currentIndex;
        }

        currentIndex++;
    }

    return iLocalisatorMaxIndex;
}

//----------------------------------------------------------
int localiseMinMax(__global float* localisator, int iLocalisatorSize, int iLocalisatorMaxIndex,
                           __global ushort* maxTab, __global ushort* minTab, int pixelPerLine, int iLocalisatorTolerance)
{
    short xMin = 1;
    short xMax = 1;
    int iNbOftraces = 0;
    int nextMax, nextMin;
    
    while(xMin < iLocalisatorMaxIndex)
    {
        maxTab[iNbOftraces] = xMax;
        minTab[iNbOftraces] = xMin;
        iNbOftraces++;
        
        xMax = getLocalisatorNextMax(localisator, xMin + 1, iLocalisatorMaxIndex, iLocalisatorTolerance);
        xMin = getLocalisatorNextMin(localisator, xMax + 1, iLocalisatorMaxIndex, iLocalisatorTolerance);

        if(iLocalisatorMaxIndex != xMin)
        {
            if(localisator[xMin] + localisator[xMax] > iLocalisatorSize*100)    // => abs((localisator(min)) trop petite
            {
                nextMax = getLocalisatorNextMax(localisator, xMin + 1, iLocalisatorMaxIndex, iLocalisatorTolerance);
                nextMin = getLocalisatorNextMin(localisator, xMin + 1, iLocalisatorMaxIndex, iLocalisatorTolerance);

                if(nextMin < nextMax)
                {
                    xMin = nextMin;
                }
            }

            if(localisator[xMin] + localisator[xMax] < -iLocalisatorSize*100)   // => localisator(max) trop petit
            {
                nextMax = getLocalisatorNextMax(localisator, xMax + 1, iLocalisatorMaxIndex, iLocalisatorTolerance);

                if(nextMax < xMin)
                {
                    xMax = nextMax;
                }
            }
        }
    }
    
    maxTab[iNbOftraces] = pixelPerLine - 1; // to compute the minimum between
    minTab[iNbOftraces] = pixelPerLine - 1; // the last trace and the end of line

    return iNbOftraces;
}

////////////////////////////////////////////////////////////
/// Perform the same computation as VisualAudio's
/// segmentor::computeLineDerivative() and localisator_tool::localiseMinMax()
/// for multiple lines.
////////////////////////////////////////////////////////////
__kernel void kernelDeriv1D(__global uchar* srcLines, __global const uchar* cracksDefinition, __global float* derivative,
                              __global ushort* dstMax, __global ushort* dstMin, __global int* nbTraces,
                              __constant ConstParams* params,
                              int nbLines, int decimatedRingLeftBorder, int absoluteIndexFrom,
                              int crtChunkNb, int localisatorSize, int localisatorTolerance)
{
    int i = get_global_id(0);
    int width = params->width;
    
    int resizeFactor = params->resizeFactor;
    int cracksNbCol = params->cracksNbCol;
    int nbCol = width / resizeFactor;
    
    int localisatorMaxIndex = width - localisatorSize - 1;

    // Get the current line index
    int crtLineIdx = i * width;

    // Reset the pixels that aren't part of the current chunk
    long totIncrement = cracksNbCol * ((absoluteIndexFrom + i) / resizeFactor) + decimatedRingLeftBorder;
    
    for(int j = 0; j < nbCol; ++j)
    {
        if(cracksDefinition[totIncrement + j] != crtChunkNb + 1)
            for(int k = 0; k < resizeFactor; ++k)
                srcLines[crtLineIdx + k] = 0;

        crtLineIdx += resizeFactor;
    }
    
    derivative[i * width + localisatorSize] = 0;

    // Initialisation of the derivative for the start/end of the line
    for(int j = 0; j < localisatorSize; ++j)
    {
        derivative[i * width + localisatorSize] += srcLines[i * width + localisatorSize + j + 1]
                                                 - srcLines[i * width + j]; // First cols
        derivative[i * width + j] = 0;
        derivative[i * width + width - j - 1] = 0;                          // Last cols
    }

    // Derivative approximation computation
    int end = width - localisatorSize;
    for(int j = localisatorSize + 1; j < end; ++j)
    {
        derivative[i * width + j] = derivative[i * width + j - 1]
                                  + srcLines[i * width + j - localisatorSize - 1]
                                  - srcLines[i * width + j - 1]
                                  - srcLines[i * width + j]
                                  + srcLines[i * width + j + localisatorSize];
    }
    
    nbTraces[i] = localiseMinMax(derivative + i * width, localisatorSize, localisatorMaxIndex,
                                 dstMax + i * (width / 4), dstMin + i * (width / 4), width, localisatorTolerance);
}
