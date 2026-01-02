#include "Correlation.h"

/* Définition des constantes */
static const int RCENTER=90;
static const int CCENTER=1600; // coordonnées du point autour duquel l'échantillon d'origine est centrée
static const int M=80;
static const int N=80; // taille de l'image pour calcul : (2M+1) lignes * (2N+1) colonnes
static const int OFFSETMAX=4; // Limite servant à afficher l'alerte lors de la décision du décalage
static const unsigned int POS=409600; // position de référence pour charger une partie de l'anneau
static const int MOVINGLEFTCOL=90;
static const int MOVINGRIGHTCOL=150; // intervalle de décalage en colonne
//Coordinates co1,co2,co3;

int offset(unsigned int firstRing, unsigned int secondRing)
{

    FILE *pFile1,*pFile2;
    unsigned char *pImage1, *pImage2;
    vaDataHeader *pHeader1, *pHeader2;  
    char pcFilePath1[vaPATHLENGTH+vaNAMELENGTH];
    char pcFilePath2[vaPATHLENGTH+vaNAMELENGTH];    
    char pcFile1[vaNAMELENGTH];
    char pcFile2[vaNAMELENGTH];
    char pcSeqNum[vaCHARNUMLENGTH*2]; 
    strcpy(pcFilePath1, vaParameters.projectPath());
    strcat(pcFilePath1,"\\");
    strcat(pcFilePath1,vaRINGDATAPATH);
    strcpy(pcFilePath2, pcFilePath1); 
    strcpy(pcFile1,vaRINGFILENAME);
    _itoa(firstRing,pcSeqNum,10);
    strcat(pcFile1,pcSeqNum);
    strcat(pcFile1,".raw");
    strcpy(pcFile2,vaRINGFILENAME);
    _itoa(secondRing,pcSeqNum,10);
    strcat(pcFile2,pcSeqNum);
    strcat(pcFile2,".raw");
    
/******************* Image1 **************************/

    pHeader1 = (vaDataHeader*) malloc(sizeof(vaDataHeader));
    pFile1=fopen(strcat(pcFilePath1,pcFile1),"r"); 

    fread(pHeader1,1,sizeof(vaDataHeader),pFile1); // Lecture de l'entête pour récupérer le nombre de ligne
    CvMat* im1 = cvCreateMat(pHeader1->uiLinesPerRing, pHeader1->usPxlPerLine, CV_8UC1); 

    pImage1 = im1->data.ptr; // pointer sur le début du fichier

    fseek(pFile1,POS,SEEK_SET); // retourner la taille du fichier 2048*200
    long lsize1 = ftell(pFile1);
    rewind(pFile1); // retour au début du fichier
    fread(pImage1,1,lsize1,pFile1);

/******************* Image2 **************************/

    pHeader2 = (vaDataHeader*) malloc(sizeof(vaDataHeader));
    pFile2=fopen(strcat(pcFilePath2,pcFile2),"r");
    fread(pHeader2,1,sizeof(vaDataHeader),pFile2);
    CvMat* im2 = cvCreateMat(pHeader2->uiLinesPerRing, pHeader2->usPxlPerLine, CV_8UC1);

    pImage2 = im2->data.ptr;

    fseek(pFile2,POS,SEEK_SET);
    long lsize2=ftell(pFile2);
    rewind(pFile2);
    fread(pImage2,1,lsize2,pFile2);

    IplImage* MatrixCoef2 = cvCreateImage(cvSize(im1->width, im1->height/100), IPL_DEPTH_32F, 1); //Matrice de stockage des coefficients d'intercorrélation maximums

/****************** Programme ************************/

    if((pFile1==NULL)||(pFile2==NULL)){
        perror("\r\n Can't open the file(s)! \r\n");
        exit(EXIT_FAILURE);
        return 0;    // Singy: to avoid this annoying warning
    }
    else 
    {
    int col1=CCENTER;
    int row1=RCENTER;
    float fsqau11=0,fsqau22=0,fmim1=0,fmim2=0;
    float tab1[4];
    float tab2[4];
    int i=0,j=0;

/**************************** 1 *********************************/

    fmim1=mean(im1, M, N, row1 ,col1); // calcul moyenne fenetre 161*161
    fsqau11=sqautocor(im1, fmim1, M, N, row1, col1);

    for(int row2 = row1-3; row2 <= row1+3; row2++) // Intervalle de décalage en lignes
    {
        for(int col2 = MOVINGLEFTCOL; col2 < MOVINGRIGHTCOL; col2++) // Intervalle de décalage en colonnes -> garder +/- 30 pixels comme limite
        {
            fmim2=mean(im2, M, N, row2 ,col2);
            fsqau22=sqautocor(im2, fmim2, M, N, row2, col2);
            float fscr = correlation(im1, im2, M, N, row1, col1, row2, col2, fmim1, fmim2, fsqau11, fsqau22);   
            CV_IMAGE_ELEM(MatrixCoef2, float, row2, col2 ) = fscr; 
            //float fcoef=sqrt(fscr*fscr);// pour afficher un maximum d'éléments de la matrice sur la console (affiche 8 colonnes au max)
            //printf("%f  ",fcoef);
        }
    }

    Coordinates coIm2 = maxCoef(MatrixCoef2, MatrixCoef2->height, MatrixCoef2->width, row1-3,MOVINGLEFTCOL); 
    //printf("\r\nCor. de %f autour du point ligne %d colonne %d avec image de reference\r\n",coIm2.coefMax, coIm2.row, coIm2.col);
//  co1=coIm2;
    tab1[i]=(float)coIm2.row;
    tab2[j]=(float)coIm2.col;
    i++;j++;

/**************************** 2 *********************************/

    fseek(pFile1,POS*150,SEEK_SET);
    fread(pImage1,1,lsize1,pFile1);
    fseek(pFile2,POS*150,SEEK_SET);
    fread(pImage2,1,lsize2,pFile2);

    fmim1=mean(im1, M, N, row1 ,col1);
    fsqau11=sqautocor(im1, fmim1, M, N, row1, col1);

    for(int Row2 = row1-3; Row2 <= row1+3; Row2++)
    {
        for(int Col2 = MOVINGLEFTCOL; Col2 < MOVINGRIGHTCOL; Col2++)
        {
            fmim2=mean(im2, M, N, Row2 ,Col2);
            fsqau22=sqautocor(im2, fmim2, M, N, Row2, Col2);
            float fscr = correlation(im1, im2, M, N, row1, col1, Row2, Col2, fmim1, fmim2, fsqau11, fsqau22);   
            CV_IMAGE_ELEM(MatrixCoef2, float, Row2, Col2 ) = fscr; 
            //float fcoef=sqrt(fscr*fscr);
        }
    }

    coIm2 = maxCoef(MatrixCoef2, MatrixCoef2->height, MatrixCoef2->width, row1-3,MOVINGLEFTCOL); 
    //printf("\r\nCor. de %f autour du point ligne %d colonne %d avec image de reference\r\n",coIm2.coefMax, coIm2.row, coIm2.col);
//  co2=coIm2;
    tab1[i]=(float)coIm2.row;
    tab2[j]=(float)coIm2.col;
    i++;j++;

/**************************** 3 *********************************/

    fseek(pFile1,POS*300,SEEK_SET);
    fread(pImage1,1,lsize1,pFile1);
    fseek(pFile2,POS*300,SEEK_SET);
    fread(pImage2,1,lsize2,pFile2);

    fmim1=mean(im1, M, N, row1 ,col1); 
    fsqau11=sqautocor(im1, fmim1, M, N, row1, col1);

    for(int ROW2 = row1-3; ROW2 <= row1+3; ROW2++) 
    {
        for(int COL2 = MOVINGLEFTCOL; COL2 < MOVINGRIGHTCOL; COL2++)
        {
            fmim2=mean(im2, M, N, ROW2 ,COL2);
            fsqau22=sqautocor(im2, fmim2, M, N, ROW2, COL2);
            float fscr = correlation(im1, im2, M, N, row1, col1, ROW2, COL2, fmim1, fmim2, fsqau11, fsqau22);   
            CV_IMAGE_ELEM(MatrixCoef2, float, ROW2, COL2 ) = fscr; 
            //float fcoef=sqrt(fscr*fscr);
        }
    }

    coIm2 = maxCoef(MatrixCoef2, MatrixCoef2->height, MatrixCoef2->width, row1-3,MOVINGLEFTCOL); 
    //printf("\r\nCor. de %f autour du point ligne %d colonne %d avec image de reference\r\n",coIm2.coefMax, coIm2.row, coIm2.col);
//  co3=coIm2;
    tab1[i]=(float)coIm2.row;
    tab2[j]=(float)coIm2.col;

/****************************************************************/

    int ifinalRow=(int)decision(tab1,4);
    int ifinalCol=(int)decision(tab2,4);
//  Coordinates coFinal = decision(co1,co2,co3);
    Offset ofTau=calculErreur(vaParameters.getDefaultPixelsForward(),RCENTER, CCENTER, ifinalRow, ifinalCol);
//  Offset ofTau=calculErreur(vaParameters.getDefaultPixelsForward(), RCENTER, CCENTER, coFinal.row, coFinal.col);
    cvReleaseMat(&im2);
    cvReleaseMat(&im1);
    cvReleaseImage(&MatrixCoef2);
    fclose(pFile1);
    fclose(pFile2);
    free(pHeader1);
    free(pHeader2);
        
    return ofTau.iTau2;
    }
}

