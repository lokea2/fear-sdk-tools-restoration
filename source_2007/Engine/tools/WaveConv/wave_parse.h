//-----------------------------------------------------------------------------------------
// wave_parse.h
//
// Finds the format and the samples in a wave file.
//-----------------------------------------------------------------------------------------
#ifndef __WAVE_PARSE_H__
#define __WAVE_PARSE_H__

#include <windows.h>
#include <mmsystem.h>

//finds the format and the samples in the image of a wave file
bool ParseWaveFile(BYTE* pImage, WAVEFORMATEX** ppFormat, DWORD* pdwFormatSize, BYTE** ppData, DWORD* pdwDataSize);

#endif
