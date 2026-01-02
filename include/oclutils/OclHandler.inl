////////////////////////////////////////////////////////////
// Inline / template functions definitions
////////////////////////////////////////////////////////////

// Utility functions for profiling mode
#ifdef OCL_PROFILING
    #include <boost/timer/timer.hpp>
    using boost::timer::cpu_timer;

    //----------------------------------------------------------
    inline static double gpuTime(const cl::Event& event)
    {
        return 1.e-9 * (event.getProfilingInfo<CL_PROFILING_COMMAND_END>() - event.getProfilingInfo<CL_PROFILING_COMMAND_START>() );
    }

    //----------------------------------------------------------
    inline static void printTimingRes(const cpu_timer& timer, const cl::Event& event, const std::string& info)
    {
        std::cout << "  " << info << " cpu: " << timer.format(6, "%w") << "  gpu: " << gpuTime(event) << std::endl;
    }
#endif

//----------------------------------------------------------
template <typename T>
cl::Buffer OclHandler::createBuffer(cl_mem_flags flags, std::size_t size)
{
    return cl::Buffer(context, flags, size * sizeof(T));
}

//----------------------------------------------------------
template <typename T>
void OclHandler::copyToBuffer(T* src, cl::Buffer& buffer, std::size_t size, bool isBlocking)
{
    #ifdef OCL_PROFILING

    boost::timer::cpu_timer timer;    // For CPU timing
    cl::Event event;    // For GPU timing

    queue.enqueueWriteBuffer(buffer, isBlocking, 0, size * sizeof(T), src, NULL, &event);

    event.wait(); timer.stop();
    printTimingRes(timer, event, "write");

    #else

    queue.enqueueWriteBuffer(buffer, isBlocking, 0, size * sizeof(T), src);

    #endif
}

//----------------------------------------------------------
template <typename T>
void OclHandler::copyFromBuffer(cl::Buffer& buffer, T* dst, std::size_t size, bool isBlocking)
{
    #ifdef OCL_PROFILING

    boost::timer::cpu_timer timer;    // For CPU timing
    cl::Event event;    // For GPU timing

    queue.enqueueReadBuffer(buffer, isBlocking, 0, size * sizeof(T), dst, NULL, &event);

    event.wait(); timer.stop();
    printTimingRes(timer, event, "read");

    #else

    queue.enqueueReadBuffer(buffer, isBlocking, 0, size * sizeof(T), dst);

    #endif
}
