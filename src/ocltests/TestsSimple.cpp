#include "ocltests/TestsSimple.h"
#include "ocltests/CpuImpl.h"
#include "oclutils/OclUtils.h"

#include <iostream>

TestsSimple::TestsSimple(const std::string& srcFile, int nLines, int nCols, int nSamples) :
oclHandler(srcFile),
nbLines(nLines),
nbCols(nCols),
nbSamples(nSamples),
idxFrom(0),
lines(new unsigned char[nLines * nCols]),
partDerivativeFloat(new float[nLines * nCols]),
partDerivativeInt(new int[nLines * nCols]),
partDerivativeHostFloat(new float[nLines * nCols]),
partDerivativeHostInt(new int[nLines * nCols])
{
    // Initializes src lines with some values and reset destinations
    for(int i = 0; i < nLines * nCols; ++i)
    {
        lines[i] = i * 3 % 128;
        partDerivativeFloat[i] = 1;
        partDerivativeInt[i] = 1;
        partDerivativeHostFloat[i] = 1;
        partDerivativeHostInt[i] = 1;
    }

    bufLines = oclHandler.createBuffer<unsigned char>(CL_MEM_READ_ONLY, nbLines * nbCols);
    bufDerivFloat = oclHandler.createBuffer<float>(CL_MEM_WRITE_ONLY, nbLines * nbCols);
    bufDerivInt = oclHandler.createBuffer<int>(CL_MEM_WRITE_ONLY, nbLines * nbCols);

    global1D = cl::NDRange(nbLines);
    offset1D = cl::NDRange(0);

    int size  = nbCols - 2 * nbSamples;
    global2D = cl::NDRange(size, nbLines);
    offset2D  = cl::NDRange(nbSamples, 0);

    // Show information about the current OpenCL installation / devices
    //oclHandler.printEnvInfo();
}

//----------------------------------------------------------
TestsSimple::~TestsSimple()
{
    delete [] partDerivativeHostInt;
    delete [] partDerivativeHostFloat;
    delete [] partDerivativeInt;
    delete [] partDerivativeFloat;
    delete [] lines;
}

//----------------------------------------------------------
void TestsSimple::computeGpuFloat(const std::string& name, const cl::NDRange& local, bool useLocalMem)
{
    int start = nbSamples;
    int end   = nbCols - nbSamples - 1;

    // Create kernel and set arguments
    if(useLocalMem)
    {
        oclHandler.createKernel(name, kernelFloat);
        KernelParam(kernelFloat) << bufLines << bufDerivFloat << cl::__local(local[0] * local[1]) << nbCols << nbSamples
                                 << start << end;
    }
    else
    {
        oclHandler.createKernel(name, kernelFloat);
        KernelParam(kernelFloat) << bufLines << bufDerivFloat << nbCols << nbSamples;
    }

    // Push buffers
    oclHandler.copyToBuffer(lines, bufLines, nbLines * nbCols, true);

    // Launch kernel
    if(local.dimensions() == 2)
        oclHandler.callKernel(kernelFloat, global2D, local, offset2D);
    else
        oclHandler.callKernel(kernelFloat, global1D, local, offset1D);

    // Get results
    oclHandler.copyFromBuffer(bufDerivFloat, partDerivativeFloat, nbLines * nbCols, true);
}

//----------------------------------------------------------
void TestsSimple::computeGpuInt(const std::string& name, const cl::NDRange& local)
{
    // Create kernel and set arguments
    oclHandler.createKernel(name, kernelInt);
    KernelParam(kernelInt) << bufLines << bufDerivInt << nbCols << nbSamples;

    // Push buffers
    oclHandler.copyToBuffer(lines, bufLines, nbLines * nbCols, true);

    // Launch kernel
    if(local.dimensions() == 2)
        oclHandler.callKernel(kernelInt, global2D, local, offset2D);
    else
        oclHandler.callKernel(kernelInt, global1D, local, offset1D);

    // Get results
    oclHandler.copyFromBuffer(bufDerivInt, partDerivativeInt, nbLines * nbCols, true);
}

//----------------------------------------------------------
void TestsSimple::computeCpuFloat()
{
    cpu::computingTest(lines, partDerivativeHostFloat, nbLines, nbCols, nbSamples);
}

void TestsSimple::computeCpuInt()
{
    cpu::computingTest(lines, partDerivativeHostInt, nbLines, nbCols, nbSamples);
}

//----------------------------------------------------------
bool TestsSimple::testResults()
{
    int start = nbSamples /*+ 1*/;
    int end   = nbCols - nbSamples - 1 /*- 1*/;
    bool endFloat = false;
    bool endInt = false;

    for(int i = 0; i < nbLines; ++i)
    {
        for(int j = start; j <= end; ++j)
        {
            if(!endFloat && partDerivativeFloat[i * nbCols + j] != partDerivativeHostFloat[i * nbCols + j])
            {
                std::cout << "\nERROR float values (" << i << "," << j << "): " << partDerivativeFloat[i * nbCols + j]
                          << " vs " << partDerivativeHostFloat[i * nbCols + j] << std::endl;
                endFloat = true;
            }

            if(!endInt && partDerivativeInt[i * nbCols + j] != partDerivativeHostInt[i * nbCols + j])
            {
                std::cout << "\nERROR int values (" << i << "," << j << "): " << partDerivativeInt[i * nbCols + j]
                          << " vs " << partDerivativeHostInt[i * nbCols + j] << std::endl;
                endInt = true;
            }

            if(endFloat && endInt)
                return false;
        }
    }

    if(!endFloat && !endInt)
        std::cout << "\n\nTests passed successfully!" << std::endl;

    return true;
}
