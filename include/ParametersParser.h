#ifndef PARAMETERSPARSER_H
#define PARAMETERSPARSER_H

#include "VisualAudio.h"
#include <boost/program_options.hpp>

////////////////////////////////////////////////////////////
/// \brief Handle command line and config file application parameters
////////////////////////////////////////////////////////////
class ParametersParser
{
    public:

        static const std::string LIST_SEPARATOR;    ///< Separator for the processing types

        ////////////////////////////////////////////////////////////
        /// Constructor
        ////////////////////////////////////////////////////////////
        ParametersParser();

        ////////////////////////////////////////////////////////////
        /// Parse command line and config file and set params to the
        /// vaParam structure.
        ///
        /// \param argc Application argc
        /// \param argv Application argv
        /// \param params Param class to fill ups
        ////////////////////////////////////////////////////////////
        void parse(int argc, const char* const argv[], Param& params);

    private:

        void createOptions();

        boost::program_options::options_description generalOpt;
        boost::program_options::options_description debugOpt;

        boost::program_options::options_description cmdLineOpt;
        boost::program_options::options_description fileOpt;

        boost::program_options::options_description allOpt;

        boost::program_options::positional_options_description posPath;

        boost::program_options::variables_map varMap;
};

#endif // PARAMETERSPARSER_H
