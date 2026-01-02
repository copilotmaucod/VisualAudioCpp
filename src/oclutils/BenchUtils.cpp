#include "oclutils/BenchUtils.h"

#include <boost/timer/timer.hpp>
#include <iostream>
#include <iomanip>
#include <algorithm>

using boost::timer::cpu_timer;

namespace
{
    const double NANO = 1.e-9;
}

namespace bench
{

//----------------------------------------------------------
double run(Func function, const std::string& name, bool verbose)
{
    // Create and start the timer
    cpu_timer timer;

    // Call the function
    function();

    timer.stop();

    if(verbose)
        std::cout << "-> " << name << ": " << timer.format(4, "w: %w / u: %u + s: %s = %t (%p%)") << std::endl;

    return timer.elapsed().wall * NANO;
}

//----------------------------------------------------------
double runMultiple(Func function, const std::string& name, unsigned int n, bool verbose)
{
    if(verbose)
        std::cout << "\nBenchmarking " << name << " " << n << " times..." << std::endl;

    double time = 0;

    for(unsigned int i = 0; i < n; ++i)
    {
        double t = run(function, name, verbose);
        time += t;
    }

    return time / n;
}

} // namespace bench
