//-----------------------------------------------------------------------------------------
// wave_parse.cpp
//
// Finds the format and the samples in a wave file.
// (The names of the file and of the function are ours. The function was in a file of its
// own: in Decompress the compiler keeps writes to variables whose address the function gets,
// it removes them when it has seen the function.)
//
//-----------------------------------------------------------------------------------------
#include "wave_parse.h"

//the types of the chunks of a wave file
#define CHUNK_RIFF		mmioFOURCC('R', 'I', 'F', 'F')
#define CHUNK_FMT		mmioFOURCC('f', 'm', 't', ' ')
#define CHUNK_DATA		mmioFOURCC('d', 'a', 't', 'a')
#define CHUNK_FACT		mmioFOURCC('f', 'a', 'c', 't')
#define CHUNK_GUID		mmioFOURCC('g', 'u', 'i', 'd')
#define CHUNK_WAVH		mmioFOURCC('w', 'a', 'v', 'h')

//finds the format and the samples in the image of a wave file
bool ParseWaveFile(BYTE* pImage, WAVEFORMATEX** ppFormat, DWORD* pdwFormatSize, BYTE** ppData, DWORD* pdwDataSize)
{
	*pdwFormatSize	= 0;
	*pdwDataSize	= 0;
	*ppFormat		= NULL;
	*ppData			= NULL;

	DWORD dwSize;
	for(;;)
	{
		DWORD dwChunk = *(DWORD*)pImage;
		pImage += sizeof(DWORD);

		switch(dwChunk)
		{
		case CHUNK_RIFF:
			//skip the size, the type of the file is skipped as an unknown chunk
			pImage += sizeof(DWORD);
			break;

		case CHUNK_FMT:
			dwSize = *(DWORD*)pImage;
			pImage += sizeof(DWORD);
			*ppFormat = (WAVEFORMATEX*)pImage;
			*pdwFormatSize = dwSize;
			pImage += dwSize;
			break;

		case CHUNK_DATA:
			dwSize = *(DWORD*)pImage;
			pImage += sizeof(DWORD);
			*ppData = pImage;
			*pdwDataSize = dwSize;
			if(*ppData)
				return true;
			return false;

		case CHUNK_FACT:
		case CHUNK_GUID:
		case CHUNK_WAVH:
			dwSize = *(DWORD*)pImage;
			pImage += sizeof(DWORD);
			pImage += dwSize;
			break;
		}
	}
}
