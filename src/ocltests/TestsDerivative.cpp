#include "ocltests/TestsDerivative.h"
#include "ocltests/CpuImpl.h"
#include "oclutils/OclUtils.h"

#include <iostream>

TestsDerivative::TestsDerivative(const std::string& srcFile, int nLines, int nCols, int nSamples) :
oclHandler(srcFile),
nbLines(nLines),
nbCols(nCols),
nbSamples(nSamples),
idxFrom(0),
decimatedRingLeftBorder(1),
absIndexFrom(0),
crtChunkNb(0),
localisatorTol(55),
nbTracesMax(64),
lines(new unsigned char[nLines * nCols]),
linesHost(new unsigned char[nLines * nCols]),
cracksDef(new unsigned char[4096 * 2081]),
derivativeHostFloat(new float[nLines * nCols]),
derivativeHostInt(new int[nLines * nCols]),
maxTab(new unsigned short[nLines * nCols / 4]),
minTab(new unsigned short[nLines * nCols / 4]),
nbTraces(new int[nLines]),
maxTabHost(new unsigned short[nLines * nCols / 4]),
minTabHost(new unsigned short[nLines * nCols / 4]),
nbTracesHost(new int[nLines])
{
    // Initializes src lines with some values and reset destinations
    for(int i = 0; i < nLines * nCols; ++i)
    {
        lines[i] = i * 3 % 128;
        linesHost[i] = i * 3 % 128;
        derivativeHostFloat[i] = 1;
        derivativeHostInt[i] = 1;
    }

    // Initializes the cracks definition
    for(int i = 0; i < 4096; ++i)
        for(int j = 0; j < 2081; ++j)
            cracksDef[i * 2081 + j] = i % 15 + 1;

    bufLines = oclHandler.createBuffer<unsigned char>(CL_MEM_READ_WRITE, nbLines * nbCols);
    bufCracks = oclHandler.createBuffer<unsigned char>(CL_MEM_READ_ONLY, 4096 * 2081);

    bufDerivPart = oclHandler.createBuffer<int>(CL_MEM_READ_WRITE, nbLines * nbCols);
    bufDerivInt = oclHandler.createBuffer<int>(CL_MEM_READ_WRITE, nbLines * nbCols);
    bufMax = oclHandler.createBuffer<unsigned short>(CL_MEM_WRITE_ONLY, nbLines * nbTracesMax);
    bufMin = oclHandler.createBuffer<unsigned short>(CL_MEM_WRITE_ONLY, nbLines * nbTracesMax);
    bufNbTraces = oclHandler.createBuffer<int>(CL_MEM_WRITE_ONLY, nbLines);

    global1D = cl::NDRange(nbLines);
    offset1D = cl::NDRange(0);

    oclHandler.copyToBuffer(cracksDef, bufCracks, 4096 * 2081, true);

    int resizeFact = 16;
    int cracksNbCol = 1;
    ConstParams params = {nbCols, resizeFact, cracksNbCol, nbTracesMax};
    bufConst = oclHandler.createBuffer<ConstParams>(CL_MEM_READ_ONLY, 1);
    oclHandler.copyToBuffer(&params, bufConst, 1, true);

    // Create kernels and set arguments
    oclHandler.createKernel("resetPixels", kernelReset);
    KernelParam(kernelReset) << bufLines << bufCracks
                             << bufConst
                             << nbLines << decimatedRingLeftBorder << absIndexFrom << crtChunkNb;

    oclHandler.createKernel("initDerivative", kernelInitDeriv);
    KernelParam(kernelInitDeriv) << bufLines << bufDerivPart
                                 << bufConst << nbSamples;

    oclHandler.createKernel("approxDerivative2D", kernelPartDeriv);
    KernelParam(kernelPartDeriv) << bufLines << bufDerivPart
                                 << bufConst << nbSamples;

    const unsigned int WORKGROUP_SIZE = 512;//256;
    oclHandler.createKernel("derivativeScan", kernelApproxDeriv);
    KernelParam(kernelApproxDeriv) << bufDerivInt << bufDerivPart
                                   << cl::__local(2 * WORKGROUP_SIZE * sizeof(int)) << nbCols;


    oclHandler.createKernel("findMinMax", kernelDerivPart);
    KernelParam(kernelDerivPart) << bufLines << bufDerivInt
                                 << bufMax << bufMin << bufNbTraces
                                 << bufConst
                                 << nbLines << nbSamples << localisatorTol;

    // Show information about the current OpenCL installation / devices
    //oclHandler.printEnvInfo();
}

