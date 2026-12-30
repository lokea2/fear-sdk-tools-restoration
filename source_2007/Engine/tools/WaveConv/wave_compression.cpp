//-----------------------------------------------------------------------------------------
// wave_compression.cpp
//
// Decompresses the wave files of the game, which are MP3 inside of a wave file.
//
//-----------------------------------------------------------------------------------------
#include "wave_compression.h"
#include "wave_parse.h"
#include "ltassert.h"
#include <stdio.h>

bool CWaveCompression::InitCodec()
{
	HMODULE hCodec = LoadLibrary("L3CODECA.ACM");
	if(!hCodec)
	{
		printf("ERROR - [Codec Not Found] - Failed to locate 'L3CODECA.ACM'. Please reinstall the codec.\n");
		return false;
	}

	FARPROC pfnDriverProc = GetProcAddress(hCodec, "DriverProc");
	if(acmDriverAdd(&m_hDriverID, hCodec, (LPARAM)pfnDriverProc, 0, ACM_DRIVERADDF_FUNCTION))
	{
		printf("ERROR - [Codec Error] - Failed to initialize 'L3CODECA.ACM' Codec. The Codec may be corrupt. Please reinstall the codec.\n");
		FreeLibrary(hCodec);
		return false;
	}

	if(acmDriverOpen(&m_hDriver, m_hDriverID, 0))
	{
		printf("ERROR - [Codec Error] - Failed to open 'L3CODECA.ACM' Codec. The Codec may be corrupt. Please reinstall the codec.\n");
		return false;
	}

	return true;
}

