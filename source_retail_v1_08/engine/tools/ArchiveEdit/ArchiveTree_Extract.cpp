//------------------------------------------------------------------
// ArchiveTree_Extract.cpp
//
// Takes files out of the archive
//------------------------------------------------------------------
#include "stdafx.h"
#include <atlsafe.h>
#include "ArchiveTree.h"
#include "ArchiveTreeStreamDisk.h"
#include "ArchiveTreeStreamPacked.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"
#include "zlib.h"

HRESULT CArchiveTree::ExtractFileToMemory(const wchar_t* pszFile, char* pBuffer, DWORD nSize, int* pnRead)
{
	SetRangeOperation(0, 100);
	SetPositionOperation(0);

	std::wstring sStatus(L"Extracting: ");
	sStatus += pszFile;
	SetStatus(CComBSTR(sStatus.c_str()));

	if(!pBuffer)
		return E_POINTER;

	CArchiveTreeFile* pFile = NULL;
	HRESULT hr = FindFile(MPW2A(pszFile), &pFile);
	if(FAILED(hr))
		return hr;
	if(!pFile)
		return E_INVALIDARG;

	switch(pFile->m_eType)
	{
	case CArchiveTreeFile::TYPE_DISK:
		return ExtractFileToMemory_Disk(pFile, pBuffer, nSize, pnRead);
	case CArchiveTreeFile::TYPE_PACKED:
		return ExtractFileToMemory_Packed(pFile, pBuffer, nSize, pnRead);
	}
	return E_NOTIMPL;
}

HRESULT CArchiveTree::ExtractFileToMemory_Packed(CArchiveTreeFile* pFile, char* pBuffer, DWORD nSize, int* pnRead)
{
	if(!pFile || !pBuffer)
		return E_POINTER;

	uint64 nFileSize = pFile->m_nSize;
	if(nFileSize > nSize)
	{
		if(pnRead)
			*pnRead = (int)nFileSize;
		return E_OUTOFMEMORY;
	}
	if(!m_hFile)
		return E_FAIL;

	uint64 nOffset = pFile->m_nOffset;
	LONG nHigh = (LONG)(nOffset >> 32);
	if(SetFilePointer(m_hFile, (LONG)nOffset, &nHigh, FILE_BEGIN) == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR)
		return E_FAIL;

	uint32 nWritten = 0;
	char* pOut = pBuffer;
	if(!pFile->m_nPackedCompression)
	{
		SetOperation(L"Copying...");
		DWORD dwRead;
		do
		{
			if(m_bCancel)
				return E_FAIL;

			if(ReadFile(m_hFile, m_pBuffer, m_nBufferSize, &dwRead, NULL))
			{
				memcpy(pOut, m_pBuffer, dwRead);
				pOut += dwRead;
				nWritten += dwRead;
				// this one counts down
				if(pFile->GetCompressedSize())
					SetPositionOperation((int)(100 * (pFile->GetCompressedSize() - nWritten) / pFile->GetCompressedSize()));
				else
					SetPositionOperation(100);
			}
		}
		while(dwRead == m_nBufferSize);
	}
	else
	{
		SetOperation(L"Decompressing...");

		z_stream Stream = { 0 };
		if(inflateInit(&Stream) != Z_OK)
			return E_FAIL;

		uint64 nLeft = pFile->GetCompressedSize();
		Stream.next_out = m_pOutBuffer;
		Stream.avail_out = m_nOutBufferSize;

		int nResult;
		DWORD dwRead;
		do
		{
			if(m_bCancel)
			{
				inflateEnd(&Stream);
				return E_FAIL;
			}

			if(!Stream.avail_out)
			{
				memcpy(pOut, m_pOutBuffer, m_nOutBufferSize);
				Stream.next_out = m_pOutBuffer;
				Stream.avail_out = m_nOutBufferSize;
				pOut += m_nOutBufferSize;
				nWritten += m_nOutBufferSize;
			}

			if(!Stream.avail_in)
			{
				ReadFile(m_hFile, m_pBuffer, (nLeft > m_nBufferSize) ? m_nBufferSize : (uint32)nLeft, &dwRead, NULL);
				Stream.next_in = m_pBuffer;
				Stream.avail_in = dwRead;
				nLeft -= dwRead;
				if(pFile->GetCompressedSize())
					SetPositionOperation((int)(100 * (pFile->GetCompressedSize() - nLeft) / pFile->GetCompressedSize()));
				else
					SetPositionOperation(100);
			}

			nResult = inflate(&Stream, !nLeft ? Z_FINISH : Z_NO_FLUSH);
		}
		while(nResult == Z_BUF_ERROR || nResult == Z_OK);

		memcpy(pOut, m_pOutBuffer, m_nOutBufferSize - Stream.avail_out);
		nWritten += m_nOutBufferSize - Stream.avail_out;
		inflateEnd(&Stream);
	}

	if(pnRead)
		*pnRead = nWritten;
	return S_OK;
}

