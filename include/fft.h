/*-----------------------------------------------------------------------------
 fft.h

 Lionel Seydoux (Simon Gremaud and Sylvain Stotzer)
 Version 1.0
 created: 2007 Fribourg
 last modified: 30.01.08

 Functions: different ways of calculating FFT.
            used for centering mode and characteristics calculation.
            written in C.
------------------------------------------------------------------------------*/


#ifndef FFT_H
#define FFT_H


#include <math.h>
#include "Matrix.h"
//#include "nsp.h"

typedef struct _DCplx {
   double re;
   double im;
} DCplx;

typedef enum{
    bdrsFORWARD,     // = 0
    bdrsREVERSE,     // = 1
    bdrsFLOAT,       // = 2
    bdrsDOUBLE       // = 3
}fftType;


void fft( Matrix& RealA, Matrix& ImagA);
void ifft( Matrix& RealA, Matrix& ImagA);


int FFT2D(DCplx *pMat,int nx,int ny,fftType dir);


int FFT_f(float *x, float *y, int m, fftType dir);
int FFT_d(double *x, double *y, int m, fftType dir);


#endif
