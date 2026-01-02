/********************************************************
* filter.h
* Author: Simon Gremaud, adapted by Sylvain Stotzer
* used for the film centering mode
*******************************************************/


#ifndef VA_FILTER_H
#define VA_FILTER_H

#include <stdio.h>
#include "visualaudio.h"

#define VSobel 	 0
#define HSobel	 10
#define HPrewitt 20
#define VPrewitt 30


/***************************
* Type definitions
***************************/
typedef struct Picture {
	int x,y;
    vaCameraImageTyp *picture;
} Picture;

typedef struct PictureSigned{
	int x,y;
	int *picture;
} PictureSigned;

//Filter function that uses one of the 4 filters
int Filter(Picture *Source, PictureSigned *Dest, int Filt);


#endif // #ifndef VA_FILTER_H
