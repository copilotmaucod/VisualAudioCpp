#include "oclutils/OclHandler.h"
#include "oclutils/OclUtils.h"

#include <iostream>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <cassert>

//----------------------------------------------------------
OclHandler::OclHandler(const std::string& srcFile) :
srcFilename(srcFile)
{
    initOpenCl();
}

//----------------------------------------------------------
void OclHandler::initOpenCl()
{
    // Get available platforms
    cl::Platform::get(&platforms);

    // Select the default platform and create a context using this platform and the GPU
    cl_context_properties properties[3] = { CL_CONTEXT_PLATFORM, reinterpret_cast<cl_context_properties>((platforms[0])()), 0 };
    context = cl::Context(CL_DEVICE_TYPE_GPU, properties);

    // Get a list of devices on this platform
    devices = context.getInfo<CL_CONTEXT_DEVICES>();

    // Read source file
    std::ifstream sourceFile(srcFilename.c_str());

    if(!sourceFile)
        throw std::invalid_argument("Cannot find CL source file '" + srcFilename + "'");

    std::string sourceCode(std::istreambuf_iterator<char>(sourceFile), (std::istreambuf_iterator<char>()));

    cl::Program::Sources source(1, std::make_pair(sourceCode.c_str(), 0));

    // Make program of the source code in the context
    program = cl::Program(context, source);

    // Build program for these specific devices
    try
    {
        program.build(devices);
    }
    catch(const cl::Error& error)
    {
        std::cerr << "OpenCL build error: " << std::endl;
        std::cerr << " status:  " << program.getBuildInfo<CL_PROGRAM_BUILD_STATUS>(devices[0]) << std::endl;
        std::cerr << " options: " << program.getBuildInfo<CL_PROGRAM_BUILD_OPTIONS>(devices[0]) << std::endl;
        std::cerr << " log:\n" << program.getBuildInfo<CL_PROGRAM_BUILD_LOG>(devices[0]) << std::endl;

        throw;  // Rethrow the exception to properly quits
    }

    // Create a command queue using the first device
    #ifdef OCL_PROFILING
    queue = cl::CommandQueue(context, devices[0], CL_QUEUE_PROFILING_ENABLE);
    #else
    queue = cl::CommandQueue(context, devices[0]);
    #endif
}

//----------------------------------------------------------
void OclHandler::createKernel(const std::string& name, cl::Kernel& kernel)
{
    kernel = cl::Kernel(program, name.c_str());
}

//----------------------------------------------------------
void OclHandler::callKernel(cl::Kernel& kernel, const cl::NDRange& global, const cl::NDRange& local, const cl::NDRange& offset)
{
    // Setup timers
    #ifdef OCL_PROFILING
    cpu_timer timer;    // For CPU timing
    cl::Event event;    // For GPU timing
    #endif

    // Run the kernel on specific ND range
    #ifdef OCL_PROFILING
    queue.enqueueNDRangeKernel(kernel, offset, global, local, NULL, &event);
    #else
    queue.enqueueNDRangeKernel(kernel, offset, global, local);
    #endif

    #ifdef OCL_PROFILING
    event.wait(); timer.stop();
    printTimingRes(timer, event, "call");
    //printBandwidthInfo();
    #endif
}

//----------------------------------------------------------
void OclHandler::printEnvInfo()
{
    // Print information about the platform
    std::cout << "Platform information:" << std::endl;
    std::cout << "CL_PLATFORM_NAME: " << oclUtils::getInfo<std::string>(platforms[0], CL_PLATFORM_NAME) << std::endl;
    std::cout << "CL_PLATFORM_VENDOR: " << oclUtils::getInfo<std::string>(platforms[0], CL_PLATFORM_VENDOR) << std::endl;
    std::cout << "CL_PLATFORM_VERSION: " << oclUtils::getInfo<std::string>(platforms[0], CL_PLATFORM_VERSION) << std::endl;
    std::cout << "CL_PLATFORM_PROFILE: " << oclUtils::getInfo<std::string>(platforms[0], CL_PLATFORM_PROFILE) << std::endl << std::endl;

    // Print information about the device
    std::cout << "Device information:" << std::endl;
    std::cout << "CL_DEVICE_NAME: " << oclUtils::getInfo<std::string>(devices[0], CL_DEVICE_NAME) << std::endl;
    std::cout << "CL_DRIVER_VERSION: " << oclUtils::getInfo<std::string>(devices[0], CL_DRIVER_VERSION) << std::endl;
    std::cout << "CL_DEVICE_MAX_CLOCK_FREQUENCY: " << oclUtils::getInfo<cl_uint>(devices[0], CL_DEVICE_MAX_CLOCK_FREQUENCY) << std::endl;
    std::cout << "CL_DEVICE_MAX_COMPUTE_UNITS: " << oclUtils::getInfo<cl_uint>(devices[0], CL_DEVICE_MAX_COMPUTE_UNITS) << std::endl;
    std::cout << "CL_DEVICE_GLOBAL_MEM_SIZE: " << oclUtils::getInfo<cl_ulong>(devices[0], CL_DEVICE_GLOBAL_MEM_SIZE) << std::endl;
    std::cout << "CL_DEVICE_LOCAL_MEM_SIZE: " << oclUtils::getInfo<cl_ulong>(devices[0], CL_DEVICE_LOCAL_MEM_SIZE) << std::endl;
    std::cout << "CL_DEVICE_MAX_MEM_ALLOC_SIZE: " << oclUtils::getInfo<cl_ulong>(devices[0], CL_DEVICE_MAX_MEM_ALLOC_SIZE) << std::endl;
    std::cout << "CL_DEVICE_MAX_WORK_GROUP_SIZE: " << oclUtils::getInfo<cl_ulong>(devices[0], CL_DEVICE_MAX_WORK_GROUP_SIZE) << std::endl;
    std::cout << "CL_DEVICE_MAX_WORK_ITEM_DIMENSIONS: " << oclUtils::getInfo<cl_ulong>(devices[0], CL_DEVICE_MAX_WORK_ITEM_DIMENSIONS) << std::endl;
    std::cout << "CL_DEVICE_ENDIAN_LITTLE: " << oclUtils::getInfo<cl_bool>(devices[0], CL_DEVICE_ENDIAN_LITTLE) << std::endl;

    std::vector<size_t> sizes;
    devices[0].getInfo(CL_DEVICE_MAX_WORK_ITEM_SIZES, &sizes);
    std::cout << "CL_DEVICE_MAX_WORK_ITEM_SIZES: " << sizes[0] << "," << sizes[1] << "," << sizes[2] << std::endl << std::endl;
}

//----------------------------------------------------------
/*void OclHandler::printBandwidthInfo(double writeTime, double readTime)
{
    double theoretical = (1600.0 * 10.e6 * (128.0 / 8.0) * 2) / 10.e9;
    std::size_t bytesRead    = nbLines * nbCols * sizeof(unsigned char);
    std::size_t bytesWritten = nbLines * nbCols * sizeof(float);

    double effective = ((bytesRead + bytesWritten) / 10.e9) / (writeTime + readTime);
    std::cout << "  bandwidth [GBps]: " << effective << " (effective) / " << theoretical << " (theoretical)" << std::endl;
}*/