//----------------------------------------------------------
TestsDerivative::~TestsDerivative()
{
    delete [] nbTracesHost;
    delete [] minTabHost;
    delete [] maxTabHost;
    delete [] nbTraces;
    delete [] minTab;
    delete [] maxTab;

    delete [] derivativeHostInt;
    delete [] derivativeHostFloat;

    delete [] cracksDef;
    delete [] linesHost;
    delete [] lines;
}

//----------------------------------------------------------
void TestsDerivative::resetSource()
{
    // Reinitialize src lines
    for(int i = 0; i < nbLines * nbCols; ++i)
    {
        lines[i] = i * 3 % 128;
        linesHost[i] = i * 3 % 128;
    }
}

//----------------------------------------------------------
void TestsDerivative::computeGpuScan(const cl::NDRange& local)
{
    const unsigned int WORKGROUP_SIZE = 512;

    // Push buffers
    oclHandler.copyToBuffer(lines, bufLines, nbLines * nbCols, false);

    // Launch kernels
    oclHandler.callKernel(kernelReset, global1D, local, offset1D);
    oclHandler.callKernel(kernelInitDeriv, global1D, local, offset1D);

    oclHandler.callKernel(kernelPartDeriv, cl::NDRange(nbLines * nbCols), cl::NDRange(256), cl::NDRange(0));
    oclHandler.callKernel(kernelApproxDeriv, cl::NDRange(nbLines * nbCols / 4), cl::NDRange(WORKGROUP_SIZE), cl::NDRange(0));

    oclHandler.callKernel(kernelDerivPart, global1D, local, offset1D);

    // TODO for test version
    //oclHandler.callKernel(kernelDerivPart, cl::NDRange(nbLines * 64), cl::NDRange(64), offset1D);

    // Get results
    oclHandler.copyFromBuffer(bufMax, maxTab, nbLines * nbTracesMax, false);
    oclHandler.copyFromBuffer(bufMin, minTab, nbLines * nbTracesMax, false);
    oclHandler.copyFromBuffer(bufNbTraces, nbTraces, nbLines, true);

    // test
    //oclHandler.copyFromBuffer(bufDerivInt, derivativeHostInt, nbLines * nbCols, true);
    //oclHandler.copyFromBuffer(bufDerivPart, derivativeHostInt, nbLines * nbCols, true);
}

//----------------------------------------------------------
void TestsDerivative::computeGpuSplitted(const cl::NDRange& local)
{
    // Create kernels and set arguments
    oclHandler.createKernel("resetPixels", kernelReset);
    KernelParam(kernelReset) << bufLines << bufCracks
                             << bufConst
                             << nbLines << decimatedRingLeftBorder << absIndexFrom << crtChunkNb;

    oclHandler.createKernel("initDerivative", kernelInitDeriv);
    KernelParam(kernelInitDeriv) << bufLines << bufDerivPart//bufDerivInt
                                 << bufConst << nbSamples;

    oclHandler.createKernel("approxDerivative1D", kernelPartDeriv);
    KernelParam(kernelPartDeriv) << bufLines << bufDerivPart//bufDerivInt
                                 << bufConst << nbSamples;

    oclHandler.createKernel("addPrevDerivative", kernelApproxDeriv);
    KernelParam(kernelApproxDeriv) << bufDerivPart//bufDerivInt
                                   << bufConst << nbSamples;

    oclHandler.createKernel("findMinMax", kernelDerivPart);
    KernelParam(kernelDerivPart) << bufLines << bufDerivPart
                                 << bufMax << bufMin << bufNbTraces
                                 << bufConst
                                 << nbLines << nbSamples << localisatorTol;

    // Push buffers
    oclHandler.copyToBuffer(lines, bufLines, nbLines * nbCols, true);

    // Launch kernels
    oclHandler.callKernel(kernelReset, global1D, local, offset1D);
    oclHandler.callKernel(kernelInitDeriv, global1D, local, offset1D);

    oclHandler.callKernel(kernelPartDeriv, global1D, local, offset1D);
    oclHandler.callKernel(kernelApproxDeriv, global1D, local, offset1D);

    oclHandler.callKernel(kernelDerivPart, global1D, local, offset1D);

    // Get results
    oclHandler.copyFromBuffer(bufMax, maxTab, nbLines * nbTracesMax, true);
    oclHandler.copyFromBuffer(bufMin, minTab, nbLines * nbTracesMax, true);
    oclHandler.copyFromBuffer(bufNbTraces, nbTraces, nbLines, true);
}

