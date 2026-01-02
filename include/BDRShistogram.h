/*-----------------------------------------------------------------------------
 BDRShistogram.h

 Lionel Seydoux
 Version 1.0
 created: 2007 Fribourg
 last modified: 30.01.08

 Functions: calculate the candidates-based histogram.
            used in the VAring.cpp file for traces extraction.
------------------------------------------------------------------------------*/

#ifndef BDRSHISTOGRAM_H_
#define BDRSHISTOGRAM_H_

#include "VisualAudio.h"

class BDRShistogram
{
    private:
        int             nbOfBins;
        double          h;
        int             maxVal;
        int             minVal;
        int             *histogram;
        int             *derivHistogram;
        double          *maxOfHistogram;
        int             nbOfMax;
        st_line_info    **candidatesForHist;
        int             nbOfLinesForHist;


    public:
        BDRShistogram(int max, int min, int nbBins);
        ~BDRShistogram();

        void    initHistogram(int nbOfData);
        void    addCandidates(st_line_info* candidates, int idx);

        ////////////////////////////////////////////////////////////
        /// Compute the whole histogram for every lines in a chunk
        /// after reset it.
        /// (equivalent of resetHistogram() + updateHistogram(i)
        /// for each line)
        ///
        /// \param idx The current line index in candidatesForHist
        /// \return The computed histogram
        ////////////////////////////////////////////////////////////
        int*    calculateHistogram();

        ////////////////////////////////////////////////////////////
        /// Update the histogram only for the current computed line,
        /// in order to optimize the histogram calculation
        ///
        /// \param idx The current line index in candidatesForHist
        ////////////////////////////////////////////////////////////
        void    updateHistogram(int idx);

        int*    calculateRaisingHistogram();
        int*    calculateFallingHistogram();
        int*    getHistogram()       {return histogram;};
        int*    derivateHistogram();
        int*    getDerivHistogram()  {return derivHistogram;};
        int     findMax();
        double* getMax()             {return maxOfHistogram;};
        int     getNbOfMax()         {return nbOfMax;};

    private:
        void    resetHistogram();
        void    resetDerivHistogram();
        void    resetMax();
};

#endif /*BDRSHISTOGRAM_H_*/
