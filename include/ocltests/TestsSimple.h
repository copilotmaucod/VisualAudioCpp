#ifndef TESTSSIMPLE_H
#define TESTSSIMPLE_H

#include "oclutils/OclHandler.h"

////////////////////////////////////////////////////////////
/// Simple computing tests with OpenCL and directly on CPU
////////////////////////////////////////////////////////////
class TestsSimple
{
    public:

        TestsSimple(const std::string& srcFile, int nLines, int nCols, int nSamples);
        ~TestsSimple();

        // Computing test functions
        void computeGpuFloat(const std::string& name, const cl::NDRange& local, bool useLocalMem);
        void computeGpuInt(const std::string& name, const cl::NDRange& local);
        void computeCpuFloat();
        void computeCpuInt();

        bool testResults();

    private:

        OclHandler oclHandler;

        int nbLines;
        int nbCols;
        int nbSamples;
        int idxFrom;

        unsigned char* lines;
        float* partDerivativeFloat;
        int* partDerivativeInt;
        float* partDerivativeHostFloat;
        int* partDerivativeHostInt;

        cl::Buffer bufLines;        // Source buffer
        cl::Buffer bufDerivFloat;   // Destination float buffer
        cl::Buffer bufDerivInt;     // Destination int buffer

        cl::Kernel kernelFloat;
        cl::Kernel kernelInt;

        cl::NDRange global1D;
        cl::NDRange offset1D;

        cl::NDRange global2D;
        cl::NDRange offset2D;
};

#endif // TESTSSIMPLE_H
