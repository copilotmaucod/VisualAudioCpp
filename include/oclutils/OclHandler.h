#ifndef OCLHANDLER_H
#define OCLHANDLER_H

#define __CL_ENABLE_EXCEPTIONS

#include <CL/cl.hpp>
#include <iostream>

// Uncomment to enable OpenCL fine profiling
#define OCL_PROFILING

////////////////////////////////////////////////////////////
/// \brief Helper to easily add arguments to a kernel
////////////////////////////////////////////////////////////
class KernelParam
{
    public:

        KernelParam(cl::Kernel& k) :
        kernel(k), nextArg(0) { }

        template<typename T>
        KernelParam& operator << (const T& arg)
        {
            kernel.setArg(nextArg++, arg);

            return *this;
        }

    private:

        cl::Kernel&  kernel;    ///< Kernel to affect
        unsigned int nextArg;   ///< Next argument index
};

////////////////////////////////////////////////////////////
/// \brief Handler to ease OpenCL use
////////////////////////////////////////////////////////////
class OclHandler
{
    public:

        OclHandler(const std::string& srcFile);
        
        template <typename T>
        cl::Buffer createBuffer(cl_mem_flags flags, std::size_t size);

        template <typename T>
        void copyToBuffer(T* src, cl::Buffer& buffer, std::size_t size, bool isBlocking);

        template <typename T>
        void copyFromBuffer(cl::Buffer& buffer, T* dst, std::size_t size, bool isBlocking);

        void createKernel(const std::string& name, cl::Kernel& kernel);
        
        void callKernel(cl::Kernel& kernel, const cl::NDRange& global, const cl::NDRange& local = cl::NullRange, const cl::NDRange& offset = cl::NullRange);

        void printEnvInfo();

    private:

        // Init the OpenCL platform (called at object construction)
        void initOpenCl();

        //void printBandwidthInfo(double writeTime, double readTime);

        std::string srcFilename;

        std::vector<cl::Platform> platforms;
        cl::Context context;
        std::vector<cl::Device> devices;
        cl::Program program;

        cl::CommandQueue queue;
};

// Include the inline / template definitions
#include "OclHandler.inl"

#endif // OCLHANDLER_H