/* Calcul de l'intercorrélation entre les 2 images */
float correlation(CvMat* I1, CvMat* I2, int m, int n, int row1, int col1, int row2, int col2, float fmim1, float fmim2, float fsqau11, float fsqau22)
{
    float fres=0,fcor=0;

    for (int j=-n; j<=n; j++)
        for(int i=-m; i<=m; i++)
        {
            fres=((CV_MAT_ELEM( *I1, unsigned char, row1+j, col1+i )-fmim1)*(CV_MAT_ELEM( *I2, unsigned char, row2+j, col2+i )-fmim2));
            fcor=fres+fcor;
        }
    fcor=fcor/((2*n+1)*(2*m+1)*sqrt(fsqau11*fsqau22));
    
    return fcor;

}

/* Calcul de la valeur moyenne */
float mean(CvMat* I, int m, int n, int row, int col)    
{
    float fmean=0;

    for (int j=-n; j<=n; j++)
        for(int i=-m; i<=m; i++)
            fmean=(CV_MAT_ELEM( *I, unsigned char, row+j, col+i ))+fmean;
    fmean=fmean/((2*n+1)*(2*m+1));
    
    return fmean;
}

/* Calcul de l'autocorrélation au carré */
float sqautocor(CvMat* I, float fmean, int m, int n, int row, int col)
{

    float fvar=0;

    for (int j=-n; j<=n; j++)
        for(int i=-m; i<=m; i++)
        {
            float felmt = CV_MAT_ELEM( *I, unsigned char, row+j, col+i );
            fvar=((felmt*felmt)-(fmean * fmean))+fvar;
        }
    fvar=fvar/((2*n+1)*(2*m+1));

    return fvar;
}

