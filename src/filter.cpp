/********************************************************
* filter.cpp
* Author: Simon Gremaud, adapted by Sylvain Stotzer
* 
* Description : Used for the film centering mode
*               This program computes a 2-D correlation of 
*               two matrices.
* Written by  : Simon Gremaud, I3
* Date        : July  2003
*******************************************************/

#include "filter.h"
#include "va_last_h.h"  //BAPST

const char Filters[] = {
//	***SOBEL EDGE DETECTION AND CONTOUR FILTERS***
//	Vertical Sobel
	1,  2,  1,
	0,  0,  0,
	-1, -2, -1,
	1,
//	Horizontal Sobel
	1, 0, -1,
	2, 0, -2,
    1, 0, -1,
    1,
//	Horizontal Prewitt
	-1, -1, -1,
     0,  0,  0,
     1,  1,  1,
     1,
//	Vertical Prewitt
	1, 0, -1,
    1, 0, -1,
    1, 0, -1,
    1,
};

//Filter function that uses one of the 4 filters

int Filter(Picture *Source, PictureSigned *Dest, int Filt) {
	int width  = Source->x;
	int height = Source->y;

/*	if(Dest->picture!=NULL)	// free memory
		delete [] Dest->picture;
*/
	if((Dest->picture = new int[width * height]) == NULL)
	{
		// Error allocating memory for Dest picture
		return 1; 
	}
	Dest->x = width;
	Dest->y = height;
	double numb;
//	int a = 0;
	
	for(int x = 0 ; x < width ; x++) {
     	for(int y = 0 ; y < height ; y++) {
			//Checking if pixels belongs to the border
			if((x)&&(y)&&(x!=width-1)&&(y!=height-1)) {
				//processing value numb with corresponding kernel
			//	a = Source->picture[((y-1) * width) + (x-1)];
				numb = (double)(Source->picture[((y-1) * width) + (x-1)] * Filters[Filt] +
								Source->picture[((y-1) * width) + (x)]   * Filters[Filt+1] +
								Source->picture[((y-1) * width) + (x+1)] * Filters[Filt+2] +
								Source->picture[(y * width)     + (x-1)] * Filters[Filt+3] +
								Source->picture[(y * width)     + (x)]   * Filters[Filt+4] +
								Source->picture[(y * width)     + (x+1)] * Filters[Filt+5] +
								Source->picture[((y+1) * width) + (x-1)] * Filters[Filt+6] +
								Source->picture[((y+1) * width) + (x)]   * Filters[Filt+7] +
								Source->picture[((y+1) * width) + (x+1)] * Filters[Filt+8]
								);
				//  Actually dividing by one
				Dest->picture[(y * width) + x]=(int)numb;
			}else
				//pixels on the border
				Dest->picture[(y * width) + x] = 0; //Source->picture[y * Dest->x+x];
		}
	}
	return 0; // No error
}
