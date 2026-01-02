#ifndef CPUIMPL
#define CPUIMPL

#include <iostream>

////////////////////////////////////////////////////////////
// Different CPU reference implementation to test against 
// GPU versions
//
// Generic as much as possible, in order to test with different types
////////////////////////////////////////////////////////////

namespace cpu
{

////////////////////////////////////////////////////////////
// Simple computing test, similar to a part of the derivative
// computation in VisualAudio (first tests)
////////////////////////////////////////////////////////////
template <typename SrcType, typename DstType>
void computingTest(const SrcType* src, DstType* dst, int nbLines, int nbCols, int nbSamples)
{
    const int stop  = nbCols - nbSamples;

    for(int i = 0; i < nbLines; ++i)
    {
        for(int j = nbSamples; j < stop; ++j)
        {
            dst[i * nbCols + j] = src[i * nbCols + j - nbSamples + 1]
                                - src[i * nbCols + j - 1]
                                - src[i * nbCols + j]
                                + src[i * nbCols + j + nbSamples - 1];
        }
    }
}

template <typename LocType>
int getLocalisatorNextMin(LocType* localisator, int currentIndex, int iLocalisatorMaxIndex, int iLocalisatorTolerance)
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

template <typename LocType>
int getLocalisatorNextMax(LocType* localisator, int currentIndex, int iLocalisatorMaxIndex, int iLocalisatorTolerance)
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

template <typename LocType, typename DstType>
int localiseMinMax(LocType* localisator, int iLocalisatorSize, int iLocalisatorMaxIndex, DstType* maxTab, DstType* minTab, int pixelPerLine, int iLocalisatorTolerance)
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
// Perform the same computation as VisualAudio's
// segmentor::computeLineDerivative() and localisator_tool::localiseMinMax()
// for multiple lines.
//
// Bunch of parameters, to be similar to the OpenCL implementation...
////////////////////////////////////////////////////////////
template <typename SrcType, typename DstType, typename MaxMinT>
void derivative(SrcType* srcLines, const unsigned char* cracksDefinition, DstType* derivative, MaxMinT* dstMax, MaxMinT* dstMin, int* nbTraces,
                int width, int resizeFactor, int cracksNbCol,
                int nbLines, int decimatedRingLeftBorder, int absoluteIndexFrom,
                int crtChunkNb, int localisatorSize, int localisatorTolerance)
{
    int nbCol = width / resizeFactor;
    int localisatorMaxIndex = width - localisatorSize - 1;

    // Precomputing for a determined number of lines
    for(int i = 0; i < nbLines; ++i)
    {
        SrcType* crtLinePtr = srcLines + i * width;

        // Reset the pixels that aren't part of the current chunk
        long totIncrement = cracksNbCol * ((absoluteIndexFrom + i) / resizeFactor) + decimatedRingLeftBorder;
        for(int j = 0; j < nbCol; ++j)
        {
            if(cracksDefinition[totIncrement + j] != crtChunkNb + 1)
                memset(crtLinePtr, 0, resizeFactor);

            crtLinePtr += resizeFactor;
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

        // Finally, compute min/max
        nbTraces[i] = localiseMinMax(derivative + i * width, localisatorSize, localisatorMaxIndex, dstMax + i * 64, dstMin + i * 64, width, localisatorTolerance);
    }
}

} // namespace cpu

#endif // CPUIMPL