/* Calcul du décalage entre les images */
Offset calculErreur(int ref, int row1, int col1, int row2, int col2)
{
    int c1, c2 = 1;
    int r1 = 0;
    Offset Tau;

    c1 = (2047-ref)-(2047-col1); 
    c2 = c1 - col2; //décalage négatif quand on trouve le point après la position attendue -> arrêt moteur trop tôt

    r1 = row2-row1;

    Tau.iTau1 = r1;
    Tau.iTau2 = c2;
    
    printf("\r\n\t-----horizontal shift : %d \r\n\t----- vertical shift : %d\r\n", r1, c2);

    return Tau;
}

/* Recherche du coefficient d'intercorrélation maximal */
Coordinates maxCoef(IplImage* mat, int row, int col, int a, int b)
{
    Coordinates Point;
    float max=0; 

    for(int r=a; r<row; r++)
        for(int c=b; c<col; c++)
        {
            if(CV_IMAGE_ELEM(mat, float, r, c)>max)
            {
                max = CV_IMAGE_ELEM(mat, float, r, c);
                Point.row=r;
                Point.col=c;
                Point.coefMax=max;
            }
                
        }
    return Point;
}

float decision(float *tab, int nb_elem)
//Coordinates decision(Coordinates c1,Coordinates c2,Coordinates c3) 
{
    float x;
//  Coordinates xy;
    
    if ((fabs(tab[0]-tab[1])>OFFSETMAX) || (fabs(tab[1]-tab[2])>OFFSETMAX) || (fabs(tab[0]-tab[2])>OFFSETMAX))
    {
        printf("\r\n Warning : Problem while detecting column offset\r\n");
        int ref=vaParameters.getDefaultPixelsForward();
        x=CCENTER-ref; // si bug, on retourne la valeur théorique
    }   
    else
    {
        if(tab[0]==tab[1])
            x=tab[0];
        else if(tab[1]==tab[2])
                x=tab[1];
             else if(tab[0]==tab[2])
                    x=tab[2];
                 else
                    x=(tab[0]+tab[1]+tab[2])/3;
        
    }

    return x;
    
/*  if ((fabs(c1.col-c2.col)>OFFSETMAX) || (fabs(c2.col-c3.col)>OFFSETMAX) || (fabs(c1.col-c3.col)>OFFSETMAX))
    {
        printf("\r\n Warning : Problem while detecting column offset\r\n");
        if((c1.coefMax>c2.coefMax)&&(c1.coefMax>c3.coefMax))
           xy=c1;
        else if((c2.coefMax>c3.coefMax)&&(c2.coefMax>c1.coefMax))
                xy=c2;
             else
                xy=c3;
    }
    else
    {
        if(c1.col==c2.col)
           xy=c1;
        else if(c2.col==c3.col)
                xy=c2;
             else if(c1.col==c3.col)
                     xy=c3;
                  else
                  {
                    xy.row=(c1.row+c2.row+c3.row)/3;
                    xy.col=(c1.col+c2.col+c3.col)/3;
                    xy.coefMax=(c1.coefMax+c2.coefMax+c3.coefMax)/3;
                  }    
                 
    }
    return xy;*/
}
