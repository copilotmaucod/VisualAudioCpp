/*-----------------------------------------------------------------------------
 fft.cpp

 Lionel Seydoux (Simon Gremaud and Sylvain Stotzer)
 Version 1.0
 created: 2007 Fribourg
 last modified: 30.01.08

 Functions: different ways of calculating FFT.
            used for centering mode and characteristics calculation.
            written in C.
------------------------------------------------------------------------------*/


#include "fft.h"
#include "va_last_h.h"  //BAPST



/***************************************************************************
 * fft: Routine computing discrete Fourier transform using FFT algo
 *      Inputs:  RealA, ImagA         Real and imaginary parts of data vector
 *      Outputs: RealA, ImagA         Real and imaginary parts of transform
 * 
 ***************************************************************************/
void fft( Matrix& RealA, Matrix& ImagA) {
  double RealU, RealW, RealT, ImagU, ImagW, ImagT;

  //* Determine size of input data and check that it is power of 2
  int N = RealA.nRow();  // Number of data points
  int M = (int)(log( (double)N )/log(2.0) + 0.5);  // N = 2^M
  int NN = (int)(pow(2.0,(double)M) + 0.5);
  if( N != NN ) {
    //cerr << "ERROR in fft(): Number of data points not power of 2" << endl;
    return;
  }
  const double pi = 3.141592654;
  int N_half = N/2;
  int Nm1 = N-1;
  
  //* Bit-scramble the input data by swapping elements
  int i,k,j=1;
  for( i=1; i<=Nm1; i++ ) {
    if( i < j ) {
      RealT = RealA(j);     ImagT = ImagA(j);	  // Swap elements i and j 
      RealA(j) = RealA(i);  ImagA(j) = ImagA(i);  // of RealA and ImagA
      RealA(i) = RealT;     ImagA(i) = ImagT;
    }
    k = N_half;
    while( k < j ) {
      j -= k;
      k /= 2;
    }
    j += k;
  }

  int ke, ke1;
  double angle;
  //* Loop over number of layers, M = log_2(N)
  for( k=1; k<=M; k++ ) {
    ke = (int)(pow(2.0,(double)k) + 0.5);
    ke1 = ke/2;
	//* Compute lowest, non-zero power of W for this layer
    RealU = 1.0;  ImagU = 0.0;
    angle = -pi/ke1;
    RealW = cos(angle);  ImagW = sin(angle);
	//* Loop over elements in binary order (outer loop)
    for( j=1; j<=ke1; j++ ) {
	  //* Loop over elements in binary order (inner loop)
      for( i=j; i<=N; i+=ke ) {
        int ip = i + ke1;
		//* Compute the y(.)*W^. factor for this element
        RealT = RealA(ip)*RealU - ImagA(ip)*ImagU;	// T = A(ip)*U
        ImagT = RealA(ip)*ImagU + ImagA(ip)*RealU;
		//* Update the current element and its binary pair
        RealA(ip) = RealA(i)-RealT;
        ImagA(ip) = ImagA(i)-ImagT;	   // A(ip) = A(i) - T
        RealA(i) += RealT;
        ImagA(i) += ImagT;			   // A(i) = A(i) + T
      }
	  //* Increment the power of W for next set of elements
      double temp = RealU*RealW - ImagU*ImagW;
      ImagU = RealU*ImagW + ImagU*RealW;	   // U = U * W
      RealU = temp;
    }
  }
}


/***************************************************************************
 * ifft: Routine computing inverse discrete Fourier transform using FFT algo
 *       Inputs:  RealA, ImagA         Real and imaginary parts of data vector
 *       Outputs: RealA, ImagA         Real and imaginary parts of transform
 * 
 ***************************************************************************/
