// CArchiveTreeStreamPacked: a file inside the archive. File and class names come from the assertions of the build of 2007
#ifndef __ARCHIVETREESTREAMPACKED_H__
#define __ARCHIVETREESTREAMPACKED_H__

#include "ArchiveTreeStream.h"
#include "ArchiveTreeEventHandler.h"
#include "ArchiveTreeFile.h"
#include "zlib.h"

class CArchiveTree;

class CArchiveTreeStreamPacked : public CArchiveTreeStream, public CArchiveTreeEventHandler
{
public:
	enum { BUFFER_SIZE = 0x10000 };

	CArchiveTreeStreamPacked(CArchiveTree* pArchive, CArchiveTreeFile* pFile, const wchar_t* wszName, const wchar_t* wszArchivePath, const TSinkList& Sinks);
	virtual ~CArchiveTreeStreamPacked();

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
	HANDLE				m_hFile;
	CArchiveTree*		m_pArchive;
	CArchiveTreeFile*	m_pFile;
	std::wstring		m_sName;
	// both buffers are in m_pBuffers
	uint8*				m_pBuffers;
	uint8*				m_pInBuffer;
	uint8*				m_pCopyBuffer;
	LONG				m_nPosition;
	LONG				m_nPositionHigh;
	z_stream			m_Stream;
	bool				m_bEnd;
	// packed bytes that were not read yet
	uint64				m_nLeft;
};

#endif
