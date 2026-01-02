////////////////////////////////////////////////////////////
// Tests and benchmarks with OpenCL
////////////////////////////////////////////////////////////

#include "oclutils/BenchUtils.h"
#include "oclutils/OclUtils.h"
#include "ocltests/TestsSimple.h"
#include "ocltests/TestsDerivative.h"

#include <iostream>
#include <boost/bind.hpp>

// Constants
static const std::string CL_SIMPLE("../src/ocltests/cl_program_tests.cl");
static const std::string CL_DERIV_FLOAT("../src/ocltests/cl_program_derivative_float.cl");
static const std::string CL_DERIV_INT("../src/ocltests/cl_program_derivative_int.cl");

// Do a bench and print the corresponding results
static void printResMultiple(boost::function<void()> function, const std::string& name, int n, double referenceTime, bool verbose = false)
{
    double time = bench::runMultiple(function, name, n, verbose);
    std::cout << "  --> " << name << " is " << referenceTime / time << "x as fast as reference implementation\n" << std::endl;
}

////////////////////////////////////////////////////////////
// First test case, using the TestsSimple class
////////////////////////////////////////////////////////////
static void runTests1()
{
    // Test case used to bench
    TestsSimple oclTests(CL_SIMPLE, 32768, 2048, 16);  // or 8192, 2048

    // CPU first tests
    double cpuTime = bench::runMultiple(boost::bind(&TestsSimple::computeCpuFloat, boost::ref(oclTests)), "CPU float", 4);
    std::cout << "  --> CPU float (reference implementation) takes " << cpuTime << "s to run (average)" << std::endl;
    printResMultiple(boost::bind(&TestsSimple::computeCpuInt, boost::ref(oclTests)), "CPU int", 4, cpuTime);

    // 2D kernels tests
    bench::runMultiple(boost::bind(&TestsSimple::computeGpuFloat, boost::ref(oclTests), "kernelDeriv2D", cl::NDRange(16, 16), false), "kernelDeriv2D", 2);    // float warm up

    printResMultiple(boost::bind(&TestsSimple::computeGpuFloat, boost::ref(oclTests), "kernelDeriv2D", cl::NDRange(16, 16), false), "kernelDeriv2D", 2, cpuTime);
    printResMultiple(boost::bind(&TestsSimple::computeGpuFloat, boost::ref(oclTests), "kernelDeriv2D_local", cl::NDRange(16, 16), true), "kernelDeriv2D_local", 2, cpuTime);

    bench::runMultiple(boost::bind(&TestsSimple::computeGpuInt, boost::ref(oclTests), "kernelDeriv2D_int", cl::NDRange(16, 16)), "kernelDeriv2D_int", 2);  // int warm up

    printResMultiple(boost::bind(&TestsSimple::computeGpuInt, boost::ref(oclTests), "kernelDeriv2D_int", cl::NDRange(16, 16)), "kernelDeriv2D_int", 2, cpuTime);

    // 1D kernels tests
    printResMultiple(boost::bind(&TestsSimple::computeGpuFloat, boost::ref(oclTests), "kernelDeriv1D", cl::NDRange(8), false), "kernelDeriv1D", 2, cpuTime);
    printResMultiple(boost::bind(&TestsSimple::computeGpuFloat, boost::ref(oclTests), "kernelDeriv1D_private", cl::NDRange(8), false), "kernelDeriv1D_private", 2, cpuTime);
    printResMultiple(boost::bind(&TestsSimple::computeGpuFloat, boost::ref(oclTests), "kernelDeriv1D_private2", cl::NDRange(8), false), "kernelDeriv1D_private2", 2, cpuTime);

    //bench::runLocSizes(oclTests, "kernelDeriv2D_localinv", GPU_FLOAT_LOCAL, 128, 4, true);

    oclTests.testResults();
}

////////////////////////////////////////////////////////////
// First test case, using the TestsDerivative class
////////////////////////////////////////////////////////////
static void runTests2()
{
    // Test case used to bench. Sources CL_DERIV_FLOAT or CL_DERIV_INT
    TestsDerivative oclTests(CL_DERIV_INT, 32768, 2048, 16);     // or 8192, 2048

    // CPU reference tests
    double cpuTime = bench::runMultiple(boost::bind(&TestsDerivative::computeCpuInt, boost::ref(oclTests)), "CPU int", 4, true);
    std::cout << "  --> CPU int (reference implementation) takes " << cpuTime << "s to run (average)" << std::endl;
    //printResMultiple(boost::bind(&TestsDerivative::computeCpuFloat, boost::ref(oclTests)), "CPU float", 2, cpuTime);

    oclTests.resetSource();

    // First implementation all in one kernel
    //bench::Func func = boost::bind(&TestsDerivative::computeGpuNormal, boost::ref(oclTests), cl::NDRange(8));
    //printResMultiple(func, "kernelDeriv1D normal ", 4, cpuTime, true);

    // Separated operations
    //bench::Func func2 = boost::bind(&TestsDerivative::computeGpuSplitted, boost::ref(oclTests), cl::NDRange(8));
    //printResMultiple(func2, "kernelDeriv1D splitted", 4, cpuTime, true);

    // Implementation optimized using scan algo for the prefix sum
    bench::Func func3 = boost::bind(&TestsDerivative::computeGpuScan, boost::ref(oclTests), cl::NDRange(8));
    printResMultiple(func3, "kernelDeriv1D w/scan", 4, cpuTime, true);

    oclTests.testMaxMin();
}

////////////////////////////////////////////////////////////
// Entry point of the OclTests target
////////////////////////////////////////////////////////////
int main()
{
    try
    {
        //runTests1();
        runTests2();
    }
    catch(const cl::Error& e)
    {
        std::cerr << "OpenCL error in " << e.what() << ": " << oclUtils::errorDesc(e.err()) << std::endl;
    }
    catch(const std::exception& e)
    {
        std::cerr << "Error in OclTests: " << e.what() << std::endl;
    }
}
