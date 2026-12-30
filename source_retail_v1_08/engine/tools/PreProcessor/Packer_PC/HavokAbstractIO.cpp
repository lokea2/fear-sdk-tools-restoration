#include <stdlib.h>
#include "bdefs.h"
#include "iltoutconverter.h"
#include "HavokAbstractIO.h"

int CHavokAbstractIO::write(const void* pBuffer, int nBytes)
{
#line 57 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\PreProcessor\\Packer_PC\\HavokAbstractIO.cpp"
	LTASSERT(IsOpen(), "Error: Writing to file that is not opened");
	return m_pOutFile->WriteDataRaw(pBuffer, nBytes) ? nBytes : 0;
}

int CHavokAbstractIO::seek(int nOffset, SeekWhence eWhence)
{
#line 81
	LTASSERT(IsOpen(), "Error: Seeking in file that is not opened");

	switch (eWhence)
	{
	case STREAM_SET:
		if (m_pOutFile->SeekTo(nOffset) != LT_OK)
			return 1;
		break;

	case STREAM_CUR:
		if (m_pOutFile->SeekTo(m_pOutFile->GetPos() + nOffset) != LT_OK)
		{
			return 1;
		}
		break;

	case STREAM_END:
		return 1;

	default:
		LTERROR("Error: Unexpected seek type");
		return 1;
	}

	return 0;
}

CHavokAbstractIO::~CHavokAbstractIO() { m_pOutFile = 0; }


int CHavokAbstractIO::tell() const
{
	LTASSERT(IsOpen(), "Error: Getting position of file that is not opened");
	return static_cast<int>(m_pOutFile->GetPos());
}

CHavokAbstractIO::CHavokAbstractIO(ILTOutConverter* pOutFile)
	: m_pOutFile(0)
{
	if (pOutFile)
		m_pOutFile = pOutFile;
}

void CHavokAbstractIO::operator delete(void* pMemory)
{
	const uint16 nAllocationSize = static_cast<CHavokAbstractIO*>(pMemory)->m_memSizeAndFlags;
	hkMemoryInstance->deallocateChunk(pMemory, nAllocationSize, HK_MEMORY_CLASS_STREAM);
}
