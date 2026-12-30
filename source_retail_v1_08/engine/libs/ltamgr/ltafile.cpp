#include "ltafile.h"
#include <stdio.h>

//default constructor
CLTAFile::CLTAFile() :
	m_bCompressed(false),
	m_bCompressedAppend(false)
{
	m_szTempFilename[0] = '\0';
	m_szFilename[0] = '\0';
}

//constructor that opens up a file
CLTAFile::CLTAFile(const char* pszFilename, bool bRead, bool bCompressed, bool bAppend) :
	m_bCompressed(false),
	m_bCompressedAppend(false)
{
	m_szTempFilename[0] = '\0';
	m_szFilename[0] = '\0';

	//open the file
	Open(pszFilename, bRead, bCompressed, bAppend);
}


//destructor
CLTAFile::~CLTAFile()
{
	Close();
}


//open up a specific file, specifying the mode whether it be read (true)
//or write (false), and whether or not the file is compressed
bool CLTAFile::Open(const char* pszFilename, bool bRead, bool bCompressed, bool bAppend)
{
	//save the compressed scheme
	m_bCompressed = bCompressed;
	m_bCompressedAppend = false;

	//get the open type
	CLTAFileBuffer::EOpenMode eMode = (bRead) ? CLTAFileBuffer::OPEN_READ : 
												CLTAFileBuffer::OPEN_WRITE;

	if(m_bCompressed)
	{
		if(bAppend)
		{
			//compressed files can't be appended to, so decompress it into a temporary file and append to that
			if(!BeginCompressedAppend(pszFilename))
				return false;

			m_bCompressed = false;
			pszFilename = m_szTempFilename;
		}
		else
		{
			//try and open it
			return m_CompressedFile.Open(pszFilename, eMode, CLTAFileBuffer::DEFAULT_BUFFER_SIZE, false);
		}
	}

	return m_FileBuffer.Open(pszFilename, eMode, CLTAFileBuffer::DEFAULT_BUFFER_SIZE, bAppend);
}


//closes the file. This will return true if no errors were encountered
//in the course of the file, or false if an error occurred
bool CLTAFile::Close()
{
	if(m_bCompressedAppend)
	{
		return EndCompressedAppend();
	}
	else if(m_bCompressed)
	{
		return m_CompressedFile.Close();
	}
	else
	{
		return m_FileBuffer.Close();
	}
}


//determine if the file is open and valid for use
bool CLTAFile::IsValid() const
{
	if(m_bCompressed)
	{
		return m_CompressedFile.IsValid();
	}
	else
	{
		return m_FileBuffer.IsValid();
	}
}

//decompresses the given file into a temporary file that can be appended to
bool CLTAFile::BeginCompressedAppend(const char* pszFilename)
{
	bool bSuccess = true;

	const char* pszTempFilename = tempnam("c:\\temp", "lta");
	if(!pszTempFilename)
		return false;

	LTStrCpy(m_szTempFilename, pszTempFilename, LTARRAYSIZE(m_szTempFilename));
	LTStrCpy(m_szFilename, pszFilename, LTARRAYSIZE(m_szFilename));

	CLTAFile InFile;
	InFile.Open(pszFilename, true, true);

	CLTAFile OutFile(m_szTempFilename, false, false);

	uint8 nByte;
	while(InFile.ReadByte(nByte))
	{
		if(!OutFile.WriteByte(nByte))
			bSuccess = false;
	}

	OutFile.Close();
	InFile.Close();

	m_bCompressedAppend = bSuccess;
	return bSuccess;
}

//compresses the temporary file back into the real file and removes it
bool CLTAFile::EndCompressedAppend()
{
	bool bSuccess = true;

	m_FileBuffer.Close();

	if(!m_szFilename[0] || !m_szTempFilename[0])
		return false;

	CLTAFile InFile;
	if(!InFile.Open(m_szTempFilename, true, false))
		return false;

	CLTAFile OutFile(m_szFilename, false, true);
	if(!OutFile.IsValid())
	{
		InFile.Close();
		return false;
	}

	uint8 nByte;
	while(InFile.ReadByte(nByte))
	{
		if(!OutFile.WriteByte(nByte))
			bSuccess = false;
	}

	OutFile.Close();
	InFile.Close();

	remove(m_szTempFilename);
	m_szTempFilename[0] = '\0';
	m_szFilename[0] = '\0';

	return bSuccess;
}
