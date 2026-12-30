#include "ltawriter.h"

CLTAWriter::CLTAWriter() :
	m_nNodeDepth(0),
	m_bPrintTab(false)
{
	m_pFile		= new CLTAFile;
	m_bOwnFile	= true;
}









//writes into a file that somebody else opened
CLTAWriter::CLTAWriter(CLTAFile* pFile) :
	m_nNodeDepth(0)
{
	LTASSERT(pFile, "Invalid CLTAFile pointer");

	m_pFile		= pFile;
	m_bOwnFile	= false;
}

CLTAWriter::CLTAWriter(const char* pszFilename, bool bCompress, bool bAppend) :
	m_nNodeDepth(0)
{
	m_pFile		= new CLTAFile;
	m_bOwnFile	= true;

	Open(pszFilename, bCompress, bAppend);
}

CLTAWriter::~CLTAWriter()
{
	if(m_bOwnFile)
	{
		Close();

		if(m_pFile)
		{
			delete m_pFile;
			m_pFile = NULL;
		}
	}
}
//determines if this object is valid for writing
bool CLTAWriter::IsValid() const
{
	return m_pFile->IsValid();
}
//open up the specified file for writing
bool CLTAWriter::Open(const char* pszFilename, bool bCompress, bool bAppend)
{
	//close out the existing file
	Close();
	m_nNodeDepth = 0;
	//we don't need an extra tab to start out
	m_bPrintTab			= false;
	m_bPrintNewline		= true;
	//open up the new one
	return m_pFile->Open(pszFilename, false, bCompress, bAppend);
}
//close the currently open file
bool CLTAWriter::Close()
{
	m_nNodeDepth = 0;
	return m_pFile->Close();
}
//begin a new node
bool CLTAWriter::BeginNode()
{
	ASSERT(IsValid());

	//print out the new line if needed
	if(m_bPrintNewline)
	{
		m_pFile->WriteByte((uint8)'\n');

		//print out the tabs
		for(uint32 nCurrTab = 0; nCurrTab < m_nNodeDepth; nCurrTab++)
		{
			m_pFile->WriteByte((uint8)'\t');
		}
	}
	else
	{
		m_pFile->WriteByte('\t');
	}

	//update the node depth
	m_nNodeDepth++;

	//print out the opening
	m_pFile->WriteByte((uint8)'(');

	//clear the tab flag
	m_bPrintTab = false;

	return true;
}


//end a node
bool CLTAWriter::EndNode()
{
	ASSERT(IsValid());

	//close off the node
	m_pFile->WriteByte((uint8)')');

	//move on to the next line
	m_pFile->WriteByte((uint8)'\n');


	//update the node depth
	if(m_nNodeDepth > 0)
	{
		m_nNodeDepth--;
	}
	else
	{
		ASSERT(false);
		return false;
	}

	uint32 nNumTabs = (m_nNodeDepth == 0) ? 0 : m_nNodeDepth - 1;

	//print out the tabs
	for(uint32 nCurrTab = 0; nCurrTab < nNumTabs; nCurrTab++)
	{
		m_pFile->WriteByte((uint8)'\t');
	}




	//we just moved onto a new line, values will need a tab
	m_bPrintTab		= true;
	m_bPrintNewline	= false;
	return true;
}
//write out strings. The second with the passed in length
//is for optimizations so strlen need not be called if it
//can already be determined ahead of time. 
bool CLTAWriter::Write(const char* pszString, bool bAddQuotes)
{
	return Write(pszString, strlen(pszString), bAddQuotes);
}
bool CLTAWriter::Write(const char* pszString, uint32 nLength, bool bAddQuotes)
{
	ASSERT(IsValid());

	//see if we need to print a tab or not
	if(m_bPrintTab)
	{
		m_pFile->WriteByte('\t');
		m_bPrintTab = false;
	}

	m_bPrintNewline = true;

	//begin the quotes
	if(bAddQuotes)
	{
		if(m_pFile->WriteByte((uint8)'\"') == false)
		{
			return false;
		}
	}

	//send out the string
	if(m_pFile->Write((uint8*)pszString, nLength) == false)
	{
		return false;
	}

	//close off the quotes
	if(bAddQuotes)
	{
		if(m_pFile->WriteByte((uint8)'\"') == false)
		{
			return false;
		}
	}

	//write the last space
	if(m_pFile->WriteByte((uint8)' ') == false)
	{
		return false;
	}

	return true;
}

bool CLTAWriter::BreakLine()
{
	ASSERT(IsValid());

	//write the carriage return
	if(m_pFile->WriteByte((uint8)'\n') == false)
	{
		return false;
	}

	uint32 nNumTabs = (m_nNodeDepth == 0) ? 0 : m_nNodeDepth - 1;

	//print out the tabs
	for(uint32 nCurrTab = 0; nCurrTab < nNumTabs; nCurrTab++)
	{
		m_pFile->WriteByte((uint8)'\t');
	}

	return true;
}

//allows the for formatting of output to be written
bool CLTAWriter::WriteF(bool bAddQuotes, const char* pszString, ...)
{
	ASSERT(IsValid());

	//see if we need to print a tab or not
	if(m_bPrintTab)
	{
		m_pFile->WriteByte('\t');
		m_bPrintTab = false;
	}

	m_bPrintNewline = true;

	//begin the quotes
	if(bAddQuotes)
	{
		if(m_pFile->WriteByte((uint8)'\"') == false)
		{
			return false;
		}
	}

	va_list vargs;
	va_start(vargs, pszString);

	//send out the string
	if(m_pFile->WriteStrFA(pszString, vargs) == false)
	{
		return false;
	}

	//close off the quotes
	if(bAddQuotes)
	{
		if(m_pFile->WriteByte((uint8)'\"') == false)
		{
			return false;
		}
	}

	//write the last space
	if(m_pFile->WriteByte((uint8)' ') == false)
	{
		return false;
	}

	return true;
}
