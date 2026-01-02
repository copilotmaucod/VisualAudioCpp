#include <opencv/cv.h>
#include <opencv/cvaux.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include "BDRS.h"

/* Définition de la structure pour récupérer les coordonnées des images pour une corrélation maximale */
typedef struct
{
	int row;
	int col;
	float coefMax;
}Coordinates;

/* Définition de la structure permettant de récupérer les décalages (ligne et colonne) entre chaque anneaux*/
typedef struct
{
	int iTau1;
	int iTau2;
}Offset;

/* Prototypes des fonctions */
int offset(unsigned int firstRing, unsigned int secondRing);
float correlation(CvMat* I1, CvMat* I2, int m, int n, int row1, int col1, int row2, int col2, float fmim1, float fmim2, float fsqau11, float fsqau22);
float mean(CvMat* I, int m, int n, int row, int col);
float sqautocor(CvMat* I, float fmean, int m, int n, int row, int col);
Offset calculErreur(int ref, int row1, int col1, int row2, int col2);
Coordinates maxCoef(IplImage* mat, int row, int col, int a, int b);
float decision(float *tab, int nb_elem);
//Coordinates decision(Coordinates c1,Coordinates c2,Coordinates c3);
