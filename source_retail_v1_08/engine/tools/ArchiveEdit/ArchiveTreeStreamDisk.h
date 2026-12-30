// CArchiveTreeStreamDisk: a file that was added but not packed yet. File and class names come from the assertions of the build of 2007
#ifndef __ARCHIVETREESTREAMDISK_H__
#define __ARCHIVETREESTREAMDISK_H__

#include "ArchiveTreeStream.h"
#include "ArchiveTreeEventHandler.h"
#include "ArchiveTreeFile.h"

class CArchiveTree;

class CArchiveTreeStreamDisk : public CArchiveTreeStream, public CArchiveTreeEventHandler
{
public:
	enum { BUFFER_SIZE = 0x10000 };

	CArchiveTreeStreamDisk(CArchiveTree* pArchive, CArchiveTreeFile* pFile, const wchar_t* wszName, const TSinkList& Sinks);
	virtual ~CArchiveTreeStreamDisk();

	STDMETHOD(QueryInterface)(REFIID riid, void** ppvObject);
	STDMETHOD(Read)(void* pv, ULONG cb, ULONG* pcbRead);
	STDMETHOD(Write)(const void* pv, ULONG cb, ULONG* pcbWritten);
	STDMETHOD(Seek)(LARGE_INTEGER dlibMove, DWORD dwOrigin, ULARGE_INTEGER* plibNewPosition);
	STDMETHOD(SetSize)(ULARGE_INTEGER libNewSize);
	STDMETHOD(CopyTo)(IStream* pstm, ULARGE_INTEGER cb, ULARGE_INTEGER* pcbRead, ULARGE_INTEGER* pcbWritten);
	STDMETHOD(Commit)(DWORD grfCommitFlags);
	STDMETHOD(Revert)();
	STDMETHOD(LockRegion)(ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType);
	STDMETHOD(UnlockRegion)(ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType);
	STDMETHOD(Stat)(STATSTG* pstatstg, DWORD grfStatFlag);
	STDMETHOD(Clone)(IStream** ppstm);

protected:
	CArchiveTree*		m_pArchive;
	CArchiveTreeFile*	m_pFile;
	std::wstring		m_sName;
	HANDLE				m_hFile;
	uint8*				m_pBuffer;
};

#endif
