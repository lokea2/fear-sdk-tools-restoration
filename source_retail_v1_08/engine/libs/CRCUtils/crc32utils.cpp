//---------------------------------------------------------------------------------
// CRC32Utils.cpp
//
// CRC utility functions.
//
// Reconstructed.  The names of the file, of CRC32Table with its Calc and of
// g_CRCTable come from the library Shared_CRC.lib of the SDK, the names of the
// local variables are ours.
//---------------------------------------------------------------------------------

#include "stdafx.h"
#include "crc32utils.h"
#include "ltfileread.h"
#include "ltfileoperations.h"

class CRC32Table
{
public:

	CRC32Table()
	{
		for(uint32 nEntry = 0; nEntry < 256; ++nEntry)
		{
			uint32 nValue = nEntry;
			for(uint32 nBit = 0; nBit < 8; ++nBit)
			{
				if(nValue & 1)
					nValue = (nValue >> 1) ^ 0xEDB88320;
				else
					nValue >>= 1;
			}
			m_Table[nEntry] = nValue;
		}
	}

	// adds one byte to the CRC
	void Calc(uint32& nCRC, uint8 nByte)
	{
		nCRC = (nCRC >> 8) ^ m_Table[(nCRC ^ nByte) & 0xFF];
	}

private:

	uint32 m_Table[256];
};

CRC32Table g_CRCTable;

// the CRC of the contents followed by the name in upper case, without folder and extension
uint32 CRC32Utils::CalcFileCRC(const char* pszFilename, char const* pszRealName)
{
	CLTFileRead File;
	if(!File.Open(pszFilename))
		return 0;

	uint64 nFileSize = 0;
	if(!File.GetFileSize(nFileSize))
		return 0;

	uint32 nCRC = 0xFFFFFFFF;
	uint8 Buffer[1024];
	while(nFileSize)
	{
		uint32 nRead = (uint32)LTMIN(nFileSize, (uint64)sizeof(Buffer));
		nFileSize -= nRead;
		if(!File.Read(Buffer, nRead))
			return 0;

		for(uint32 nByte = 0; nByte < nRead; ++nByte)
			g_CRCTable.Calc(nCRC, Buffer[nByte]);
	}
	File.Close();

	char szName[MAX_PATH * 2];
	LTFileOperations::SplitPath(pszRealName, NULL, szName, NULL);
	LTStrUpr(szName);
	for(char* pszChar = szName; *pszChar; ++pszChar)
		g_CRCTable.Calc(nCRC, *pszChar);

	return ~nCRC;
}

uint32 CRC32Utils::CalcFileCRC(const char* pszFilename)
{
	return CalcFileCRC(pszFilename, pszFilename);
}

uint32 CRC32Utils::CalcDataCRC(const void* pData, uint32 nDataSize)
{
	if(!nDataSize)
		return 0;

	uint32 nCRC = 0xFFFFFFFF;
	const uint8* pBytes = (const uint8*)pData;
	for(uint32 nByte = 0; nByte < nDataSize; ++nByte)
		g_CRCTable.Calc(nCRC, pBytes[nByte]);
	return ~nCRC;
}
