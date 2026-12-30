#ifndef HAVOK_ABSTRACT_IO_H
#define HAVOK_ABSTRACT_IO_H

#include "hkStreamWriter.h"

class ILTOutConverter;

// Havok's stream writer over the packer's output file.
class CHavokAbstractIO : public hkStreamWriter
{
public:
	explicit CHavokAbstractIO(ILTOutConverter* pOutFile);
	virtual ~CHavokAbstractIO();
	virtual hkBool isOk() const { return hkBool(IsOpen()); }
	virtual hkBool seekTellSupported() const { return hkBool(true); }
	virtual int write(const void* pBuffer, int nBytes);
	virtual int seek(int nOffset, SeekWhence eWhence);
	virtual int tell() const;

	static void operator delete(void* pMemory);

private:
	bool IsOpen() const { return m_pOutFile != 0; }

	ILTOutConverter* m_pOutFile;
};

#endif
