//-----------------------------------------------------------------------------------------
// wave_compression.h
//
// Decompresses the wave files of the game, which are MP3 inside of a wave file. (The names
// of the class, of Decompress and of its parameters and of m_pFile_image are those of the asserts, the
// other names are ours.)
//
//-----------------------------------------------------------------------------------------
#ifndef __WAVE_COMPRESSION_H__
#define __WAVE_COMPRESSION_H__

#include <new>
#include <windows.h>
#include <mmsystem.h>
#include <mmreg.h>
#include <msacm.h>

class CWaveCompression
{
public:

	CWaveCompression();
	~CWaveCompression();

	//loads the whole input file into memory
	bool	LoadFile(const char* pszFileName);

	//writes a block of memory to a file
	bool	SaveFile(const char* pszFileName, const void* pData, DWORD dwSize);

	//gives an uncompressed image of the loaded file, that the caller has to delete
	bool	Decompress(BYTE** ppData, DWORD* pdwSize);

private:

	//opens the codec for MP3
	bool	InitCodec();

	HACMDRIVERID	m_hDriverID;
	HACMDRIVER		m_hDriver;

	BYTE*			m_pFile_image;
	DWORD			m_dwFileSize;
};

#endif
