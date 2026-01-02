#ifndef TESTSDERIVATIVE_H
#define TESTSDERIVATIVE_H

#include "oclutils/OclHandler.h"

// Constant parameters (in whole program)
struct ConstParams
{
    int width;          ///< Width of the ring image (from config)
    int resizeFactor;   ///< From config (decimationFactor)
    int cracksNbCol;    ///< From BDRS
    int nbTracesMax;    ///< Maximum traces number
};

////////////////////////////////////////////////////////////
/// Computing tests with OpenCL and directly on CPU
////////////////////////////////////////////////////////////
class TestsDerivative
{
    public:

        TestsDerivative(const std::string& srcFile, int nLines, int nCols, int nSamples);
        ~TestsDerivative();

        void resetSource();

        // Computing functions to bench
        void computeGpuScan(const cl::NDRange& local);
        void computeGpuSplitted(const cl::NDRange& local);
        void computeGpuNormal(const cl::NDRange& local);
        void computeCpuFloat();
        void computeCpuInt();

        // Test results integrity
        bool testMaxMin();

    private:

        OclHandler oclHandler;

        // General test parameters
        int nbLines;
        int nbCols;
        int nbSamples;
        int idxFrom;

        // Special test parameters (with default values)
        int decimatedRingLeftBorder;
        int absIndexFrom;
        int crtChunkNb;
        int localisatorTol;
        int nbTracesMax;

        unsigned char* lines;
        unsigned char* linesHost;
        unsigned char* cracksDef;

        float* derivativeHostFloat;
        int* derivativeHostInt;

        unsigned short* maxTab;
        unsigned short* minTab;
        int*   nbTraces;
        unsigned short* maxTabHost;
        unsigned short* minTabHost;
        int* nbTracesHost;

        cl::Buffer bufLines;        // Source buffer
        cl::Buffer bufCracks;       // Source for cracks definition buffer

        cl::Buffer bufDerivPart;    // Intermediate buffer
        cl::Buffer bufDerivInt;     // Destination int buffer

        cl::Buffer bufMax;          // Destination min buffer
        cl::Buffer bufMin;          // Destination max buffer
        cl::Buffer bufNbTraces;     // Destination sizes

        cl::Buffer bufConst;        // Constants

        cl::Kernel kernelDeriv;
        cl::Kernel kernelReset;
        cl::Kernel kernelInitDeriv;
        cl::Kernel kernelPartDeriv;
        cl::Kernel kernelApproxDeriv;

        cl::Kernel kernelDerivPart;

        cl::NDRange global1D;
        cl::NDRange offset1D;
};

#endif // TESTSDERIVATIVE_H