//----------------------------------------------------------
void TestsDerivative::computeGpuNormal(const cl::NDRange& local)
{
    // Create kernel and set arguments
    oclHandler.createKernel("kernelDeriv1D", kernelDeriv);
    KernelParam(kernelDeriv) << bufLines << bufCracks << bufDerivInt
                             << bufMax << bufMin << bufNbTraces
                             << bufConst
                             << nbLines << decimatedRingLeftBorder << absIndexFrom
                             << crtChunkNb << nbSamples << localisatorTol;

    // Push buffers
    oclHandler.copyToBuffer(lines, bufLines, nbLines * nbCols, true);

    // Launch kernel
    oclHandler.callKernel(kernelDeriv, global1D, local, offset1D);

    // Get results
    oclHandler.copyFromBuffer(bufMax, maxTab, nbLines * nbTracesMax, true);
    oclHandler.copyFromBuffer(bufMin, minTab, nbLines * nbTracesMax, true);
    oclHandler.copyFromBuffer(bufNbTraces, nbTraces, nbLines, true);
}

//----------------------------------------------------------
void TestsDerivative::computeCpuFloat()
{
    cpu::derivative(linesHost, cracksDef, derivativeHostFloat, maxTabHost, minTabHost, nbTracesHost,
                    nbCols, 16, 1,
                    nbLines, decimatedRingLeftBorder, absIndexFrom,
                    crtChunkNb, nbSamples, localisatorTol);
}

void TestsDerivative::computeCpuInt()
{
    cpu::derivative(linesHost, cracksDef, derivativeHostInt, maxTabHost, minTabHost, nbTracesHost,
                    nbCols, 16, 1,
                    nbLines, decimatedRingLeftBorder, absIndexFrom,
                    crtChunkNb, nbSamples, localisatorTol);
}

//----------------------------------------------------------
bool TestsDerivative::testMaxMin()
{
    bool endMax = false;
    bool endMin = false;

    for(int i = 0; i < nbLines; ++i)
    {
        if(nbTraces[i] != nbTracesHost[i])
        {
            std::cout << "\nERROR: different nbTraces in line " << i << ": " << nbTraces[i] << " vs " << nbTracesHost[i] << std::endl;
            return false;
        }

        int end = nbTraces[i];

        for(int j = 0; j < end; ++j)
        {

            if(!endMax && maxTab[i * nbTracesMax + j] != maxTabHost[i * nbTracesMax + j])
            {
                std::cout << "\nERROR: max values (" << i << "," << j << "): " << maxTab[i * nbTracesMax + j]
                          << " vs " << maxTabHost[i * nbTracesMax + j] << std::endl;
                endMax = true;
            }

            if(!endMin && minTab[i * nbTracesMax + j] != minTabHost[i * nbTracesMax + j])
            {
                std::cout << "\nERROR: min values (" << i << "," << j << "): " << minTab[i * nbTracesMax + j]
                          << " vs " << minTabHost[i * nbTracesMax + j] << std::endl;
                endMin = true;
            }

            if(endMax && endMin)
                return false;
        }
    }

    if(!endMax && !endMin)
        std::cout << "\nTests max/min passed successfully!" << std::endl;

    return true;
}
