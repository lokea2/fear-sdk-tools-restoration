//------------------------------------------------------------------
// ArchiveTreeStreamPacked.cpp
//
// Reads a file of the archive
//------------------------------------------------------------------
#include "stdafx.h"
#include <atlsafe.h>
#include "ArchiveTree.h"
#include "ArchiveTreeStreamPacked.h"

CArchiveTreeStreamPacked::CArchiveTreeStreamPacked(CArchiveTree* pArchive, CArchiveTreeFile* pFile, const wchar_t* wszName, const wchar_t* wszArchivePath, const TSinkList& Sinks) :
	m_pArchive(pArchive),
	m_pFile(pFile),
	m_sName(wszName),
	m_pBuffers(NULL),
	m_pInBuffer(NULL),
	m_pCopyBuffer(NULL),
	m_nPosition(0),
	m_nPositionHigh(0),
	m_bEnd(false),
	m_nLeft(0)
{
	if(wszArchivePath)
	{
		m_hFile = CreateFileW(wszArchivePath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
		if(m_hFile == INVALID_HANDLE_VALUE)
			m_hFile = NULL;
	}
	if(!m_hFile)
		return;

	for(uint32 nSink = 0; nSink < Sinks.size(); ++nSink)
		m_Sinks.push_back(Sinks[nSink]);

	m_nPosition = (LONG)m_pFile->m_nOffset;
	m_nPositionHigh = (LONG)(m_pFile->m_nOffset >> 32);
	m_nPosition = SetFilePointer(m_hFile, m_nPosition, &m_nPositionHigh, FILE_BEGIN);
	if(m_nPosition == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR)
	{
	}

	if(m_pFile->m_nPackedCompression)
	{
		m_pBuffers = new uint8[BUFFER_SIZE * 2];
		m_pInBuffer = m_pBuffers;
		m_pCopyBuffer = m_pBuffers + BUFFER_SIZE;
		memset(&m_Stream, 0, sizeof(m_Stream));
		inflateInit(&m_Stream);
	}
	m_nLeft = m_pFile->GetCompressedSize();
	m_bEnd = false;
}

CArchiveTreeStreamPacked::~CArchiveTreeStreamPacked()
{
	if(m_pBuffers)
		delete[] m_pBuffers;
	if(m_pFile->m_nPackedCompression)
		inflateEnd(&m_Stream);
	if(m_hFile)
		CloseHandle(m_hFile);
}

STDMETHODIMP CArchiveTreeStreamPacked::QueryInterface(REFIID riid, void** ppvObject)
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

STDMETHODIMP CArchiveTreeStreamPacked::Read(void* pv, ULONG cb, ULONG* pcbRead)
{
	if(!m_hFile)
		return E_FAIL;
	if(m_pArchive && m_pArchive->IsCancelled())
	{
		if(pcbRead)
			*pcbRead = 0;
		return E_FAIL;
	}

	std::wstring sStatus(L"Extracting: ");
	sStatus += m_sName;
	SetStatus(CComBSTR(sStatus.c_str()));

	if(!pv)
		return E_POINTER;
	if(!cb)
		return E_INVALIDARG;

	DWORD dwRead;
	int nCompression = m_pFile->m_nPackedCompression;
	if(!nCompression)
	{
		if(!m_nLeft)
		{
			if(pcbRead)
				*pcbRead = 0;
			return S_OK;
		}

		SetOperation(L"Copying...");
		uint64 nSize = min(cb, m_nLeft);
		ReadFile(m_hFile, pv, (uint32)nSize, &dwRead, NULL);
		if((int64)(m_nLeft - dwRead) < 0)
			m_nLeft = 0;
		else
			m_nLeft -= dwRead;
		if(pcbRead)
			*pcbRead = dwRead;
		if(m_pFile->GetCompressedSize())
			SetPositionOperation((int)(100 * (m_pFile->GetCompressedSize() - m_nLeft) / m_pFile->GetCompressedSize()));
		else
			SetPositionOperation(100);
	}
	else
	{
		SetOperation(L"Decompressing...");
		if(m_bEnd)
		{
			if(pcbRead)
				*pcbRead = 0;
			return S_OK;
		}

		m_Stream.next_out = (Bytef*)pv;
		m_Stream.avail_out = cb;
		int nResult;
		do
		{
			if(m_Stream.avail_out)
			{
				if(!m_Stream.avail_in)
				{
					if(ReadFile(m_hFile, m_pInBuffer, (m_nLeft > BUFFER_SIZE) ? BUFFER_SIZE : (uint32)m_nLeft, &dwRead, NULL))
					{
						m_Stream.next_in = m_pInBuffer;
						m_Stream.avail_in = dwRead;
						if((int64)(m_nLeft - dwRead) < 0)
							m_nLeft = 0;
						else
							m_nLeft -= dwRead;
						if(m_pFile->GetCompressedSize())
							SetPositionOperation((int)(100 * (m_pFile->GetCompressedSize() - m_nLeft) / m_pFile->GetCompressedSize()));
						else
							SetPositionOperation(100);
					}
				}

				int nFlush;
				if(!m_nLeft)
					nFlush = Z_FINISH;
				else
					nFlush = Z_NO_FLUSH;
				nResult = inflate(&m_Stream, nFlush);
				if(nResult != Z_BUF_ERROR && nResult != Z_OK)
				{
					if(nResult == Z_STREAM_END)
						m_bEnd = true;
					else
						LTERROR("Decompression Failed!");
				}
			}
			else
			{
				if(pcbRead)
					*pcbRead = cb;
				break;
			}
		}
		while(nResult == Z_BUF_ERROR || nResult == Z_OK);

		if(m_bEnd)
		{
			if(pcbRead)
				*pcbRead = cb - m_Stream.avail_out;
		}
	}

	m_nPosition = 0;
	m_nPositionHigh = 0;
	m_nPosition = SetFilePointer(m_hFile, 0, &m_nPositionHigh, FILE_CURRENT);
	return S_OK;
}

STDMETHODIMP CArchiveTreeStreamPacked::Write(const void* pv, ULONG cb, ULONG* pcbWritten)
{
	return E_NOTIMPL;
}

// only back to the start, or asking for the position
STDMETHODIMP CArchiveTreeStreamPacked::Seek(LARGE_INTEGER dlibMove, DWORD dwOrigin, ULARGE_INTEGER* plibNewPosition)
{
	if(!m_hFile)
		return E_FAIL;
	if(m_pArchive && m_pArchive->IsCancelled())
		return E_FAIL;

	switch(dwOrigin)
	{
	case STREAM_SEEK_SET:
		if(dlibMove.QuadPart == 0)
		{
			m_nPosition = (LONG)m_pFile->m_nOffset;
			m_nPositionHigh = (LONG)(m_pFile->m_nOffset >> 32);
			m_nPosition = SetFilePointer(m_hFile, m_nPosition, &m_nPositionHigh, FILE_BEGIN);
			if(m_nPosition == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR)
			{
			}
			if(m_pFile->m_nPackedCompression)
			{
				m_Stream.avail_in = 0;
				m_Stream.avail_out = 0;
				m_Stream.next_in = NULL;
				m_Stream.next_out = NULL;
			}
			m_nLeft = m_pFile->GetCompressedSize();
			return S_OK;
		}
		break;
	case STREAM_SEEK_CUR:
		if(dlibMove.QuadPart == 0)
		{
			if(plibNewPosition)
				plibNewPosition->QuadPart = ((int64)m_nPositionHigh << 32) | (int64)m_nPosition;
			return S_OK;
		}
		break;
	}
	return E_NOTIMPL;
}

STDMETHODIMP CArchiveTreeStreamPacked::SetSize(ULARGE_INTEGER libNewSize)
{
	return E_NOTIMPL;
}

// copies at most one buffer
STDMETHODIMP CArchiveTreeStreamPacked::CopyTo(IStream* pstm, ULARGE_INTEGER cb, ULARGE_INTEGER* pcbRead, ULARGE_INTEGER* pcbWritten)
{
	if(m_pArchive && m_pArchive->IsCancelled())
		return E_FAIL;

	uint64 nSize = min(BUFFER_SIZE, cb.QuadPart);

	ULONG nRead;
	HRESULT hr = Read(m_pCopyBuffer, (ULONG)nSize, &nRead);
	if(FAILED(hr))
		return hr;

	ULONG nWritten;
	hr = pstm->Write(m_pCopyBuffer, nRead, &nWritten);
	if(FAILED(hr))
		return hr;

	if(pcbRead)
		pcbRead->QuadPart = nRead;
	if(pcbWritten)
		pcbWritten->QuadPart = nWritten;
	return S_OK;
}

STDMETHODIMP CArchiveTreeStreamPacked::Commit(DWORD grfCommitFlags)
{
	return E_NOTIMPL;
}

STDMETHODIMP CArchiveTreeStreamPacked::Revert()
{
	return E_NOTIMPL;
}

STDMETHODIMP CArchiveTreeStreamPacked::LockRegion(ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType)
{
	return E_NOTIMPL;
}

STDMETHODIMP CArchiveTreeStreamPacked::UnlockRegion(ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType)
{
	return E_NOTIMPL;
}

STDMETHODIMP CArchiveTreeStreamPacked::Stat(STATSTG* pstatstg, DWORD grfStatFlag)
{
	return E_NOTIMPL;
}

STDMETHODIMP CArchiveTreeStreamPacked::Clone(IStream** ppstm)
{
	return E_NOTIMPL;
}
