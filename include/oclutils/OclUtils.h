#ifndef OCL_UTILS_H
#define OCL_UTILS_H

#include <CL/cl.h>
#include <string>

////////////////////////////////////////////////////////////
/// Utils to simplify OpenCL development with the C++ binding
///
/// \author Jérémy Singy
////////////////////////////////////////////////////////////
namespace oclUtils
{

    ////////////////////////////////////////////////////////////
    /// Round up to the next globalSize to the next multiple of groupSize
    ///
    /// \param groupSize The local size (work-items per work-group)
    /// \param globalSize The global size (work-items number)
    /// \return The global size rounded up to the next multiple
    ////////////////////////////////////////////////////////////
    unsigned int roundUp(unsigned int groupSize, unsigned int globalSize);

    ////////////////////////////////////////////////////////////
    /// Get the error description corresponding to its code
    ///
    /// \param code OpenCL error code
    /// \return The error description
    ////////////////////////////////////////////////////////////
    const char* errorDesc(cl_int code);

    ////////////////////////////////////////////////////////////
    /// Get the build status corresponding to its code
    ///
    /// \param code OpenCL build status code
    /// \return The status description
    ////////////////////////////////////////////////////////////
    const char* buildDesc(cl_int code);

    ////////////////////////////////////////////////////////////
    /// Simplify getting information about platform, device,
    /// program or any other OpenCL object with a getInfo() method
    ///
    /// \param object The OpenCL object from which get information
    /// \param info The information constant to get
    /// \return The information in the good type (the correct type
    /// must be passed as a template argument)
    ////////////////////////////////////////////////////////////
    template<typename ValueType, typename OclType>
    ValueType getInfo(const OclType& object, cl_platform_info info)
    {
        ValueType value;
        object.getInfo(info, &value);
        return value;
    }

} // namespace oclUtils

#endif // OCL_UTILS_H