void ifft( Matrix& RealA, Matrix& ImagA) {
  int i, N = RealA.nRow();   // Number of data points

  //* Take complex conjugate of input transform
  for( i=1; i<=N; i++ )
    ImagA(i) *= -1.0;        // Complex conjugate

  //* Evaluate fast fourier transform  
  fft( RealA, ImagA );       
  
  //* Take complex conjugate and normalize by N
  double invN = 1.0/N;
  for( i=1; i<=N; i++ ) {
    RealA(i) *= invN;
    ImagA(i) *= -invN;    // Normalize and complex conjugate
  }
}





/*************************************************************************
 * FFT2D:  Perform a 2D FFT inplace given a complex 2D array
 *         The direction dir, 1 for forward, -1 for reverse
 *         The size of the array (nx,ny)
 *         Return false if there are memory problems or
 *         the dimensions are not powers of 2
 * 
 ************************************************************************/ 

//TODO: change the library structure DCplx
int FFT2D( DCplx *pMat, int nx, int ny, fftType dir){
   int i,j,m;
   float *real,*imag;

   /* Transform the rows */
   m = (int)(log( (float)nx )/log(2.0) + 0.5);  // N = 2^M
   real = (float*)malloc(nx * sizeof(float));
   imag = (float*)malloc(nx * sizeof(float));
   if (real == NULL || imag == NULL)
      return(-1);
   for (j=0;j<ny;j++) {
      for (i=0;i<nx;i++) {
         real[i] = pMat[j*ny+i].re;
         imag[i] = pMat[j*ny+i].im;
      }
      FFT_f(real,imag,m,dir);
      for (i=0;i<nx;i++) {
         pMat[j*ny+i].re = real[i];
         pMat[j*ny+i].im = imag[i];
      }
   }
   free(real);
   free(imag);

   /* Transform the columns */
   m = (int)(log( (float)ny )/log(2.0) + 0.5);  // N = 2^M
   real = (float *)malloc(ny * sizeof(float));
   imag = (float *)malloc(ny * sizeof(float));
   if (real == NULL || imag == NULL)
      return(-1);
   for (i=0;i<nx;i++) {
      for (j=0;j<ny;j++) {
         real[j] = pMat[j*ny+i].re;
         imag[j] = pMat[j*ny+i].im;
      }
      FFT_f(real,imag,m,dir);
      for (j=0;j<ny;j++) {
         pMat[j*ny+i].re = real[j];
         pMat[j*ny+i].im = imag[j];
      }
   }
   free(real);
   free(imag);

   return(0);
}






/*************************************************************************
 * FFT_f:  This computes an in-place complex-to-complex FFT
 *         x and y are the real and imaginary arrays of 2^m points.
 *         dir =  1 gives forward transform
 *         dir = -1 gives reverse transform
 *         float vectors
 * 
 *         Formula: forward
 *                N-1
 *                ---
 *            1   \          - j k 2 pi n / N
 *    X(n) = ---   >   x(k) e                    = forward transform
 *            N   /                                n=0..N-1
 *                ---
 *                k=0

 *    Formula: reverse
 *                N-1
 *                ---
 *                \          j k 2 pi n / N
 *    X(n) =       >   x(k) e                    = forward transform
 *                /                                n=0..N-1
 *                ---
 *                k=0
 * 
 ************************************************************************/ 
