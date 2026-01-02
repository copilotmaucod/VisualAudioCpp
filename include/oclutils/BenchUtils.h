#include "oclutils/OclHandler.h"

#include <string>
#include <boost/function.hpp>

////////////////////////////////////////////////////////////
/// Benchmark utility functions to simplify GPU & CPU timing
///
/// \author Jérémy Singy
////////////////////////////////////////////////////////////
namespace bench
{
    typedef boost::function<void()> Func;  ///< Base function type to bench: no param, return void

    ////////////////////////////////////////////////////////////
    // Call the function and return the user + system execution time.
    // If verbose, also print benchmark results on stdout.
    //
    // \return User + system time
    ////////////////////////////////////////////////////////////
    double run(Func function, const std::string& name, bool verbose = true);

    ////////////////////////////////////////////////////////////
    // Call the function multiple times and return the user + system average execution time.
    // If verbose, also print the benchmark results for every runs.
    //
    // \return User + system average time
    ////////////////////////////////////////////////////////////
    double runMultiple(Func function, const std::string& name, unsigned int n, bool verbose = false);
} // namespace bench
