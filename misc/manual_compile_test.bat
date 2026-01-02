g++ -I../include -I../../ThirdParty/third_party/duma/include ^
    -I../../ThirdParty/third_party/fbgrab ^
    -I../../ThirdParty/third_party/Ifc51/include ^
    -I../../ThirdParty/third_party/libsndfile-1_0_16/include ^
    -I../../ThirdParty/third_party/intel/include ^
    -I../../ThirdParty/third_party/opencv/include ^
    -O0 -g3 -Wno-sign-compare -Wno-long-long -Wall -c -fmessage-length=0 ^
    -osrc\segment_adaptive.o ^
    ..\src\segment_adaptive.cpp

g++ -oVisualAudio.exe src\wavAccess.o src\vacenter.o src\vaParameters.o ^
     src\statTool.o src\segmentor.o src\segment_seuilLocal.o ^
     src\segment_grooveModelLocalThreshold.o src\segment_grooveModelLSQ.o ^
     src\segment_adaptive.o src\segment_LSQ.o src\outputMessages.o ^
     src\logFile.o src\localisator_tool.o src\fwdInfoFile.o src\filter.o ^
     src\fft.o src\diffTool.o src\corruptedPixelMap.o src\bdrsSound.o ^
     src\acquiredRing_saveRing.o src\acquiredRing.o src\VisualAudioCode.o ^
     src\VAtraceCorrection.o src\VAtraceCollection.o src\VAtrace.o ^
     src\VAring.o src\VATraceInOut.o src\VAScanner.o src\VAPolynomialCorrector.o ^
     src\VALostpointsCollection.o src\VACamera.o src\StdAfx.o ^
     src\PutRingsTogetherBlock.o src\LMSTool.o src\Correlation.o ^
     src\BDRStraceExtraction.o src\BDRSlinkingGeneral.o src\BDRShistogram.o ^
     src\BDRSTraceCollection.o src\BDRSSignalCharacteristics.o src\BDRS.o ^
     src\AudioProc.o src\AudioFilters.o ^
     ..\..\ThirdParty\third_party\fbgrab\fbgrab.obj ^
     ..\..\ThirdParty\third_party\Ifc51\lib\ifc14.lib ^
     ..\..\ThirdParty\third_party\Ifc51\lib\ifcapi.lib ^
     ..\..\ThirdParty\third_party\opencv\lib\cxcore.lib ^
     ..\..\ThirdParty\third_party\intel\Lib\MSVC\nsp.lib ^
     ..\..\ThirdParty\third_party\libsndfile-1_0_16\lib\libsndfile-1.dll ^
     ..\..\ThirdParty\third_party\opencv\lib\cv.lib
     
rem      ..\..\ThirdParty\third_party\Ifc51\lib\ifc14.dll ^
rem     ..\..\ThirdParty\third_party\Ifc51\lib\ifcapi.dll ^
rem     ..\..\ThirdParty\third_party\Ifc51\lib\ifcdsp14.dll ^
rem     ..\..\ThirdParty\third_party\intel\lib\msvc\nsp.dll ^

