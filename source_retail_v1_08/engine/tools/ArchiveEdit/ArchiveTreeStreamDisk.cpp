//------------------------------------------------------------------
// ArchiveTreeStreamDisk.cpp
//
// Reads a file that lies on the disk
//------------------------------------------------------------------
#include "stdafx.h"
#include <atlsafe.h>
#include "ArchiveTree.h"
#include "ArchiveTreeStreamDisk.h"

CArchiveTreeStreamDisk::CArchiveTreeStreamDisk(CArchiveTree* pArchive, CArchiveTreeFile* pFile, const wchar_t* wszName, const TSinkList& Sinks) :
	m_pArchive(pArchive),
	m_pFile(pFile),
	m_sName(wszName)
{
	for(uint32 nSink = 0; nSink < Sinks.size(); ++nSink)
		m_Sinks.push_back(Sinks[nSink]);

	m_hFile = NULL;
	m_pBuffer = NULL;
	m_hFile = CreateFileW(m_pFile->m_sSourceFile.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if(m_hFile == INVALID_HANDLE_VALUE)
		m_hFile = NULL;
	if(m_hFile)
		m_pBuffer = new uint8[BUFFER_SIZE];
}

CArchiveTreeStreamDisk::~CArchiveTreeStreamDisk()
{
	if(m_pBuffer)
		delete[] m_pBuffer;
	if(m_hFile)
		CloseHandle(m_hFile);
}

STDMETHODIMP CArchiveTreeStreamDisk::QueryInterface(REFIID riid, void** ppvObject)
{
	if(!ppvObject)
		return E_POINTER;
	if(riid == IID_IUnknown)
		*ppvObject = this;
	else if(riid == IID_ISequentialStream)
		*ppvObject = this;
	else if(riid == IID_IStream)
		*ppvObject = this;
	else
	{
		*ppvObject = NULL;
		return E_NOINTERFACE;
	}
	AddRef();
	return S_OK;
}

STDMETHODIMP CArchiveTreeStreamDisk::Read(void* pv, ULONG cb, ULONG* pcbRead)
{
	if(m_pArchive && m_pArchive->IsCancelled())
		return E_FAIL;

	std::wstring sStatus(L"Extracting: ");
	sStatus += m_sName;
	SetStatus(CComBSTR(sStatus.c_str()));

	if(!pv)
		return E_POINTER;
	if(!cb)
		return E_INVALIDARG;
	if(!m_hFile)
		return E_NOTIMPL;

	DWORD dwRead;
	ReadFile(m_hFile, pv, cb, &dwRead, NULL);
	if(pcbRead)
		*pcbRead = dwRead;
	return S_OK;
}

STDMETHODIMP CArchiveTreeStreamDisk::Write(const void* pv, ULONG cb, ULONG* pcbWritten)
{
	return E_NOTIMPL;
}

// the new position is not returned
STDMETHODIMP CArchiveTreeStreamDisk::Seek(LARGE_INTEGER dlibMove, DWORD dwOrigin, ULARGE_INTEGER* plibNewPosition)
{
	if(m_pArchive && m_pArchive->IsCancelled())
		return E_FAIL;
	if(!m_hFile)
		return E_NOTIMPL;

	LONG nHigh = dlibMove.HighPart;
	if(SetFilePointer(m_hFile, dlibMove.LowPart, &nHigh, dwOrigin) == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR)
		return E_FAIL;
	return S_OK;
}

STDMETHODIMP CArchiveTreeStreamDisk::SetSize(ULARGE_INTEGER libNewSize)
{
	return E_NOTIMPL;
}

// copies at most one buffer
STDMETHODIMP CArchiveTreeStreamDisk::CopyTo(IStream* pstm, ULARGE_INTEGER cb, ULARGE_INTEGER* pcbRead, ULARGE_INTEGER* pcbWritten)
{
	if(m_pArchive && m_pArchive->IsCancelled())
		return E_FAIL;

	uint64 nSize = min(BUFFER_SIZE, cb.QuadPart);

	ULONG nRead;
	HRESULT hr = Read(m_pBuffer, (ULONG)nSize, &nRead);
	if(FAILED(hr))
		return hr;

	ULONG nWritten;
	hr = pstm->Write(m_pBuffer, nRead, &nWritten);
	if(FAILED(hr))
		return hr;

	if(pcbRead)
		pcbRead->QuadPart = nRead;
	if(pcbWritten)
		pcbWritten->QuadPart = nWritten;
	return S_OK;
}

STDMETHODIMP CArchiveTreeStreamDisk::Commit(DWORD grfCommitFlags)
{
	return E_NOTIMPL;
}

STDMETHODIMP CArchiveTreeStreamDisk::Revert()
{
	return E_NOTIMPL;
}

STDMETHODIMP CArchiveTreeStreamDisk::LockRegion(ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType)
{
	return E_NOTIMPL;
}

STDMETHODIMP CArchiveTreeStreamDisk::UnlockRegion(ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType)
{
	return E_NOTIMPL;
}

STDMETHODIMP CArchiveTreeStreamDisk::Stat(STATSTG* pstatstg, DWORD grfStatFlag)
{
	return E_NOTIMPL;
}

STDMETHODIMP CArchiveTreeStreamDisk::Clone(IStream** ppstm)
{
	return E_NOTIMPL;
}
