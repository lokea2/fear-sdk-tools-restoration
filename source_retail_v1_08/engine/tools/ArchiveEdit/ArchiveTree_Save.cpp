//------------------------------------------------------------------
// ArchiveTree_Save.cpp
//
// Writes the archive. Files that are already packed are copied from the old file
//------------------------------------------------------------------
#include "stdafx.h"
#include <atlsafe.h>
#include "ArchiveTree.h"
#include "crc32utils.h"
#include "ltstrutils.h"
#include "memblockallocator.h"
#include "sys/win/mpstrconv.h"
#include "zlib.h"

HRESULT CArchiveTree::Save(const wchar_t* pszFile)
{
	m_bCancel = false;

	std::wstring sFile(pszFile);
	bool bTempFile = false;
	CStringTable Strings;

	DWORD dwAttributes = GetFileAttributesW(sFile.c_str());
	if(dwAttributes != INVALID_FILE_ATTRIBUTES)
	{
		if(dwAttributes & FILE_ATTRIBUTE_DIRECTORY)
			return E_INVALIDARG;

		// nothing but the header changed
		if((m_nFlags & FLAG_SAVED) && !(m_nFlags & FLAG_CHANGED) && m_hFile)
			return Save_UpdateHeader(pszFile);

		sFile += L".tmp";
		bTempFile = true;
	}

	GUID Guid;
	if(m_bGuid)
	{
		Guid = m_Guid;
	}
	else
	{
		CoInitialize(NULL);
		CoCreateGuid(&Guid);
		CoUninitialize();
	}

	CArchiveTreeFolder* pCRCFolder = m_pRootFolder->FindFolder(g_pszCRCFolder);
	if(pCRCFolder)
	{
		CArchiveTreeFile* pOldFile = NULL;
		FindCRCFile(m_FileGuid, &pOldFile);
		if(pOldFile)
			pCRCFolder->RemoveFile(pOldFile);
	}

	HANDLE hFile = CreateFileW(sFile.c_str(), GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if(hFile == INVALID_HANDLE_VALUE)
	{
		std::wstring sMessage(L"Failed to create the following file.\n\n");
		sMessage += sFile.c_str();
		ShowMessage(CComBSTR(sMessage.c_str()), L"File Create Error", MB_ICONERROR, NULL);
		return E_FAIL;
	}

	SetTitle(L"Save");
	SetStatus(L"Generating file header...");
	SetOperation(L"Computing file and folder count...");
	SetRangeStatus(0, 100);
	SetPositionStatus(0);
	SetRangeOperation(0, 100);
	SetPositionOperation(0);

	CArchiveTreeFile* pCRCFile = NULL;
	if(m_bSort)
	{
		HRESULT hr = AddCRCFile(Guid, &pCRCFile);
		if(FAILED(hr))
			return E_FAIL;
	}

	uint32 nFiles = 0;
	uint32 nFolders = 0;
	CountFiles(nFiles, nFolders, m_pRootFolder);
	SetPositionOperation(100);
	SetPositionStatus(1);

	SetOperation(L"Allocating header buffer...");
	SetPositionOperation(0);

	HRESULT hr;
	MPArchiveFile* pFiles = NULL;
	uint32 nBlockSize = nFolders * sizeof(MPArchiveFolder) + nFiles * sizeof(MPArchiveFile);
	uint8* pBlock = new uint8[nBlockSize];
	for(;;)
	{
		if(!pBlock)
		{
			hr = E_FAIL;
			break;
		}
		if(m_bCancel)
		{
			hr = E_FAIL;
			break;
		}

		CMemBlockAllocator Allocator(pBlock, nBlockSize);
		pFiles = (MPArchiveFile*)Allocator.Allocate(nFiles * sizeof(MPArchiveFile));
		MPArchiveFolder* pFolders = (MPArchiveFolder*)Allocator.Allocate(nFolders * sizeof(MPArchiveFolder));

		CArchiveTreeFolder::TFolderList Folders;
		Folders.resize(nFolders, NULL);

		uint32 nFileAdded = 0;
		uint32 nFolderAdded = 0;
		uint32 nPathSize = 0;
		SetPositionOperation(100);
		SetPositionStatus(2);

		SetOperation(L"Constructing sorted folder list...");
		SetPositionOperation(0);
		SetRangeOperation(0, nFiles + nFolders);
		hr = Save_CreateCoreHeader1(m_pRootFolder, pFiles, pFolders, nFileAdded, nFolderAdded, nPathSize, nFiles, nFolders, Strings, Folders);
		if(FAILED(hr))
			break;

		SetOperation(L"Connecting folders...");
		SetPositionOperation(0);
		SetRangeOperation(0, 100);
		SetPositionStatus(3);
		if(m_bCancel)
		{
			hr = E_FAIL;
			break;
		}

		uint32 nIndex = 0;
		hr = Save_ConnectFolders(m_pRootFolder, pFolders, nFolders, Strings, &nIndex);
		if(FAILED(hr))
			break;
		if(!IsFolderEmpty(m_pRootFolder))
			pFolders[nIndex].m_nNextFolder = (uint32)-1;
		SetPositionOperation(100);
		SetPositionStatus(4);

		SetPositionOperation(0);
		SetStatus(L"Saving file header...");
		SetOperation(L"");
		if(m_bCancel)
		{
			hr = E_FAIL;
			break;
		}
		hr = Save_FileHeader(hFile, Guid, Strings.GetSize(), nFiles, nFolders);
		if(FAILED(hr))
			break;
		SetPositionStatus(5);

		SetStatus(L"Saving string table...");
		SetOperation(L"");
		uint32 nStringTableSize;
		const char* pStringTable;
		Strings.GetData(nStringTableSize, pStringTable);
		DWORD dwWritten = 0;
		if(!WriteFile(hFile, pStringTable, nStringTableSize, &dwWritten, NULL))
		{
			hr = E_OUTOFMEMORY;
			break;
		}
		if(dwWritten != nStringTableSize)
		{
			hr = E_OUTOFMEMORY;
			break;
		}

		// the header is written again at the end
		LONG nHeaderHigh = 0;
		LONG nHeaderLow = SetFilePointer(hFile, 0, &nHeaderHigh, FILE_CURRENT);
		SetPositionStatus(6);

		SetStatus(L"Saving core header...");
		SetOperation(L"");
		if(m_bCancel)
		{
			hr = E_FAIL;
			break;
		}
		if(!WriteFile(hFile, pBlock, nBlockSize, &dwWritten, NULL))
		{
			hr = E_OUTOFMEMORY;
			break;
		}
		if(dwWritten != nBlockSize)
		{
			hr = E_OUTOFMEMORY;
			break;
		}

		uint64 nOffset = ((int64)nHeaderHigh << 32) | (int64)nHeaderLow;
		nOffset += nBlockSize;
		uint32 nFile = 0;
		if(m_bCancel)
		{
			hr = E_FAIL;
			break;
		}
		SetPositionStatus(7);

		SetStatus(L"Saving files...");
		SetOperation(L"");
		SetPositionOperation(0);
		SetRangeOperation(0, 100);
		m_nTotalFiles = nFiles;
		m_nProgressRange = 91;
		m_nProgressStart = 7;
		for(uint32 nFolder = 0; nFolder < nFolders; ++nFolder)
		{
			hr = Save_BinaryData(hFile, nOffset, Folders[nFolder], (MPArchiveFile*)pBlock, nFile, false);
			if(FAILED(hr))
				break;
		}
		if(FAILED(hr))
			break;

		if(m_bCancel)
		{
			hr = E_FAIL;
			break;
		}
		if(m_bSort)
		{
			hr = CreateCRCFile(Guid, nFiles, nPathSize);
			if(FAILED(hr))
				break;
			hr = Save_CRCFile(hFile, Guid, nFiles, Strings, pCRCFile, (MPArchiveFile*)pBlock, nOffset);
			if(FAILED(hr))
				break;
		}

		SetStatus(L"Saving updated core header...");
		SetPositionStatus(98);
		SetOperation(L"");
		SetPositionOperation(0);
		SetRangeOperation(0, 100);
		SetFilePointer(hFile, nHeaderLow, &nHeaderHigh, FILE_BEGIN);
		if(!WriteFile(hFile, pBlock, nBlockSize, &dwWritten, NULL))
		{
			hr = E_OUTOFMEMORY;
			break;
		}
		if(dwWritten != nBlockSize)
		{
			hr = E_OUTOFMEMORY;
			break;
		}
		SetPositionStatus(100);

		m_Guid = Guid;
		m_FileGuid = Guid;
		break;
	}

	CloseHandle(hFile);

	if(m_bSort)
	{
		if(FAILED(hr))
			RemoveCRCFile(Guid);

		char szFile[MAX_PATH + 1];
		GetCRCFileName(m_Guid, szFile, LTARRAYSIZE(szFile));
		::DeleteFileW(MPA2W(szFile));
	}

	if(FAILED(hr))
	{
		::DeleteFileW(sFile.c_str());
	}
	else if(bTempFile)
	{
		if(m_hFile)
		{
			CloseHandle(m_hFile);
			m_hFile = NULL;
		}
		::DeleteFileW(pszFile);
		::MoveFileW(sFile.c_str(), pszFile);
	}

	if(SUCCEEDED(hr))
	{
		m_hFile = CreateFileW(pszFile, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
		if(m_hFile == INVALID_HANDLE_VALUE)
			return E_INVALIDARG;

		m_sFile = pszFile;
		DWORD dwHigh = 0;
		DWORD dwLow = GetFileSize(m_hFile, &dwHigh);
		m_nFileSize = ((uint64)dwHigh << 32) | dwLow;

		SetRangeOperation(0, 100);
		SetOperation(L"Updating internal data...");
		uint32 nFile = 0;
		Save_UpdateFiles(m_pRootFolder, pFiles, nFile);
		m_nFlags = FLAG_SAVED;
	}

	delete[] pBlock;
	return hr;
}

// writes only the header of a file that is already there
HRESULT CArchiveTree::Save_UpdateHeader(const wchar_t* pszFile)
{
	SetTitle(L"Save");
	SetStatus(L"Generating file header...");
	SetOperation(L"Reading file header...");
	SetRangeStatus(0, 100);
	SetPositionStatus(0);
	SetRangeOperation(0, 100);
	SetPositionOperation(0);

	HANDLE hFile = CreateFileW(pszFile, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
	if(hFile == INVALID_HANDLE_VALUE)
		return E_FAIL;

	SetFilePointer(hFile, 0, NULL, FILE_BEGIN);

	MPArchiveHeader Header;
	DWORD dwRead;
	if(!ReadFile(hFile, &Header, sizeof(Header), &dwRead, NULL))
	{
		CloseHandle(hFile);
		return E_FAIL;
	}
	SetPositionOperation(100);
	SetPositionStatus(10);
	if(dwRead != sizeof(Header) || Header.m_nMagic != ARCHIVE_MAGIC || Header.m_nVersion != ARCHIVE_VERSION)
	{
		CloseHandle(hFile);
		return E_FAIL;
	}
	SetPositionStatus(33);
	SetPositionOperation(0);

	SetOperation(L"Updating file header...");
	SetFilePointer(hFile, 0, NULL, FILE_BEGIN);
	Header.m_bDownload = m_bDownload;
	Header.m_bRetail = m_bRetail;
	Header.m_bCRC = m_bCRC;
	Header.m_Guid = m_FileGuid;
	SetPositionStatus(66);
	SetPositionOperation(50);

	DWORD dwWritten = 0;
	if(!WriteFile(hFile, &Header, sizeof(Header), &dwWritten, NULL))
	{
		CloseHandle(hFile);
		return E_OUTOFMEMORY;
	}
	SetPositionStatus(100);
	SetPositionOperation(100);
	if(dwWritten != sizeof(Header))
	{
		CloseHandle(hFile);
		return E_OUTOFMEMORY;
	}

	CloseHandle(hFile);
	return S_OK;
}

HRESULT CArchiveTree::Save_FileHeader(HANDLE hFile, const GUID& Guid, uint32 nStringTableSize, uint32 nFiles, uint32 nFolders)
{
	MPArchiveHeader Header;
	Header.m_nMagic = ARCHIVE_MAGIC;
	Header.m_nVersion = ARCHIVE_VERSION;
	Header.m_nStringTableSize = nStringTableSize;
	Header.m_nFolders = nFolders;
	Header.m_nFiles = nFiles;
	Header.m_bDownload = m_bDownload;
	Header.m_bRetail = m_bRetail;
	Header.m_bCRC = m_bCRC;
	Header.m_Guid = Guid;

	DWORD dwWritten = 0;
	if(!WriteFile(hFile, &Header, sizeof(Header), &dwWritten, NULL))
		return E_OUTOFMEMORY;
	if(dwWritten != sizeof(Header))
		return E_OUTOFMEMORY;
	return S_OK;
}

// the place of the folder in the sorted list, or the place to insert it
uint32 CArchiveTree::GetIndexForFolder(MPArchiveFolder* pFolderArray, uint32 nFolders, uint32 nFolderTotal, CStringTable& Strings, const char* szFolder, bool* pbFound)
{
	if(pbFound)
		*pbFound = false;
	if(!szFolder || !pFolderArray)
		return 0;
	if(!nFolders)
		return 0;

	uint32 nLow = 0;
	uint32 nHigh = nFolders;
	uint32 nIndex = nHigh / 2;
	while(1)
	{
		const char* pszName = Strings.GetString(pFolderArray[nIndex].m_nName);
		if(pszName)
		{
			int nCompare = LTStrICmp(szFolder, pszName);
			if(nCompare == 0)
			{
				if(pbFound)
					*pbFound = true;
				return nIndex;
			}
			if(nCompare < 0)
				nHigh = nIndex;
			else
				nLow = nIndex;
		}
		else
		{
			nLow = nIndex;
		}

		uint32 nNext = nLow + (nHigh - nLow) / 2;
		if(nIndex == nNext)
			break;
		nIndex = nNext;
	}
	return nIndex + 1;
}

// the names of the folders, sorted, and of their files
HRESULT CArchiveTree::Save_CreateCoreHeader1(CArchiveTreeFolder* pFolder, MPArchiveFile* pFiles, MPArchiveFolder* pFolderArray, uint32& nFileAdded, uint32& nFolderAdded, uint32& nPathSize, uint32 nFileTotal, uint32 nFolderTotal, CStringTable& Strings, CArchiveTreeFolder::TFolderList& Folders)
{
	if(IsFolderEmpty(pFolder))
		return S_OK;

	std::string sPath;
	GetFolderInternalPath(pFolder, sPath);
	sPath.erase(0, 1);

	uint32 nIndex = GetIndexForFolder(pFolderArray, nFolderAdded, nFolderTotal, Strings, sPath.c_str(), NULL);
	memmove(&pFolderArray[nIndex + 1], &pFolderArray[nIndex], (nFolderAdded - nIndex) * sizeof(MPArchiveFolder));
	memmove(&Folders[nIndex + 1], &Folders[nIndex], (nFolderAdded - nIndex) * sizeof(CArchiveTreeFolder*));
	Folders[nIndex] = pFolder;
	pFolderArray[nIndex].m_nName = Strings.AddString(sPath.c_str());
	pFolderArray[nIndex].m_nFiles = pFolder->m_Files.size();
	++nFolderAdded;
	SetPositionOperation(nFileAdded * 2);

	uint32 nLast = nFolderAdded - 1;
	uint32 nFiles = pFolder->m_Files.size();
	uint32 nFirstFile = nFileAdded;
	if(nIndex < nLast && nFiles > 0)
	{
		uint32 nMoveFile = nFirstFile;
		for(uint32 nFolder = nLast; nFolder > nIndex; --nFolder)
			nMoveFile -= pFolderArray[nFolder].m_nFiles;
		memmove(&pFiles[nMoveFile + nFiles], &pFiles[nMoveFile], (nFirstFile - nMoveFile) * sizeof(MPArchiveFile));
		nFirstFile = nMoveFile;
	}

	for(uint32 nFile = 0; nFile < pFolder->m_Files.size(); ++nFile)
	{
		CArchiveTreeFile* pFile = pFolder->m_Files[nFile];
		pFiles[nFirstFile].m_nCompression = pFile->m_nCompression;
		pFiles[nFirstFile].m_nName = Strings.AddString(pFile->GetName());
		++nFirstFile;
		++nFileAdded;
		nPathSize += pFile->m_sPath.length();
		SetPositionOperation(nFileAdded * 2);
	}

	for(uint32 nFolder = 0; nFolder < pFolder->m_Folders.size(); ++nFolder)
		Save_CreateCoreHeader1(pFolder->m_Folders[nFolder], pFiles, pFolderArray, nFileAdded, nFolderAdded, nPathSize, nFileTotal, nFolderTotal, Strings, Folders);
	return S_OK;
}

HRESULT CArchiveTree::Save_ConnectFolders(CArchiveTreeFolder* pFolder, MPArchiveFolder* pFolderArray, uint32 nFolders, CStringTable& Strings, uint32* pnIndex)
{
	if(IsFolderEmpty(pFolder))
		return S_OK;

	std::string sPath;
	GetFolderInternalPath(pFolder, sPath);
	sPath.erase(0, 1);
	uint32 nIndex = GetIndexForFolder(pFolderArray, nFolders, nFolders, Strings, sPath.c_str(), NULL);

	uint32 nLast = (uint32)-1;
	uint32 nChild = 0;
	for(uint32 nFolder = 0; nFolder < pFolder->m_Folders.size(); ++nFolder)
	{
		if(IsFolderEmpty(pFolder->m_Folders[nFolder]))
			continue;

		Save_ConnectFolders(pFolder->m_Folders[nFolder], pFolderArray, nFolders, Strings, &nChild);
		if(nLast == (uint32)-1)
			pFolderArray[nIndex].m_nFirstFolder = nChild;
		else
			pFolderArray[nLast].m_nNextFolder = nChild;
		nLast = nChild;
	}

	if(nLast != (uint32)-1)
		pFolderArray[nLast].m_nNextFolder = (uint32)-1;
	else
		pFolderArray[nIndex].m_nFirstFolder = (uint32)-1;

	if(pnIndex)
		*pnIndex = nIndex;
	return S_OK;
}

HRESULT CArchiveTree::Save_BinaryData(HANDLE hFile, uint64& nOffset, CArchiveTreeFolder* pFolder, MPArchiveFile* pFiles, uint32& nFile, bool bRecursive)
{
	if(bRecursive && IsFolderEmpty(pFolder))
		return S_OK;

	for(uint32 nFolderFile = 0; nFolderFile < pFolder->m_Files.size(); ++nFolderFile)
	{
		if(m_bCancel)
			return E_FAIL;

		// the file with the checksums is written last
		if(pFolder->m_Files[nFolderFile]->m_eType == CArchiveTreeFile::TYPE_CRC)
		{
			++nFile;
			continue;
		}

		SetPositionOperation(0);
		pFiles[nFile].m_nOffset = nOffset;
		pFiles[nFile].m_nSize = pFolder->m_Files[nFolderFile]->m_nSize;

		HRESULT hr;
		switch(pFolder->m_Files[nFolderFile]->m_eType)
		{
		case CArchiveTreeFile::TYPE_DISK:
			hr = Save_BinaryData_Disk(hFile, pFolder->m_Files[nFolderFile], &pFiles[nFile]);
			break;
		case CArchiveTreeFile::TYPE_PACKED:
			hr = Save_BinaryData_Packed(hFile, pFolder->m_Files[nFolderFile], &pFiles[nFile]);
			break;
		default:
			LTERROR("Invalid file type!");
			return E_INVALIDARG;
		}
		if(FAILED(hr))
			return hr;

		nOffset += pFiles[nFile].m_nCompressedSize;
		++nFile;
		SetPositionOperation(100);
		SetPositionStatus(m_nProgressStart + nFile * m_nProgressRange / m_nTotalFiles);
	}

	if(bRecursive)
	{
		for(uint32 nFolder = 0; nFolder < pFolder->m_Folders.size(); ++nFolder)
		{
			HRESULT hr = Save_BinaryData(hFile, nOffset, pFolder->m_Folders[nFolder], pFiles, nFile, true);
			if(FAILED(hr))
				return hr;
		}
	}
	return S_OK;
}

HRESULT CArchiveTree::Save_BinaryData_Disk(HANDLE hFile, CArchiveTreeFile* pFile, MPArchiveFile* pEntry)
{
	HANDLE hSource = CreateFileW(pFile->m_sSourceFile.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if(hSource == INVALID_HANDLE_VALUE)
	{
		std::wstring sMessage(L"Failed to open the following file for read.  The file may have been deleted or is locked.\n\n");
		sMessage += pFile->m_sSourceFile.c_str();
		ShowMessage(CComBSTR(sMessage.c_str()), L"File Open Failed", MB_ICONERROR, NULL);
		return E_INVALIDARG;
	}

	DWORD dwHigh = 0;
	DWORD dwLow = GetFileSize(hSource, &dwHigh);
	pEntry->m_nSize = ((uint64)dwHigh << 32) | dwLow;
	pFile->SetSize(pEntry->m_nSize);

	std::wstring sName;
	GetFileInternalPath(pFile, sName);
	std::wstring sStatus;
	if(!pFile->m_nCompression)
		SetOperation(L"Copying...");
	else
		SetOperation(L"Compressing...");
	SetStatus(CComBSTR((std::wstring(L"Packing: ") + sName).c_str()));
	SetRangeOperation(0, 100);

	DWORD dwRead;
	DWORD dwWritten;
	pEntry->m_nCompressedSize = 0;
	if(!pFile->m_nCompression)
	{
		do
		{
			if(m_bCancel)
			{
				CloseHandle(hSource);
				return E_FAIL;
			}

			ReadFile(hSource, m_pBuffer, m_nBufferSize, &dwRead, NULL);
			WriteFile(hFile, m_pBuffer, dwRead, &dwWritten, NULL);
			pEntry->m_nCompressedSize += dwWritten;
			if(pEntry->m_nSize)
				SetPositionOperation((int)(100 * pEntry->m_nCompressedSize / pEntry->m_nSize));
			else
				SetPositionOperation(100);
		}
		while(dwRead == m_nBufferSize);
	}
	else
	{
		z_stream Stream = { 0 };
		if(deflateInit(&Stream, pFile->m_nCompression) != Z_OK)
		{
			CloseHandle(hSource);
			return E_FAIL;
		}
		Stream.next_out = m_pOutBuffer;
		Stream.avail_out = m_nOutBufferSize;

		uint64 nRead = 0;
		bool bDone = false;
		while(!bDone)
		{
			if(m_bCancel)
			{
				CloseHandle(hSource);
				return E_FAIL;
			}

			if(!Stream.avail_out)
			{
				WriteFile(hFile, m_pOutBuffer, m_nOutBufferSize, &dwWritten, NULL);
				Stream.next_out = m_pOutBuffer;
				Stream.avail_out = m_nOutBufferSize;
				pEntry->m_nCompressedSize += m_nOutBufferSize;
			}

			if(!Stream.avail_in)
			{
				if(ReadFile(hSource, m_pBuffer, m_nBufferSize, &dwRead, NULL))
				{
					Stream.next_in = m_pBuffer;
					Stream.avail_in = dwRead;
					nRead += dwRead;
					if(pEntry->m_nSize)
						SetPositionOperation((int)(100 * nRead / pEntry->m_nSize));
					else
						SetPositionOperation(100);
				}
			}

			switch(deflate(&Stream, (nRead == pEntry->m_nSize) ? Z_FINISH : Z_NO_FLUSH))
			{
			case Z_OK:
				break;
			case Z_STREAM_END:
				bDone = true;
				break;
			default:
				LTERROR("Compression Failed!");
				deflateEnd(&Stream);
				CloseHandle(hSource);
				return E_FAIL;
			}
		}

		WriteFile(hFile, m_pOutBuffer, m_nOutBufferSize - Stream.avail_out, &dwWritten, NULL);
		pEntry->m_nCompressedSize += m_nOutBufferSize - Stream.avail_out;
		deflateEnd(&Stream);
	}

	if(m_bCRC)
	{
		uint32 nCRC = CRC32Utils::CalcFileCRC(MPW2A(pFile->m_sSourceFile.c_str()));
		pFile->m_nCRC = nCRC;
	}
	else
		pFile->m_nCRC = 0;

	CloseHandle(hSource);
	return S_OK;
}

HRESULT CArchiveTree::Save_BinaryData_Packed(HANDLE hFile, CArchiveTreeFile* pFile, MPArchiveFile* pEntry)
{
	if(!m_hFile || m_hFile == INVALID_HANDLE_VALUE)
		return E_FAIL;

	if(pFile->GetOffset() + pFile->GetCompressedSize() > m_nFileSize)
	{
		LTERROR("File out of contents of file");
		return S_OK;
	}

	LONG nHigh = (LONG)(pFile->GetOffset() >> 32);
	SetFilePointer(m_hFile, (LONG)pFile->GetOffset(), &nHigh, FILE_BEGIN);

	std::wstring sName;
	GetFileInternalPath(pFile, sName);
	std::wstring sStatus;
	SetStatus(CComBSTR((std::wstring(L"Packing: ") + sName).c_str()));
	SetRangeOperation(0, 100);

	pEntry->m_nCompressedSize = 0;
	DWORD dwRead;
	DWORD dwWritten;
	if(pFile->m_nCompression == pFile->m_nPackedCompression)
	{
		SetOperation(L"Copying...");
		uint64 nLeft = pFile->m_nCompressedSize;
		while(nLeft)
		{
			if(m_bCancel)
				return E_FAIL;

			ReadFile(m_hFile, m_pBuffer, (nLeft > m_nBufferSize) ? m_nBufferSize : (uint32)nLeft, &dwRead, NULL);
			nLeft -= dwRead;
			WriteFile(hFile, m_pBuffer, dwRead, &dwWritten, NULL);
			pEntry->m_nCompressedSize += dwRead;
			if(pFile->GetCompressedSize())
				SetPositionOperation((int)(100 * (pFile->GetCompressedSize() - nLeft) / pFile->GetCompressedSize()));
			else
				SetPositionOperation(100);
		}
	}
	else if(!pFile->m_nCompression)
	{
		SetOperation(L"Decompressing...");
		z_stream Stream = { 0 };
		if(inflateInit(&Stream) != Z_OK)
			return E_FAIL;

		uint64 nLeft = pFile->m_nCompressedSize;
		Stream.next_out = m_pOutBuffer;
		Stream.avail_out = m_nOutBufferSize;

		int nResult;
		do
		{
			if(m_bCancel)
				return E_FAIL;

			if(!Stream.avail_out)
			{
				WriteFile(hFile, m_pOutBuffer, m_nOutBufferSize, &dwWritten, NULL);
				Stream.next_out = m_pOutBuffer;
				Stream.avail_out = m_nOutBufferSize;
				pEntry->m_nCompressedSize += m_nOutBufferSize;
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

		if(nResult != Z_STREAM_END)
			LTERROR("Decompression Failed!");

		WriteFile(hFile, m_pOutBuffer, m_nOutBufferSize - Stream.avail_out, &dwWritten, NULL);
		pEntry->m_nCompressedSize += m_nOutBufferSize - Stream.avail_out;
		inflateEnd(&Stream);
	}
	else if(!pFile->m_nPackedCompression)
	{
		SetOperation(L"Compressing...");
		z_stream Stream = { 0 };
		int nLevel = pFile->m_nCompression;
		if(deflateInit(&Stream, nLevel) != Z_OK)
			return E_FAIL;

		uint64 nLeft = pFile->m_nCompressedSize;
		Stream.next_out = m_pOutBuffer;
		Stream.avail_out = m_nOutBufferSize;

		bool bDone = false;
		while(!bDone)
		{
			if(m_bCancel)
				return E_FAIL;

			if(!Stream.avail_out)
			{
				WriteFile(hFile, m_pOutBuffer, m_nOutBufferSize, &dwWritten, NULL);
				Stream.next_out = m_pOutBuffer;
				Stream.avail_out = m_nOutBufferSize;
				pEntry->m_nCompressedSize += m_nOutBufferSize;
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

			switch(deflate(&Stream, !nLeft ? Z_FINISH : Z_NO_FLUSH))
			{
			case Z_OK:
				break;
			case Z_STREAM_END:
				bDone = true;
				break;
			default:
				LTERROR("Compression Failed!");
				deflateEnd(&Stream);
				return E_FAIL;
			}
		}

		WriteFile(hFile, m_pOutBuffer, m_nOutBufferSize - Stream.avail_out, &dwWritten, NULL);
		pEntry->m_nCompressedSize += m_nOutBufferSize - Stream.avail_out;
		deflateEnd(&Stream);
	}
	else
	{
		SetOperation(L"Recompressing...");
		z_stream InStream = { 0 };
		if(inflateInit(&InStream) != Z_OK)
			return E_FAIL;
		z_stream OutStream = { 0 };
		int nLevel = pFile->m_nCompression;
		if(deflateInit(&OutStream, nLevel) != Z_OK)
			return E_FAIL;

		uint64 nLeft = pFile->m_nCompressedSize;
		OutStream.next_out = m_pOutBuffer;
		OutStream.avail_out = m_nOutBufferSize;
		InStream.next_out = m_pTempBuffer;
		InStream.avail_out = m_nTempBufferSize;

		bool bEnd = false;
		bool bDone = false;
		while(!bDone)
		{
			if(m_bCancel)
				return E_FAIL;

			if(!OutStream.avail_out)
			{
				WriteFile(hFile, m_pOutBuffer, m_nOutBufferSize, &dwWritten, NULL);
				OutStream.next_out = m_pOutBuffer;
				OutStream.avail_out = m_nOutBufferSize;
				pEntry->m_nCompressedSize += m_nOutBufferSize;
			}

			while(!OutStream.avail_in && !bEnd)
			{
				if(!InStream.avail_in)
				{
					if(ReadFile(m_hFile, m_pBuffer, (nLeft > m_nBufferSize) ? m_nBufferSize : (uint32)nLeft, &dwRead, NULL))
					{
						InStream.next_in = m_pBuffer;
						InStream.avail_in = dwRead;
						nLeft -= dwRead;
						if(pFile->GetCompressedSize())
							SetPositionOperation((int)(100 * (pFile->GetCompressedSize() - nLeft) / pFile->GetCompressedSize()));
						else
							SetPositionOperation(100);
					}
				}

				int nInResult = inflate(&InStream, !nLeft ? Z_FINISH : Z_NO_FLUSH);
				if(nInResult != Z_BUF_ERROR && nInResult != Z_OK)
				{
					if(nInResult != Z_STREAM_END)
						LTERROR("Decompression Failed!");
					bEnd = true;
				}

				if(!InStream.avail_out || bEnd)
				{
					OutStream.next_in = m_pTempBuffer;
					OutStream.avail_in = m_nTempBufferSize - InStream.avail_out;
					InStream.next_out = m_pTempBuffer;
					InStream.avail_out = m_nTempBufferSize;
				}
			}

			switch(deflate(&OutStream, bEnd ? Z_FINISH : Z_NO_FLUSH))
			{
			case Z_OK:
				break;
			case Z_STREAM_END:
				bDone = true;
				break;
			default:
				LTERROR("Compression Failed!");
				deflateEnd(&OutStream);
				inflateEnd(&InStream);
				return E_FAIL;
			}
		}

		WriteFile(hFile, m_pOutBuffer, m_nOutBufferSize - OutStream.avail_out, &dwWritten, NULL);
		pEntry->m_nCompressedSize += m_nOutBufferSize - OutStream.avail_out;
		deflateEnd(&OutStream);
		inflateEnd(&InStream);
	}

	if(m_bCRC)
	{
		wchar_t szTempFile[1024];
		GetTempPathW(LTARRAYSIZE(szTempFile), szTempFile);
		LTStrCat(szTempFile, MPA2W(pFile->GetName()), LTARRAYSIZE(szTempFile));
		HRESULT hr = ExtractFileToDisk(CComBSTR(pFile->m_sPath.c_str()), CComBSTR(szTempFile));
		if(SUCCEEDED(hr))
		{
			uint32 nCRC = CRC32Utils::CalcFileCRC(MPW2A(szTempFile));
			pFile->m_nCRC = nCRC;
		}
		::DeleteFileW(szTempFile);
	}
	else
	{
		pFile->m_nCRC = 0;
	}
	return S_OK;
}

// from now on all the files are read from the new archive
HRESULT CArchiveTree::Save_UpdateFiles(CArchiveTreeFolder* pFolder, MPArchiveFile* pFiles, uint32& nFile)
{
	if(IsFolderEmpty(pFolder))
		return S_OK;

	for(uint32 nFolderFile = 0; nFolderFile < pFolder->m_Files.size(); ++nFolderFile)
	{
		pFolder->m_Files[nFolderFile]->m_nCompressedSize = pFiles[nFile].m_nCompressedSize;
		pFolder->m_Files[nFolderFile]->m_nOffset = pFiles[nFile].m_nOffset;
		pFolder->m_Files[nFolderFile]->m_eType = CArchiveTreeFile::TYPE_PACKED;
		pFolder->m_Files[nFolderFile]->m_nPackedCompression = pFolder->m_Files[nFolderFile]->m_nCompression;
		++nFile;
		SetPositionOperation(100 * nFile / m_nTotalFiles);
	}

	for(uint32 nFolder = 0; nFolder < pFolder->m_Folders.size(); ++nFolder)
		Save_UpdateFiles(pFolder->m_Folders[nFolder], pFiles, nFile);
	return S_OK;
}

// makes room for the file with the checksums, its data is written later
HRESULT CArchiveTree::AddCRCFile(const GUID& Guid, CArchiveTreeFile** ppFile)
{
	if(!ppFile)
		return E_INVALIDARG;

	SetTitle(L"Save");
	SetStatus(L"Adding CRC file...");
	SetOperation(L"Checking for existing file...");
	SetRangeStatus(0, 100);
	SetPositionStatus(0);
	SetRangeOperation(0, 100);
	SetPositionOperation(0);

	CArchiveTreeFolder* pFolder = m_pRootFolder->FindFolder(g_pszCRCFolder);
	if(!pFolder)
	{
		pFolder = new CArchiveTreeFolder(g_pszCRCFolder);
		m_pRootFolder->AddFolder(pFolder);
	}

	CArchiveTreeFile* pFile = NULL;
	FindCRCFile(Guid, &pFile);
	if(pFile)
		pFolder->RemoveFile(pFile);

	char szFile[MAX_PATH + 1];
	GetCRCFileName(Guid, szFile, LTARRAYSIZE(szFile));
	char szPath[MAX_PATH + 1];
	LTSNPrintF(szPath, LTARRAYSIZE(szPath), "\\%s\\%s", g_pszCRCFolder, szFile);
	AddFile(CComBSTR(szPath), CComBSTR(szFile));

	pFile = pFolder->FindFile(szFile);
	pFile->m_eType = CArchiveTreeFile::TYPE_CRC;
	*ppFile = pFile;
	return S_OK;
}

HRESULT CArchiveTree::RemoveCRCFile(const GUID& Guid)
{
	CArchiveTreeFolder* pFolder = m_pRootFolder->FindFolder(g_pszCRCFolder);
	if(pFolder)
	{
		CArchiveTreeFile* pFile = NULL;
		FindCRCFile(Guid, &pFile);
		if(pFile)
			pFolder->RemoveFile(pFile);
	}

	char szFile[MAX_PATH + 1];
	GetCRCFileName(Guid, szFile, LTARRAYSIZE(szFile));
	char szPath[MAX_PATH + 1];
	LTSNPrintF(szPath, LTARRAYSIZE(szPath), "\\%s\\%s", g_pszCRCFolder, szFile);
	DeleteFile(CComBSTR(szPath));
	return S_OK;
}

// writes the checksums of all the files to a file on the disk
HRESULT CArchiveTree::CreateCRCFile(const GUID& Guid, uint32 nFiles, uint32 nPathSize)
{
	SetTitle(L"Save");
	SetStatus(L"Generating CRC data file...");
	SetOperation(L"Writing header...");
	SetRangeStatus(0, 100);
	SetPositionStatus(0);
	SetRangeOperation(0, 100);
	SetPositionOperation(0);

	char szFile[MAX_PATH + 1];
	GetCRCFileName(Guid, szFile, LTARRAYSIZE(szFile));
	HANDLE hFile = CreateFileW(MPA2W(szFile), GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
	if(hFile == INVALID_HANDLE_VALUE)
		return E_FAIL;

	DWORD dwWritten;
	WriteFile(hFile, &nFiles, sizeof(nFiles), &dwWritten, NULL);
	WriteFile(hFile, &nPathSize, sizeof(nPathSize), &dwWritten, NULL);
	WriteCRCData(hFile, m_pRootFolder);
	CloseHandle(hFile);
	return S_OK;
}

HRESULT CArchiveTree::WriteCRCData(HANDLE hFile, CArchiveTreeFolder* pFolder)
{
	for(CArchiveTreeFolder::TFileList::iterator it = pFolder->m_Files.begin(); it != pFolder->m_Files.end(); ++it)
	{
		CArchiveTreeFile* pFile = *it;
		std::string sPath(pFile->m_sPath.c_str() + 1);
		DWORD dwWritten = 0;
		uint16 nLength = (uint16)sPath.length();
		WriteFile(hFile, &nLength, sizeof(nLength), &dwWritten, NULL);
		WriteFile(hFile, sPath.c_str(), nLength, &dwWritten, NULL);
		uint32 nCRC = pFile->m_nCRC;
		WriteFile(hFile, &nCRC, sizeof(nCRC), &dwWritten, NULL);
	}

	for(CArchiveTreeFolder::TFolderList::iterator it = pFolder->m_Folders.begin(); it != pFolder->m_Folders.end(); ++it)
		WriteCRCData(hFile, *it);
	return S_OK;
}

HRESULT CArchiveTree::Save_CRCFile(HANDLE hFile, const GUID& Guid, uint32 nFiles, CStringTable& Strings, CArchiveTreeFile* pFile, MPArchiveFile* pFiles, uint64& nOffset)
{
	for(uint32 nFile = 0; nFile < nFiles; ++nFile)
	{
		MPArchiveFile* pEntry = &pFiles[nFile];
		const char* pszName = Strings.GetString(pEntry->m_nName);
		if(LTStrIEquals(pFile->GetName(), pszName))
		{
			pEntry->m_nOffset = nOffset;
			HRESULT hr = Save_BinaryData_Disk(hFile, pFile, pEntry);
			if(FAILED(hr))
				return hr;
			nOffset += pEntry->m_nCompressedSize;
			return S_OK;
		}
	}
	return S_OK;
}
