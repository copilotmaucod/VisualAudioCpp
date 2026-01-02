////////////////////////////////////////////////////////////
// OpenCL code for Boosting VisualAudio
//
// EIA-FR / Jérémy Singy
// Spring 2012
////////////////////////////////////////////////////////////

/// Constant parameters (in whole program)
typedef struct ConstParams
{
    int width;                      ///< Width of the ring image (from config)
    int resizeFactor;               ///< From config (decimationFactor)
    int cracksNbCol;                ///< From BDRS
    int nbTracesMax;                ///< Maximum traces number
} ConstParams;

//----------------------------------------------------------
int getLocalisatorNextMin(__global int* localisator, int currentIndex, int iLocalisatorMaxIndex, int iLocalisatorTolerance)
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
int getLocalisatorNextMax(__global int* localisator, int currentIndex, int iLocalisatorMaxIndex, int iLocalisatorTolerance)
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
int localiseMinMax(__global int* localisator, int iLocalisatorSize, int iLocalisatorMaxIndex,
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
///
/// Naive all-in-one version
////////////////////////////////////////////////////////////
__kernel void kernelDeriv1D(__global uchar* srcLines, __global const uchar* cracksDefinition, __global int* derivative,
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
    
    //nbTraces[i] = localiseMinMax(derivative + i * width, localisatorSize, localisatorMaxIndex,
    //                             dstMax + i * params->nbTracesMax, dstMin + i * params->nbTracesMax, width, localisatorTolerance);
}

////////////////////////////////////////////////////////////
/// Reset pixels that aren't on the current chunk
////////////////////////////////////////////////////////////
__kernel void resetPixels(__global uchar* srcLines, __global const uchar* cracksDefinition,
                              __constant ConstParams* params,
                              int nbLines, int decimatedRingLeftBorder, int absoluteIndexFrom, int crtChunkNb)
{
    int i = get_global_id(0);
    int width = params->width;
    int resizeFactor = params->resizeFactor;
    int cracksNbCol = params->cracksNbCol;
    int nbCol = width / resizeFactor;
    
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
}

////////////////////////////////////////////////////////////
/// Initialize the derivative approximtion for first/last elements
////////////////////////////////////////////////////////////
__kernel void initDerivative(__global uchar* srcLines, __global int* derivative,
                              __constant ConstParams* params, int localisatorSize)
{
    int i = get_global_id(0);
    int width = params->width;
    
    derivative[i * width + localisatorSize] = 0;

    // Initialisation of the derivative for the start/end of the line
    for(int j = 0; j < localisatorSize; ++j)
    {
        derivative[i * width + localisatorSize] += srcLines[i * width + localisatorSize + j + 1]
                                                 - srcLines[i * width + j];
        derivative[i * width + j] = 0;              // First cols
        derivative[i * width + width - j - 1] = 0;  // Last cols
    }
}

////////////////////////////////////////////////////////////
/// First part of the derivative approximation
/// (parallelized sum from srcLines, 1D version)
////////////////////////////////////////////////////////////
__kernel void approxDerivative1D(__global uchar* srcLines, __global int* derivative,
                                 __constant ConstParams* params, int localisatorSize)
{
    int i = get_global_id(0);
    int width = params->width;

    // Part derivative
    int end = width - localisatorSize;
    for(int j = localisatorSize + 1; j < end; ++j)
    {
        derivative[i * width + j] = srcLines[i * width + j - localisatorSize - 1]
                                  - srcLines[i * width + j - 1]
                                  - srcLines[i * width + j]
                                  + srcLines[i * width + j + localisatorSize];
    }
}

////////////////////////////////////////////////////////////
/// First part of the derivative approximation
/// (parallelized sum from srcLines, 2D version)
////////////////////////////////////////////////////////////
__kernel void approxDerivative2D(__global uchar* srcLines, __global int* derivative,
                                 __constant ConstParams* params, int localisatorSize)
{
    int i = get_global_id(0);
    int width = params->width;
    int crtLineId = i % width;
    
    // Part derivative
    if(crtLineId > localisatorSize && crtLineId < width - localisatorSize)
    {
        derivative[i] = srcLines[i - localisatorSize - 1]
                      - srcLines[i - 1]
                      - srcLines[i]
                      + srcLines[i + localisatorSize];
    }
}

////////////////////////////////////////////////////////////
/// Second part of the derivative approximation
/// Naive looping
////////////////////////////////////////////////////////////
__kernel void addPrevDerivative(__global int* derivative, __constant ConstParams* params, int localisatorSize)
{
    int i = get_global_id(0);
    int width = params->width;

    // Derivative approximation computation
    int end = width - localisatorSize;
    for(int j = localisatorSize + 1; j < end; ++j)
    {
        derivative[i * width + j] += derivative[i * width + j - 1];
    }
}

////////////////////////////////////////////////////////////
/// Find min/max over the computed derivative
////////////////////////////////////////////////////////////
__kernel void findMinMax(__global uchar* srcLines, __global int* derivative,
                         __global ushort* dstMax, __global ushort* dstMin, __global int* nbTraces,
                         __constant ConstParams* params,
                         int nbLines, int localisatorSize, int localisatorTolerance)
{
    int i = get_global_id(0);
    int width = params->width;
    int localisatorMaxIndex = width - localisatorSize - 1;
    
    nbTraces[i] = localiseMinMax(derivative + i * width, localisatorSize, localisatorMaxIndex,
                                 dstMax + i * params->nbTracesMax, dstMin + i * params->nbTracesMax, width, localisatorTolerance);
}

#define N_ELEMS 32
#define LOC 64
__kernel void findMinMax_test(__global uchar* srcLines, __global int* derivative,
                         __global ushort* dstMax, __global ushort* dstMin, __global int* nbTraces,
                         __constant ConstParams* params,
                         int nbLines, int localisatorSize, int localisatorTolerance)
{
    int i = get_global_id(0);
    int locId = get_local_id(0);
    int width = params->width;
    int localisatorMaxIndex = width - localisatorSize - 1;
    
    __global int* line = derivative + (i/LOC) * width;
    
    __local ushort maxLoc[2*LOC];
    __local ushort minLoc[2*LOC];
    __local int tracesLoc[LOC];
    
    int startLine = locId * N_ELEMS;
    int startIndex = locId * 2;
    
    int isRising = 1;
    int nTraces = 0;
    int xMin = 0;
    int xMax = 0;
    
    // Compute initialState
    //if((i/LOC) % width != 0)
        //isRising = line[0] > line[-1];
    
    for(int j = 0; j < N_ELEMS - 1; ++j)
    {
        if(isRising)
        {
            if(line[startLine + j + 1] < line[startLine + j])
            {
                //dstMax[xMax++] = j;
                maxLoc[startIndex + xMax++] = startLine + j;
                isRising = 0;
                
                nTraces++; // TODO
            }
        }
        else
        {
            if(line[startLine + j + 1] > line[startLine + j])
            {
                //dstMin[xMin++] = j;
                minLoc[startIndex + xMin++] = startLine + j;
                isRising = 1;
            }
        }
    }
    
    tracesLoc[locId] = nTraces;
    
    barrier(CLK_LOCAL_MEM_FENCE);
    
    if(locId == 0)
    {
        //nbTraces[i/LOC_SIZE] = locNbTraces[0] + locNbTraces[1] + locNbTraces[2] + locNbTraces[3];
        //int maxTraces = locNbTraces[0] + locNbTraces[1] + locNbTraces[2] + locNbTraces[3];
        
        int totalTraces = 0;
        
        int maxIndex = 0;
        int minIndex = 0;
        
        for(int j = 0; j < LOC; j += 1)
        {
            // TODO: not implemented
            if(maxLoc[j] != 0)
                dstMax[(i/LOC) * params->nbTracesMax + maxIndex++] = maxLoc[j];
            
            if(minLoc[j] != 0)
                dstMin[(i/LOC) * params->nbTracesMax + minIndex++] = minLoc[j];
            
            totalTraces += tracesLoc[j];
        }
        
        // TODO
        //dstMin[totalTraces] = width - 1; // the last trace and the end of line
        //dstMax[totalTraces] = width - 1; // to compute the minimum between
        
        nbTraces[i] = totalTraces;
    }
}

// Inclusive scan on single values
inline int scan1Inclusive(int srcElem, __local int* locData, uint size)
{
    uint pos = get_local_id(0);
    locData[pos] = 0;
    pos += size;
    locData[pos] = srcElem;

    for(uint offset = 1; offset < size; offset <<= 1)
    {
        barrier(CLK_LOCAL_MEM_FENCE);
        int t = locData[pos] + locData[pos - offset];
        barrier(CLK_LOCAL_MEM_FENCE);
        locData[pos] = t;
    }

    return locData[pos];
}

// Inclusive scan on vectors
// The array to be scanned is stored in work-item private memory as uint4
inline int4 scan4Inclusive(int4 data4, __local int* locData, uint size)
{
    // Level 0 inclusive scan (on single elements)
    data4.y += data4.x;
    data4.z += data4.y;
    data4.w += data4.z;

    // Level 1 exclusive scan (on vectors)
    int val = scan1Inclusive(data4.w, locData, size / 4) - data4.w;

    return (data4 + (int4)val);
}

////////////////////////////////////////////////////////////
/// Second part of the derivative approximation
/// Use the scan algorithm (the calculation is a prefix sum)
////////////////////////////////////////////////////////////
__kernel void derivativeScan(__global int4* dstDeriv, __global int4* srcLines, __local int* locData, uint size)
{
    // Load data
    int4 srcData4 = srcLines[get_global_id(0)];

    // Calculate scan
    int4 dstData4 = scan4Inclusive(srcData4, locData, size);

    // Write back
    dstDeriv[get_global_id(0)] = dstData4;
}