bool CWaveCompression::LoadFile(const char* pszFileName)
{
	HANDLE hFile = CreateFile(pszFileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if(hFile == INVALID_HANDLE_VALUE)
	{
		printf("ERROR - [File Open Failed] - Failed to open input file '%s'\n", pszFileName);
		return false;
	}

	m_dwFileSize = GetFileSize(hFile, NULL);
	m_pFile_image = new BYTE[m_dwFileSize];
	if(!m_pFile_image)
	{
		printf("ERROR - [Out of Memory] - Ran out of memory trying to allocate %d bytes\n", m_dwFileSize);
		return false;
	}

	DWORD dwRead;
	ReadFile(hFile, m_pFile_image, m_dwFileSize, &dwRead, NULL);
	CloseHandle(hFile);
	return true;
}

bool CWaveCompression::SaveFile(const char* pszFileName, const void* pData, DWORD dwSize)
{
	HANDLE hFile = CreateFile(pszFileName, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if(hFile == INVALID_HANDLE_VALUE)
	{
		printf("ERROR - [File Save Error] - Failed to open '%s'\n", pszFileName);
		return false;
	}

	DWORD dwWritten;
	WriteFile(hFile, pData, dwSize, &dwWritten, NULL);
	CloseHandle(hFile);
	return true;
}

bool CWaveCompression::Decompress(BYTE** ppData, DWORD* pdwSize)
{
#line 128
	LTASSERT(m_pFile_image, __FUNCTION__);
	LTASSERT(ppData, __FUNCTION__);
	LTASSERT(pdwSize, __FUNCTION__);

	if(!ppData || !pdwSize)
		return false;

	*ppData		= NULL;
	*pdwSize	= 0;

	DWORD			dwFormatSize	= 0;
	DWORD			dwDataSize		= 0;
	WAVEFORMATEX*	pFormat			= NULL;
	BYTE*			pData			= NULL;

	if(!ParseWaveFile(m_pFile_image, &pFormat, &dwFormatSize, &pData, &dwDataSize))
	{
		printf("ERROR - [Wave File Error] - Invalid wave file format\n");
		return false;
	}

	//a file that isn't compressed is only copied
	if(!pFormat || (pFormat->wFormatTag == WAVE_FORMAT_PCM))
	{
		*ppData = new BYTE[m_dwFileSize];
		if(!*ppData)
			return false;

		memcpy(*ppData, m_pFile_image, m_dwFileSize);
		*pdwSize = m_dwFileSize;
		return true;
	}
	else
	{
		WAVEFORMATEX* pSource = pFormat;
		WORD wTag = pFormat->wFormatTag;
		//(the inner block is proven by the order of the compare and the stores into Header)
		{
			WAVEFORMATEX DestFormat;
			memset(&DestFormat, 0, sizeof(DestFormat));
			DestFormat.cbSize		= sizeof(DestFormat);
			DestFormat.wFormatTag	= WAVE_FORMAT_PCM;
			DWORD	dwDestSize;
			BYTE*	pDest;
			if(wTag == WAVE_FORMAT_MPEGLAYER3)
			{
				acmFormatSuggest(m_hDriver, pSource, &DestFormat, sizeof(DestFormat), ACM_FORMATSUGGESTF_WFORMATTAG);

				float fSeconds = (float)dwDataSize / (float)pSource->nAvgBytesPerSec;
				dwDestSize = DestFormat.nBlockAlign * (DWORD)(fSeconds * (float)DestFormat.nSamplesPerSec + 0.5f) + 0x4000;

				pDest = new BYTE[dwDestSize];
				memset(pDest, 0, dwDestSize);
			}
			else
			{
				printf("ERROR - [Wave File Error] - Unsupported compression format\n");
				return false;
			}

			ACMSTREAMHEADER Header;
			memset(&Header, 0, sizeof(Header));
			Header.cbStruct		= sizeof(Header);
			Header.pbSrc		= pData;
			Header.cbSrcLength	= dwDataSize;
			Header.pbDst		= pDest;
			Header.cbDstLength	= dwDestSize;

			HACMSTREAM hStream = NULL;

			if(pSource->wFormatTag == WAVE_FORMAT_MPEGLAYER3)
			{
				HACMDRIVER hDriver = m_hDriver;
				MMRESULT nResult = acmStreamOpen(&hStream, hDriver, pSource, &DestFormat, NULL, 0, 0, ACM_STREAMOPENF_NONREALTIME);
				if(nResult)
				{
					delete [] pDest;
					printf("ERROR - [Compression Error] - Failed to open the wave stream.  Error code: '%d'.\n", nResult);
					return false;
				}

				nResult = acmStreamPrepareHeader(hStream, &Header, 0);
				if(nResult)
				{
					delete [] pDest;
					printf("ERROR - [Compression Error] - Failed to prepare the wave stream.  Error code: '%d'.\n", nResult);
					return false;
				}

				nResult = acmStreamConvert(hStream, &Header, 0);
				if(nResult)
				{
					delete [] pDest;
					printf("ERROR - [Compression Error] - Failed to convert the wave stream.  Error code: '%d'.\n", nResult);
					return false;
				}
			}
			else
			{
				printf("ERROR - [Wave File Error] - Unsupported compression format\n");
				return false;
			}

			acmStreamClose(hStream, 0);

			DWORD dwFileSize = Header.cbDstLengthUsed + 44;
			dwDataSize	= Header.cbDstLengthUsed;
			pData		= pDest;
			BYTE* pCurr = new BYTE[dwFileSize];

			*pdwSize	= dwFileSize;
			*ppData		= pCurr;

			pCurr[0] = 'R';
			pCurr[1] = 'I';
			pCurr[2] = 'F';
			pCurr[3] = 'F';
			pCurr += 4;
			*(DWORD*)pCurr = dwFileSize - 8;
			pCurr += 4;
			pCurr[0] = 'W';
			pCurr[1] = 'A';
			pCurr[2] = 'V';
			pCurr[3] = 'E';
			pCurr[4] = 'f';
			pCurr[5] = 'm';
			pCurr[6] = 't';
			pCurr[7] = ' ';
			pCurr += 8;
			*(DWORD*)pCurr = 16;
			pCurr += 4;
			//(this copies the size of the format of the source, 30 bytes: the end is overwritten below)
			memcpy(pCurr, &DestFormat, dwFormatSize);
			pCurr += 16;
			pCurr[0] = 'd';
			pCurr[1] = 'a';
			pCurr[2] = 't';
			pCurr[3] = 'a';
			pCurr += 4;
			*(DWORD*)pCurr = Header.cbDstLengthUsed;
			pCurr += 4;
			memcpy(pCurr, pDest, Header.cbDstLengthUsed);

			delete [] pDest;
			return true;
		}
	}
}

CWaveCompression::CWaveCompression()
{
	m_pFile_image = NULL;
	InitCodec();
}

CWaveCompression::~CWaveCompression()
{
	if(m_pFile_image)
	{
		delete [] m_pFile_image;
		m_pFile_image = NULL;
	}

	acmDriverClose(m_hDriver, 0);
}