HRESULT CArchiveTree::ExtractFileToMemory_Disk(CArchiveTreeFile* pFile, char* pBuffer, DWORD nSize, int* pnRead)
{
	SetOperation(L"Copying...");

	if(!pFile || !pBuffer)
		return E_POINTER;

	HANDLE hFile = CreateFileW(pFile->m_sSourceFile.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if(hFile == INVALID_HANDLE_VALUE)
		return E_FAIL;

	DWORD dwHigh = 0;
	DWORD dwLow = GetFileSize(hFile, &dwHigh);
	uint64 nFileSize = ((uint64)dwHigh << 32) | dwLow;
	if(dwHigh)
		return E_FAIL;
	if(dwLow > nSize)
	{
		if(pnRead)
			*pnRead = dwLow;
		return E_OUTOFMEMORY;
	}

	uint32 nWritten = 0;
	char* pOut = pBuffer;
	DWORD dwRead;
	do
	{
		if(m_bCancel)
		{
			CloseHandle(hFile);
			return E_FAIL;
		}

		if(ReadFile(hFile, pOut, BUFFER_SIZE, &dwRead, NULL))
		{
			pOut += dwRead;
			nWritten += dwRead;
			if(nFileSize)
				SetPositionOperation((int)(100 * (nFileSize - nWritten) / nFileSize));
			else
				SetPositionOperation(100);
		}
	}
	while(dwRead >= BUFFER_SIZE);

	if(pnRead)
		*pnRead = nWritten;
	CloseHandle(hFile);
	return S_OK;
}

HRESULT CArchiveTree::ExtractFileToDisk(const wchar_t* pszFile, const wchar_t* pszDestination)
{
	SetRangeOperation(0, 100);
	SetPositionOperation(0);

	std::wstring sStatus(L"Extracting: ");
	sStatus += pszFile;
	SetStatus(CComBSTR(sStatus.c_str()));

	CArchiveTreeFile* pFile = NULL;
	HRESULT hr = FindFile(MPW2A(pszFile), &pFile);
	if(FAILED(hr))
		return hr;
	if(!pFile)
		return E_INVALIDARG;

	HANDLE hFile = CreateFileW(pszDestination, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if(hFile == INVALID_HANDLE_VALUE)
		return E_FAIL;

	hr = E_NOTIMPL;
	switch(pFile->m_eType)
	{
	case CArchiveTreeFile::TYPE_DISK:
		hr = ExtractFileToDisk_Disk(pFile, hFile);
		break;
	case CArchiveTreeFile::TYPE_PACKED:
		hr = ExtractFileToDisk_Packed(pFile, hFile);
		break;
	}

	CloseHandle(hFile);
	if(FAILED(hr))
		::DeleteFileW(pszDestination);
	return hr;
}

HRESULT CArchiveTree::ExtractFileToDisk_Packed(CArchiveTreeFile* pFile, HANDLE hFile)
{
	if(!pFile)
		return E_POINTER;

	uint64 nOffset = pFile->m_nOffset;
	LONG nHigh = (LONG)(nOffset >> 32);
	if(SetFilePointer(m_hFile, (LONG)nOffset, &nHigh, FILE_BEGIN) == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR)
		return E_FAIL;

	DWORD dwRead;
	DWORD dwWritten;
	uint64 nLeft = pFile->GetCompressedSize();
	if(!pFile->m_nPackedCompression)
	{
		SetOperation(L"Copying...");
		do
		{
			if(m_bCancel)
				return E_FAIL;

			if(ReadFile(m_hFile, m_pBuffer, (nLeft > m_nBufferSize) ? m_nBufferSize : (uint32)nLeft, &dwRead, NULL))
			{
				if(!WriteFile(hFile, m_pBuffer, dwRead, &dwWritten, NULL))
					return E_OUTOFMEMORY;

				nLeft -= dwRead;
				if(pFile->GetCompressedSize())
					SetPositionOperation((int)(100 * (pFile->GetCompressedSize() - nLeft) / pFile->GetCompressedSize()));
				else
					SetPositionOperation(100);
			}
		}
		while(nLeft);
		return S_OK;
	}

	SetOperation(L"Decompressing...");

	z_stream Stream = { 0 };
	if(inflateInit(&Stream) != Z_OK)
		return E_FAIL;

	Stream.next_out = m_pOutBuffer;
	Stream.avail_out = m_nOutBufferSize;

	int nResult;
	do
	{
		if(m_bCancel)
		{
			inflateEnd(&Stream);
			return E_FAIL;
		}

		if(!Stream.avail_out)
		{
			WriteFile(hFile, m_pOutBuffer, m_nOutBufferSize, &dwWritten, NULL);
			Stream.next_out = m_pOutBuffer;
			Stream.avail_out = m_nOutBufferSize;
		}

		if(!Stream.avail_in)
		{
			if(ReadFile(m_hFile, m_pBuffer, (nLeft > m_nBufferSize) ? m_nBufferSize : (uint32)nLeft, &dwRead, NULL))
			{
				Stream.next_in = m_pBuffer;
				Stream.avail_in = dwRead;
				nLeft -= dwRead;
				if(pFile->GetCompressedSize())
					SetPositionOperation((int)(100 * (pFile->GetCompressedSize() - nLeft) / pFile->GetCompressedSize()));
				else
					SetPositionOperation(100);
			}
		}

		nResult = inflate(&Stream, !nLeft ? Z_FINISH : Z_NO_FLUSH);
	}
	while(nResult == Z_BUF_ERROR || nResult == Z_OK);

	WriteFile(hFile, m_pOutBuffer, m_nOutBufferSize - Stream.avail_out, &dwWritten, NULL);
	inflateEnd(&Stream);
	return S_OK;
}

HRESULT CArchiveTree::ExtractFileToDisk_Disk(CArchiveTreeFile* pFile, HANDLE hFile)
{
	SetOperation(L"Copying...");

	if(!pFile)
		return E_POINTER;

	HANDLE hSource = CreateFileW(pFile->m_sSourceFile.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if(hSource == INVALID_HANDLE_VALUE)
		return E_FAIL;

	DWORD dwHigh = 0;
	DWORD dwLow = GetFileSize(hSource, &dwHigh);
	uint64 nFileSize = ((uint64)dwHigh << 32) | dwLow;
	uint64 nLeft = nFileSize;

	DWORD dwRead;
	DWORD dwWritten;
	do
	{
		if(m_bCancel)
		{
			CloseHandle(hSource);
			return E_FAIL;
		}

		if(ReadFile(hSource, m_pOutBuffer, m_nOutBufferSize, &dwRead, NULL))
		{
			if(!WriteFile(hFile, m_pOutBuffer, dwRead, &dwWritten, NULL))
			{
				CloseHandle(hSource);
				return E_OUTOFMEMORY;
			}

			nLeft -= dwRead;
			if(nFileSize)
				SetPositionOperation((int)(100 * (nFileSize - nLeft) / nFileSize));
			else
				SetPositionOperation(100);
		}
	}
	while(dwRead == m_nOutBufferSize);

	CloseHandle(hSource);
	return S_OK;
}

HRESULT CArchiveTree::ExtractFileToStream(const wchar_t* pszFile, IStream** ppStream)
{
	if(!ppStream)
		return E_POINTER;

	CArchiveTreeFile* pFile = NULL;
	HRESULT hr = FindFile(MPW2A(pszFile), &pFile);
	if(FAILED(hr))
		return hr;
	if(!pFile)
		return E_INVALIDARG;

	IStream* pStream = NULL;
	switch(pFile->m_eType)
	{
	case CArchiveTreeFile::TYPE_DISK:
		pStream = new CArchiveTreeStreamDisk(this, pFile, pszFile, m_Sinks);
		break;
	case CArchiveTreeFile::TYPE_PACKED:
		pStream = new CArchiveTreeStreamPacked(this, pFile, pszFile, m_sFile.c_str(), m_Sinks);
		break;
	default:
		return E_FAIL;
	}
	if(!pStream)
		return E_OUTOFMEMORY;

	hr = pStream->QueryInterface(IID_IStream, (void**)&pStream);
	if(FAILED(hr))
		return hr;

	*ppStream = pStream;
	return S_OK;
}
