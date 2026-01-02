/*-------------------------------------------------------
 corruptedPixelMap.h

 Sylvain Stotzer
 created: 30.09.05 Fribourg
 last modified: 

 Functions: generate a map of the corrupted pixels 
			based on the image analysis:
			1) ring image is smoothed
			2) original image is compared to the smoothed image
			3) the pixels which are too different in both images are marked as corrupted

The map is then used as follows, either
- correction of the corrupted pixels by a linear interpolation of 
  the surroundings pixels (oin the tangential direction)
- the edge detection and groove reconstruction process check 
  whether the pixels are corrupted or not, in order to decide whether to use them

 possible optimization: check only every second column, 
			because in any case the access method (isCorrupted()) 
			checks if the surroundings pixels are corrupted
---------------------------------------------------------*/
#ifndef CORRUPTEDPIXELMAP
#define CORRUPTEDPIXELMAP 

#include "VACamera.h"
#include "statTool.h"

typedef enum {
	PIX_OK=0,
	PIX_SMALLDEFECT=1,
	PIX_LARGEDEFECT_BLACKTOWHITE=2,
	PIX_LARGEDEFECT_WHITETOBLACK=3}vaPixelState;

// parameters used for the corrupted pixels map
typedef struct {
	long				totalSize;
	unsigned long		nbOfLines;	//	nombre de lignes par anneau
	small_index_t		nbOfCol;		//	nombre de colonnes par anneau
	vaCameraImageTyp*	originalImage;
	int*				corruptedMap;
	long				lCorruptedPixelsCount;
	long				currentLineIndex;		// has to be set for a line by line access

	unsigned int		filterSize;
	int					diffLimit;
	float				smallDefectThreshold;
	float				smallDefectFixPart;
	float				smallDefectDynamicPart;
	float				largeDefectThreshold;
	float				largeDefectFixPart;
	float				largeDefectDynamicPart;
} pixMapParams;

// corrupted pixels map functions and access
class corruptedPixelMap
{
public:
	corruptedPixelMap();
	~corruptedPixelMap();

	void initCorruptedPixelMap(vaCameraImageTyp* _originalImage,
					long _nbOfLines,
					small_index_t _nbOfCol);
	void freeMemory();
	
	// map creation method
	void createCorruptedPixMap(vaCameraImageTyp* _originalImage,
								long _nbOfLines,
								small_index_t _nbOfCol);
	void checkForLargeDefectsArea();

	// correct image
	void createCorrectedImageWithoutCorruptedPix(vaCameraImageTyp* _originalImage,
														long _nbOfLines, 
														small_index_t _nbOfCol);

	// map pixel access methods
	bool isCorrupted(long lineIndex, small_index_t colIndex);
	bool isCorrupted(small_index_t colIndex);
	void setLineIndex(long lineIndex);

protected:
// new method
	vaPixelState checkIfCorrupted(float currentPixelValue, float meanBefore, float meanAfter);
	// member functions
	void getFilteredImage();

	void saveCorruptedPixelMap(const char* pcFileName);
	void initMapToFalse(int* tmpMap);
	unsigned int getLineIndex(long currentLineIndex);
	void setPixelCorrupted(long lineIndex, int colIndex, int pixelState);
	void setAreaCorrupted(long startLineIndex,
						long endLineIndex,
						int startColIndex,
						int endColIndex,
						int pixelState);
	void setAreaCorrupted(long lineIndex, 
						int startColIndex,  
						int endColIndex,
						int pixelState);

	long smallDefectPixCounter;	//	statistics
	long largeDefectPixCounter;	//	statistics
private:
	static		pixMapParams pixMap;
};

extern 	corruptedPixelMap copima;

#endif