int FFT_f(float *x, float *y, int m, fftType dir){
   long nn,i,i1,j,k,i2,l,l1,l2;
   float c1,c2,tx,ty,t1,t2,u1,u2,z;

   /* Calculate the number of points */
   nn = 1;
   for (i=0;i<m;i++)
      nn *= 2;

   /* Do the bit reversal */
   i2 = nn >> 1;
   j = 0;
   for (i=0;i<nn-1;i++) {
      if (i < j) {
         tx = x[i];
         ty = y[i];
         x[i] = x[j];
         y[i] = y[j];
         x[j] = tx;
         y[j] = ty;
      }
      k = i2;
      while (k <= j) {
         j -= k;
         k >>= 1;
      }
      j += k;
   }

   /* Compute the FFT */
   c1 = -1.0;
   c2 = 0.0;
   l2 = 1;
   for (l=0;l<m;l++) {
      l1 = l2;
      l2 <<= 1;
      u1 = 1.0;
      u2 = 0.0;
      for (j=0;j<l1;j++) {
         for (i=j;i<nn;i+=l2) {
            i1 = i + l1;
            t1 = u1 * x[i1] - u2 * y[i1];
            t2 = u1 * y[i1] + u2 * x[i1];
            x[i1] = x[i] - t1;
            y[i1] = y[i] - t2;
            x[i] += t1;
            y[i] += t2;
         }
         z =  u1 * c1 - u2 * c2;
         u2 = u1 * c2 + u2 * c1;
         u1 = z;
      }
      c2 = sqrt((1.0 - c1) / 2.0);
      if (dir == bdrsFORWARD)
         c2 = -c2;
      c1 = sqrt((1.0 + c1) / 2.0);
   }

   /* Scaling for forward transform */
   if (dir == bdrsREVERSE) {
      for (i=0;i<nn;i++) {
         x[i] /= (float)nn;
         y[i] /= (float)nn;
      }
   }

   return(0);
}



/*************************************************************************
 * FFT_d:  This computes an in-place complex-to-complex FFT
 *         x and y are the real and imaginary arrays of 2^m points.
 *         dir =  1 gives forward transform
 *         dir = -1 gives reverse transform
 *         double vectors
 * 
 *         Formula: forward
 *                N-1
 *                ---
 *            1   \          - j k 2 pi n / N
 *    X(n) = ---   >   x(k) e                    = forward transform
 *            N   /                                n=0..N-1
 *                ---
 *                k=0

 *    Formula: reverse
 *                N-1
 *                ---
 *                \          j k 2 pi n / N
 *    X(n) =       >   x(k) e                    = forward transform
 *                /                                n=0..N-1
 *                ---
 *                k=0
 * 
 ************************************************************************/ 
int FFT_d(double *x, double *y, int m, fftType dir){
   long nn,i,i1,j,k,i2,l,l1,l2;
   double c1,c2,tx,ty,t1,t2,u1,u2,z;

   /* Calculate the number of points */
   nn = 1;
   for (i=0;i<m;i++)
      nn *= 2;

   /* Do the bit reversal */
   i2 = nn >> 1;
   j = 0;
   for (i=0;i<nn-1;i++) {
      if (i < j) {
         tx = x[i];
         ty = y[i];
         x[i] = x[j];
         y[i] = y[j];
         x[j] = tx;
         y[j] = ty;
      }
      k = i2;
      while (k <= j) {
         j -= k;
         k >>= 1;
      }
      j += k;
   }

   /* Compute the FFT */
   c1 = -1.0;
   c2 = 0.0;
   l2 = 1;
   for (l=0;l<m;l++) {
      l1 = l2;
      l2 <<= 1;
      u1 = 1.0;
      u2 = 0.0;
      for (j=0;j<l1;j++) {
         for (i=j;i<nn;i+=l2) {
            i1 = i + l1;
            t1 = u1 * x[i1] - u2 * y[i1];
            t2 = u1 * y[i1] + u2 * x[i1];
            x[i1] = x[i] - t1;
            y[i1] = y[i] - t2;
            x[i] += t1;
            y[i] += t2;
         }
         z =  u1 * c1 - u2 * c2;
         u2 = u1 * c2 + u2 * c1;
         u1 = z;
      }
      c2 = sqrt((1.0 - c1) / 2.0);
      if (dir == bdrsFORWARD)
         c2 = -c2;
      c1 = sqrt((1.0 + c1) / 2.0);
   }

   /* Scaling for forward transform */
   if (dir == bdrsREVERSE) {
      for (i=0;i<nn;i++) {
         x[i] /= (float)nn;
         y[i] /= (float)nn;
      }
   }

   return(0);
}
