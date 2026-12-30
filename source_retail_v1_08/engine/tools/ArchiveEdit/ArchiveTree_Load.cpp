//------------------------------------------------------------------
// ArchiveTree_Load.cpp
//
// Reads the folders and the names of the files, the file itself stays open
//------------------------------------------------------------------
#include "stdafx.h"
#include <atlsafe.h>
#include "ArchiveTree.h"
#include "ArchiveFormat.h"
#include "ltstrutils.h"
#include "memblockallocator.h"
#include "sys/win/mpstrconv.h"

HRESULT CArchiveTree::Load(const wchar_t* pszFile)
{
	m_bCancel = false;

	HANDLE hFile = CreateFileW(pszFile, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if(hFile == INVALID_HANDLE_VALUE)
		return E_INVALIDARG;

	SetTitle(L"Load");
	SetStatus(L"Reading file header...");
	SetRangeStatus(0, 100);
	SetPositionStatus(0);

	MPArchiveHeader Header;
	DWORD dwRead;
	if(!ReadFile(hFile, &Header, sizeof(Header), &dwRead, NULL))
	{
		CloseHandle(hFile);
		return E_FAIL;
	}
	if(dwRead != sizeof(Header) || Header.m_nMagic != ARCHIVE_MAGIC || Header.m_nVersion != ARCHIVE_VERSION)
	{
		CloseHandle(hFile);
		return E_FAIL;
	}

	m_FileGuid = Header.m_Guid;
	m_bRetail = Header.m_bRetail != 0;
	m_bDownload = Header.m_bDownload != 0;
	m_bCRC = Header.m_bCRC != 0;

	if(m_bCancel)
	{
		CloseHandle(hFile);
		return E_FAIL;
	}

	uint32 nBlockSize = Header.m_nStringTableSize + Header.m_nFolders * sizeof(MPArchiveFolder) + Header.m_nFiles * sizeof(MPArchiveFile);
	uint8* pBlock = new uint8[nBlockSize];
	if(!pBlock)
	{
		CloseHandle(hFile);
		return E_OUTOFMEMORY;
	}

	CMemBlockAllocator Allocator(pBlock, nBlockSize);
	const char* pStrings = (const char*)Allocator.Allocate(Header.m_nStringTableSize);
	MPArchiveFile* pFiles = (MPArchiveFile*)Allocator.Allocate(Header.m_nFiles * sizeof(MPArchiveFile));
	MPArchiveFolder* pFolders = (MPArchiveFolder*)Allocator.Allocate(Header.m_nFolders * sizeof(MPArchiveFolder));

	if(m_bCancel)
	{
		delete[] pBlock;
		CloseHandle(hFile);
		return E_FAIL;
	}
	if(!ReadFile(hFile, pBlock, nBlockSize, &dwRead, NULL))
	{
		delete[] pBlock;
		CloseHandle(hFile);
		return E_FAIL;
	}
	if(dwRead != nBlockSize)
	{
		delete[] pBlock;
		CloseHandle(hFile);
		return E_FAIL;
	}
	if(m_bCancel)
	{
		delete[] pBlock;
		CloseHandle(hFile);
		return E_FAIL;
	}

	uint32 nTotalFiles = 0;
	std::wstring sImporting(L"Imporing: ");
	std::wstring sSeparator(L"\\");
	for(uint32 nFolder = 0; nFolder < Header.m_nFolders; ++nFolder)
	{
		if(m_bCancel)
		{
			delete[] pBlock;
			CloseHandle(hFile);
			return E_FAIL;
		}

		std::string sFolder("\\");
		CArchiveTreeFolder* pFolder = NULL;
		if(!pStrings[pFolders[nFolder].m_nName])
		{
			pFolder = m_pRootFolder;
		}
		else
		{
			sFolder += &pStrings[pFolders[nFolder].m_nName];
			HRESULT hr = AddFolder(sFolder.c_str(), &pFolder);
			if(FAILED(hr))
			{
				std::wstring sMessage(L"Failed to create the following folder\n\n");
				sMessage += MPA2W(sFolder.c_str());
				ShowMessage(CComBSTR(sMessage.c_str()), L"Folder Create Failed", MB_ICONERROR, NULL);
				delete[] pBlock;
				CloseHandle(hFile);
				return hr;
			}
		}

		if(sFolder == "\\")
			SetStatus(CComBSTR((sImporting + (const wchar_t*)MPA2W(sFolder.c_str())).c_str()));
		else
			SetStatus(CComBSTR((sImporting + (const wchar_t*)MPA2W(sFolder.c_str()) + sSeparator).c_str()));

		for(uint32 nFile = 0; nFile < pFolders[nFolder].m_nFiles; ++nFile)
		{
			if(m_bCancel)
			{
				delete[] pBlock;
				CloseHandle(hFile);
				return E_FAIL;
			}

			const MPArchiveFile& File = pFiles[nFile];
			HRESULT hr = AddFileFromArchive(pFolder, pStrings + File.m_nName, File.m_nOffset, File.m_nCompressedSize, File.m_nSize, File.m_nCompression);
			if(FAILED(hr))
			{
				std::wstring sMessage(L"Failed to create the following file\n\n");
				sMessage += MPA2W(sFolder.c_str());
				sMessage += L"\\";
				sMessage += MPA2W(pStrings + pFiles[nFile].m_nName);
				ShowMessage(CComBSTR(sMessage.c_str()), L"File Create Failed", MB_ICONERROR, NULL);
				delete[] pBlock;
				CloseHandle(hFile);
				return hr;
			}
		}

		SetPositionStatus(nFolder * 100 / Header.m_nFolders);
		nTotalFiles += pFolders[nFolder].m_nFiles;
		pFiles += pFolders[nFolder].m_nFiles;
	}

	delete[] pBlock;
	m_hFile = hFile;
	m_sFile = pszFile;

	DWORD dwHigh = 0;
	DWORD dwLow = GetFileSize(m_hFile, &dwHigh);
	m_nFileSize = ((uint64)dwHigh << 32) | dwLow;
	m_nFlags = FLAG_SAVED;
	return S_OK;
}
