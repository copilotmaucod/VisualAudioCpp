////////////////////////////////////////////////////////////
/// OpenCL code for Boosting VisualAudio (tests)
///
/// EIA-FR / Jérémy Singy
/// Spring 2012
////////////////////////////////////////////////////////////

// Compute a derivative (normal 2D implementation)
__kernel void kernelDeriv2D(__global const uchar* src, __global float* dst, const int width, const int nbSamples)
{
    // Get the index of the current element to be processed
    int j = get_global_id(0);
    int i = get_global_id(1);
    
    // Computing example similar to what's done in VisualAudio's computeLineDerivative()
    dst[i * width + j] = src[i * width + j - nbSamples + 1]
                       - src[i * width + j - 1]
                       - src[i * width + j]
                       + src[i * width + j + nbSamples - 1];
}

// Compute a derivative (2D - using integers)
__kernel void kernelDeriv2D_int(__global const uchar* src, __global int* dst, const int width, const int nbSamples)
{
    // Get the index of the current element to be processed
    int j = get_global_id(0);
    int i = get_global_id(1);
    
    // Computing example similar to what's done in VisualAudio's computeLineDerivative()
    dst[i * width + j] = src[i * width + j - nbSamples + 1]
                       - src[i * width + j - 1]
                       - src[i * width + j]
                       + src[i * width + j + nbSamples - 1];
}

// Compute a derivative (2D - copy values in local memory)
__kernel void kernelDeriv2D_local(__global const uchar* src, __global float* dst, __local float* tempRes, const int width, const int nbSamples,
                                  const int start, const int end)
{
    // Get the index of the current element to be processed
    int j = get_global_id(0);
    int i = get_global_id(1);
    int locj = get_local_id(0);
    int loci = get_local_id(1);
    
    if(j < start || j > end)
        return;
    
    //__local float test[16*16];
    
    // Computing example similar to what's done in VisualAudio's computeLineDerivative()
    tempRes[loci * 16 + locj] = src[i * width + j - nbSamples + 1]
                       - src[i * width + j - 1]
                       - src[i * width + j]
                       + src[i * width + j + nbSamples - 1];
    
    dst[i * width + j] = tempRes[loci * 16 + locj];
}

// Compute a derivative (2D - copy values in local memory, inverted i-j)
__kernel void kernelDeriv2D_localinv(__global const uchar* src, __global float* dst, __local float* tempRes, const int width, const int nbSamples,
                                  const int start, const int end)
{
    // Get the index of the current element to be processed
    int i = get_global_id(0);
    int j = get_global_id(1);
    int loci = get_local_id(0);
    int locj = get_local_id(1);
    
    if(j < start || j > end)
        return;
    
    // Computing example similar to what's done in VisualAudio's computeLineDerivative()
    tempRes[loci * 16 + locj] = src[i * width + j - nbSamples + 1]
                       - src[i * width + j - 1]
                       - src[i * width + j]
                       + src[i * width + j + nbSamples - 1];
    
    dst[i * width + j] = tempRes[loci * 16 + locj];
}

// Compute a derivative (2D -  using integers with pointers manual optimization)
__kernel void kernelDeriv2D_intptr(__global const uchar* src, __global int* dst, const int width, const int nbSamples)
{
    // Get the index of the current element to be processed
    int j = get_global_id(0);
    int i = get_global_id(1);
    
    const int offset = i * width;
    __global uchar* crtLine = src + offset;
    __global uchar* crtLineSub = crtLine - nbSamples + 1;
    __global uchar* crtLineAdd = crtLine + nbSamples - 1;
    
    // Computing example similar to what's done in VisualAudio's computeLineDerivative()
    dst[i * width + j] = crtLineSub[j]
                       - crtLine[j - 1]
                       - crtLine[j]
                       + crtLineAdd[j];
}

// Compute a derivative (only 1 work-item per line)
__kernel void kernelDeriv1D(__global const uchar* src, __global float* dst, const int width, const int nbSamples)
{
    // Get the index of the current element to be processed
    int i = get_global_id(0);
    //int start = nbSamples;
    
    // Computing example similar to what's done in VisualAudio's computeLineDerivative()
    for(int j = nbSamples; j < width - nbSamples; ++j)
    {
        dst[i * width + j] = src[i * width + j - nbSamples + 1]
                           - src[i * width + j - 1]
                           - src[i * width + j]
                           + src[i * width + j + nbSamples - 1];
    }
}

// Compute a derivative (only 1 work-item per line, copy to private memory for each items)
__kernel void kernelDeriv1D_private(__global const uchar* src, __global float* dst, const int width, const int nbSamples)
{
    // Get the index of the current element to be processed
    int i = get_global_id(0);
    int test[2048];
    
    // Computing example similar to what's done in VisualAudio's computeLineDerivative()
    for(int j = nbSamples; j < width - nbSamples; ++j)
    {
        test[j] = src[i * width + j - nbSamples + 1]
                - src[i * width + j - 1]
                - src[i * width + j]
                + src[i * width + j + nbSamples - 1];
    }
    
    for(int j2 = nbSamples; j2 < width - nbSamples; ++j2)
        dst[i * width + j2] = test[j2];    
}

// Compute a derivative (only 1 work-item per line, copy to private memory for each items)
__kernel void kernelDeriv1D_private2(__global const uchar* src, __global float* dst, const int width, const int nbSamples)
{
    // Get the index of the current element to be processed
    int i = get_global_id(0);
    uchar test[2048];
    
    for(int j2 = 0; j2 < 2048; ++j2)
        test[j2] = src[i * width + j2];
    
    // Computing example similar to what's done in VisualAudio's computeLineDerivative()
    for(int j = nbSamples; j < width - nbSamples; ++j)
    {
        dst[i * width + j] = test[j - nbSamples + 1]
                           - test[j - 1]
                           - test[j]
                           + test[j + nbSamples - 1];
    }
}