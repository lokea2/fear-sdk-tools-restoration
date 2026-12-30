//------------------------------------------------------------------
// ArchiveTree.cpp
//
// The tree of files and folders of an archive
//------------------------------------------------------------------
#include "stdafx.h"
#include <atlsafe.h>
#include "ArchiveTree.h"
#include "ArchiveStringUtils.h"
#include "ltstrutils.h"
#include "ltguid.h"
#include "sys/win/mpstrconv.h"

const char* g_pszCRCExtension = ".crc";
const char* g_pszCRCFolder = "CRC";

CArchiveTree::CArchiveTree() :
	m_pRootFolder(NULL),
	m_bCancel(false),
	m_hFile(NULL)
{
	m_nBufferSize = BUFFER_SIZE;
	m_pBuffer = new uint8[m_nBufferSize];
	m_nOutBufferSize = BUFFER_SIZE;
	m_pOutBuffer = new uint8[m_nOutBufferSize];
	m_nTempBufferSize = BUFFER_SIZE;
	m_pTempBuffer = new uint8[m_nTempBufferSize];

	memset(&m_FileGuid, 0, sizeof(m_FileGuid));
	m_bRetail = false;
	m_bCRC = true;
	m_bGuid = false;
	memset(&m_Guid, 0, sizeof(m_Guid));
	m_bSort = true;
	m_nFlags = FLAG_SAVED;
	m_bDownload = true;

	New();
}

CArchiveTree::~CArchiveTree()
{
	Clear();
	if(m_pBuffer)
		delete[] m_pBuffer;
	if(m_pOutBuffer)
		delete[] m_pOutBuffer;
	if(m_pTempBuffer)
		delete[] m_pTempBuffer;
}

HRESULT CArchiveTree::Advise(IArchiveEvents* pProgress, DWORD* pdwCookie)
{
	return AdviseHandler(pProgress, pdwCookie);
}

HRESULT CArchiveTree::Unadvise(DWORD dwCookie)
{
	return UnadviseHandler(dwCookie);
}

bool CArchiveTree::Clear()
{
	if(m_hFile)
	{
		CloseHandle(m_hFile);
		m_hFile = NULL;
	}
	if(m_pRootFolder)
	{
		m_pRootFolder->RemoveAllFiles();
		m_pRootFolder->Release();
		m_pRootFolder = NULL;
	}
	m_bRetail = false;
	m_bGuid = false;
	m_bCRC = true;
	m_nFlags = FLAG_SAVED;
	m_bSort = true;
	m_bDownload = true;
	return true;
}

HRESULT CArchiveTree::New()
{
	Clear();
	m_pRootFolder = new CArchiveTreeFolder("");
	if(!m_pRootFolder)
		return E_OUTOFMEMORY;
	m_pRootFolder->AddRef();
	return S_OK;
}

HRESULT CArchiveTree::Open(const wchar_t* pszFile)
{
	Clear();
	m_pRootFolder = new CArchiveTreeFolder("");
	if(!m_pRootFolder)
		return E_OUTOFMEMORY;
	m_pRootFolder->AddRef();
	return Load(pszFile);
}

HRESULT CArchiveTree::Extract(const wchar_t* pszFolder, const wchar_t* pszDestination, VARIANT_BOOL bRecursive)
{
	Clear();
	return E_NOTIMPL;
}

HRESULT CArchiveTree::AddFolder(const char* szFolder, CArchiveTreeFolder** ppFolder)
{
	std::vector<std::string> TokenizedList;
	TokenizeString(szFolder, TokenizedList, "\\/");
	return AddFolderEx(TokenizedList, TokenizedList.size(), ppFolder);
}

HRESULT CArchiveTree::AddFolderEx(const std::vector<std::string>& TokenizedList, uint32 nTokenCount, CArchiveTreeFolder** ppFolder)
{
	if(!m_pRootFolder || !nTokenCount || nTokenCount > TokenizedList.size() || TokenizedList.empty() || !TokenizedList[0].empty())
		return E_INVALIDARG;

	CArchiveTreeFolder* pParent = m_pRootFolder;
	CArchiveTreeFolder* pFirstNew = NULL;
	for(uint32 nToken = 1; nToken < nTokenCount; ++nToken)
	{
		CArchiveTreeFolder* pFolder = pParent->FindFolder(TokenizedList[nToken].c_str());
		if(!pFolder)
		{
			pFolder = new CArchiveTreeFolder(TokenizedList[nToken].c_str());
			if(!pFolder)
			{
				if(pFirstNew)
					delete pFirstNew;
				return E_OUTOFMEMORY;
			}
			if(!pFirstNew)
				pFirstNew = pFolder;
		}

		// the bool never fails as a HRESULT
		HRESULT hr = pParent->AddFolder(pFolder);
		if(FAILED(hr))
		{
			if(pFirstNew)
				delete pFirstNew;
			return hr;
		}
		pParent = pFolder;
	}

	if(ppFolder)
		*ppFolder = pParent;
	return S_OK;
}

HRESULT CArchiveTree::CreateFolder(const wchar_t* pszFolder)
{
	MPW2A sFolder(pszFolder);
	if(!LTStrIEquals(MPA2W(sFolder), pszFolder))
		return E_INVALIDARG;

	std::vector<std::string> TokenizedList;
	TokenizeString(sFolder, TokenizedList, "\\/");
	return AddFolderEx(TokenizedList, TokenizedList.size(), NULL);
}

HRESULT CArchiveTree::AddFileFromArchive(CArchiveTreeFolder* pParent, const char* szFileName, uint64 nOffset, uint64 nCompressedSize, uint64 nSize, int nCompression)
{
	if(!pParent || !szFileName)
		return E_INVALIDARG;
	if(pParent->FindFile(szFileName))
		return E_FAIL;

	CArchiveTreeFile* pFile = new CArchiveTreeFile(szFileName);
	if(!pFile)
		return E_OUTOFMEMORY;

	pFile->m_nPackedCompression = pFile->m_nCompression = nCompression;
	pFile->m_nCompressedSize = nCompressedSize;
	pFile->m_eType = CArchiveTreeFile::TYPE_PACKED;
	pFile->m_nSize = nSize;
	pFile->m_nOffset = nOffset;
	if(!pParent->AddFile(pFile))
		return E_UNEXPECTED;

	m_nFlags |= FLAG_CHANGED;
	return S_OK;
}

HRESULT CArchiveTree::AddFile(const wchar_t* pszFile, const wchar_t* pszSourceFile)
{
	MPW2A sFile(pszFile);
	if(!LTStrIEquals(MPA2W(sFile), pszFile))
		return E_INVALIDARG;

	std::vector<std::string> TokenizedList;
	TokenizeString(sFile, TokenizedList, "\\/");
	if(TokenizedList.empty())
		return E_FAIL;

	CArchiveTreeFolder* pFolder = NULL;
	HRESULT hr = AddFolderEx(TokenizedList, TokenizedList.size() - 1, &pFolder);
	if(FAILED(hr))
		return hr;
	if(!pFolder)
		return E_FAIL;
	CArchiveTreeFile* pExisting = pFolder->FindFile(TokenizedList[TokenizedList.size() - 1].c_str());
	if(pExisting)
		return S_OK;

	CArchiveTreeFile* pFile = new CArchiveTreeFile(TokenizedList[TokenizedList.size() - 1].c_str());
	if(!pFile)
		return E_OUTOFMEMORY;

	pFile->m_sSourceFile = pszSourceFile;
	pFile->m_eType = CArchiveTreeFile::TYPE_DISK;
	pFile->m_nCompression = 0;

	HANDLE hFile = CreateFileW(pszSourceFile, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
	if(hFile != INVALID_HANDLE_VALUE)
	{
		DWORD dwHigh = 0;
		DWORD dwLow = GetFileSize(hFile, &dwHigh);
		pFile->m_nCompressedSize = 0;
		pFile->m_nSize = ((uint64)dwHigh << 32) | dwLow;
		CloseHandle(hFile);
	}

	if(!pFolder->AddFile(pFile))
		return E_UNEXPECTED;

	m_nFlags |= FLAG_CHANGED;
	return S_OK;
}

HRESULT CArchiveTree::DeleteFile(const wchar_t* pszFile)
{
	MPW2A sFile(pszFile);
	if(!LTStrIEquals(MPA2W(sFile), pszFile))
		return E_INVALIDARG;

	std::vector<std::string> TokenizedList;
	TokenizeString(sFile, TokenizedList, "\\/");
	if(TokenizedList.empty())
		return E_FAIL;

	CArchiveTreeFolder* pFolder = NULL;
	HRESULT hr = AddFolderEx(TokenizedList, TokenizedList.size() - 1, &pFolder);
	if(FAILED(hr))
		return hr;
	if(!pFolder)
		return E_FAIL;

	CArchiveTreeFile* pFile = pFolder->FindFile(TokenizedList[TokenizedList.size() - 1].c_str());
	if(!pFile)
		return E_INVALIDARG;

	pFolder->RemoveFile(pFile);
	m_nFlags |= FLAG_CHANGED;
	return S_OK;
}

HRESULT CArchiveTree::GetSourceFile(const wchar_t* pszFile, BSTR* pbstrSourceFile)
{
	CArchiveTreeFile* pFile;
	HRESULT hr = FindFile(MPW2A(pszFile), &pFile);
	if(FAILED(hr))
		return hr;
	if(!pFile)
		return E_INVALIDARG;
	if(pFile->m_eType != CArchiveTreeFile::TYPE_DISK)
		return E_FAIL;

	if(pbstrSourceFile)
		CComBSTR(pFile->m_sSourceFile.c_str()).CopyTo(pbstrSourceFile);
	return S_OK;
}

HRESULT CArchiveTree::MoveFile(const wchar_t* pszFile, const wchar_t* pszNewFile)
{
	MPW2A sNewFile(pszNewFile);
	if(!LTStrIEquals(MPA2W(sNewFile), pszNewFile))
		return E_INVALIDARG;

	CArchiveTreeFile* pFile;
	HRESULT hr = FindFile(MPW2A(pszFile), &pFile);
	if(FAILED(hr))
		return hr;
	if(!pFile)
		return E_INVALIDARG;

	std::vector<std::string> TokenizedList;
	TokenizeString(sNewFile, TokenizedList, "\\/");
	if(TokenizedList.empty())
		return E_FAIL;

	CArchiveTreeFolder* pFolder = NULL;
	hr = AddFolderEx(TokenizedList, TokenizedList.size() - 1, &pFolder);
	if(FAILED(hr))
		return hr;
	if(!pFolder)
		return E_FAIL;
	CArchiveTreeFile* pExisting = pFolder->FindFile(TokenizedList[TokenizedList.size() - 1].c_str());
	if(pExisting)
		return E_FAIL;

	pFile->AddRef();
	if(pFile->m_pParent)
		pFile->m_pParent->RemoveFile(pFile);
	pFile->m_sName = TokenizedList[TokenizedList.size() - 1].c_str();
	pFolder->AddFile(pFile);
	pFile->Release();

	m_nFlags |= FLAG_CHANGED;
	return S_OK;
}

HRESULT CArchiveTree::CopyFile(const wchar_t* pszFile, const wchar_t* pszNewFile)
{
	MPW2A sNewFile(pszNewFile);
	if(!LTStrIEquals(MPA2W(sNewFile), pszNewFile))
		return E_INVALIDARG;

	CArchiveTreeFile* pFile;
	HRESULT hr = FindFile(MPW2A(pszFile), &pFile);
	if(FAILED(hr))
		return hr;
	if(!pFile)
		return E_INVALIDARG;

	std::vector<std::string> TokenizedList;
	TokenizeString(sNewFile, TokenizedList, "\\/");
	if(TokenizedList.empty())
		return E_FAIL;

	CArchiveTreeFolder* pFolder = NULL;
	hr = AddFolderEx(TokenizedList, TokenizedList.size() - 1, &pFolder);
	if(FAILED(hr))
		return hr;
	if(!pFolder)
		return E_FAIL;
	CArchiveTreeFile* pExisting = pFolder->FindFile(TokenizedList[TokenizedList.size() - 1].c_str());
	if(pExisting)
		return E_FAIL;

	CArchiveTreeFile* pNewFile = pFile->Clone();
	if(!pNewFile)
		return E_FAIL;
	pNewFile->m_sName = TokenizedList[TokenizedList.size() - 1].c_str();
	pFolder->AddFile(pNewFile);

	m_nFlags |= FLAG_CHANGED;
	return S_OK;
}

HRESULT CArchiveTree::MoveFolder(const wchar_t* pszFolder, const wchar_t* pszNewName)
{
	MPW2A sNewName(pszNewName);
	if(!LTStrIEquals(MPA2W(sNewName), pszNewName))
		return E_INVALIDARG;

	CArchiveTreeFolder* pFolder = NULL;
	HRESULT hr = FindSubFolder(MPW2A(pszFolder), &pFolder);
	if(FAILED(hr))
		return hr;
	if(!pFolder)
		return E_INVALIDARG;

	std::vector<std::string> TokenizedList;
	TokenizeString(sNewName, TokenizedList, "\\/");
	if(TokenizedList.empty())
		return E_FAIL;

	CArchiveTreeFolder* pParent = NULL;
	hr = AddFolderEx(TokenizedList, TokenizedList.size() - 1, &pParent);
	if(FAILED(hr))
		return hr;
	if(!pParent)
		return E_FAIL;
	CArchiveTreeFolder* pExisting = pParent->FindFolder(TokenizedList[TokenizedList.size() - 1].c_str());
	if(pExisting)
		return E_FAIL;

	pFolder->AddRef();
	if(pFolder->m_pParent)
		pFolder->m_pParent->RemoveFolder(pFolder);
	pFolder->m_sName = TokenizedList[TokenizedList.size() - 1].c_str();
	pParent->AddFolder(pFolder);
	pFolder->Release();

	m_nFlags |= FLAG_CHANGED;
	return S_OK;
}

// does not mark the tree as changed
HRESULT CArchiveTree::DeleteFolder(const wchar_t* pszFolder)
{
	CArchiveTreeFolder* pFolder;
	HRESULT hr = FindSubFolder(MPW2A(pszFolder), &pFolder);
	if(FAILED(hr))
		return hr;
	if(!pFolder)
		return E_INVALIDARG;

	if(pFolder->m_pParent)
		pFolder->m_pParent->RemoveFolder(pFolder);
	return S_OK;
}

HRESULT CArchiveTree::Unused1(const wchar_t* pszFile)
{
	return E_NOTIMPL;
}

HRESULT CArchiveTree::Unused2(const wchar_t* pszFile)
{
	return E_NOTIMPL;
}

HRESULT CArchiveTree::GetCompression(const wchar_t* pszFile, int* pnLevel)
{
	MPW2A sFile(pszFile);
	if(!LTStrIEquals(MPA2W(sFile), pszFile))
		return E_INVALIDARG;

	CArchiveTreeFile* pFile;
	HRESULT hr = FindFile(sFile, &pFile);
	if(FAILED(hr))
		return hr;
	if(!pFile)
		return E_INVALIDARG;

	if(pnLevel)
		*pnLevel = pFile->m_nCompression;
	return S_OK;
}

HRESULT CArchiveTree::SetCompression(const wchar_t* pszFile, int nLevel)
{
	MPW2A sFile(pszFile);
	if(!LTStrIEquals(MPA2W(sFile), pszFile))
		return E_INVALIDARG;

	CArchiveTreeFile* pFile;
	HRESULT hr = FindFile(sFile, &pFile);
	if(FAILED(hr))
		return hr;
	if(!pFile)
		return E_INVALIDARG;

	pFile->m_nCompression = nLevel;
	m_nFlags |= FLAG_CHANGED;
	return S_OK;
}

HRESULT CArchiveTree::GetRootFolders(SAFEARRAY** ppFolders)
{
	CComSafeArray<BSTR> Folders;
	if(m_pRootFolder)
		m_pRootFolder->GetFolderPaths(Folders, "");
	if(ppFolders)
		*ppFolders = Folders.m_psa ? Folders.Detach() : NULL;
	return S_OK;
}

HRESULT CArchiveTree::GetFolders(const wchar_t* pszFolder, SAFEARRAY** ppFolders)
{
	MPW2A sFolder(pszFolder);
	if(!LTStrIEquals(MPA2W(sFolder), pszFolder))
		return E_INVALIDARG;

	CArchiveTreeFolder* pFolder;
	HRESULT hr = FindSubFolder(sFolder, &pFolder);
	if(FAILED(hr))
		return hr;

	CComSafeArray<BSTR> Folders;
	pFolder->GetFolderNames(Folders);
	if(ppFolders)
		*ppFolders = Folders.m_psa ? Folders.Detach() : NULL;
	return S_OK;
}

HRESULT CArchiveTree::GetFiles(const wchar_t* pszFolder, SAFEARRAY** ppFiles)
{
	MPW2A sFolder(pszFolder);
	if(!LTStrIEquals(MPA2W(sFolder), pszFolder))
		return E_INVALIDARG;

	CArchiveTreeFolder* pFolder;
	HRESULT hr = FindSubFolder(sFolder, &pFolder);
	if(FAILED(hr))
		return hr;

	CComSafeArray<BSTR> Files;
	pFolder->GetFileNames(Files);
	if(ppFiles)
		*ppFiles = Files.m_psa ? Files.Detach() : NULL;
	return S_OK;
}

HRESULT CArchiveTree::GetCompressedFileSize(const wchar_t* pszFile, uint32* pnHigh, uint32* pnLow)
{
	MPW2A sFile(pszFile);
	if(!LTStrIEquals(MPA2W(sFile), pszFile))
		return E_INVALIDARG;

	CArchiveTreeFile* pFile;
	HRESULT hr = FindFile(sFile, &pFile);
	if(FAILED(hr))
		return hr;
	if(!pFile)
		return E_INVALIDARG;

	uint64 nSize = pFile->m_nCompressedSize;
	if(pnLow)
		*pnLow = (uint32)nSize;
	if(pnHigh)
		*pnHigh = (uint32)(nSize >> 32);
	return S_OK;
}

HRESULT CArchiveTree::GetUncompressedFileSize(const wchar_t* pszFile, uint32* pnHigh, uint32* pnLow)
{
	MPW2A sFile(pszFile);
	if(!LTStrIEquals(MPA2W(sFile), pszFile))
		return E_INVALIDARG;

	CArchiveTreeFile* pFile;
	HRESULT hr = FindFile(sFile, &pFile);
	if(FAILED(hr))
		return hr;
	if(!pFile)
		return E_INVALIDARG;

	uint64 nSize = pFile->m_nSize;
	if(pnLow)
		*pnLow = (uint32)nSize;
	if(pnHigh)
		*pnHigh = (uint32)(nSize >> 32);
	return S_OK;
}

HRESULT CArchiveTree::SetCancel(VARIANT_BOOL bCancel)
{
	m_bCancel = (bCancel == VARIANT_TRUE);
	return S_OK;
}

HRESULT CArchiveTree::ClearCancel()
{
	m_bCancel = false;
	return S_OK;
}

HRESULT CArchiveTree::FolderExists(const wchar_t* pszFolder)
{
	CArchiveTreeFolder* pFolder = NULL;
	HRESULT hr = FindSubFolder(MPW2A(pszFolder), &pFolder);
	if(FAILED(hr))
		return E_FAIL;
	return pFolder ? S_OK : E_FAIL;
}

HRESULT CArchiveTree::FileExists(const wchar_t* pszFile)
{
	CArchiveTreeFile* pFile;
	HRESULT hr = FindFile(MPW2A(pszFile), &pFile);
	if(FAILED(hr))
		return E_FAIL;
	return pFile ? S_OK : E_FAIL;
}

HRESULT CArchiveTree::IsRetail()
{
	return m_bRetail ? S_OK : E_FAIL;
}

HRESULT CArchiveTree::IsDownload()
{
	return m_bDownload ? S_OK : E_FAIL;
}

HRESULT CArchiveTree::HasCRC()
{
	return m_bCRC ? S_OK : E_FAIL;
}

HRESULT CArchiveTree::SetRetail(VARIANT_BOOL bRetail)
{
	m_bRetail = (bRetail == VARIANT_TRUE);
	return S_OK;
}

HRESULT CArchiveTree::SetDownload(VARIANT_BOOL bDownload)
{
	m_bDownload = (bDownload == VARIANT_TRUE);
	return S_OK;
}

HRESULT CArchiveTree::SetCRC(VARIANT_BOOL bCRC)
{
	m_bCRC = (bCRC == VARIANT_TRUE);
	m_nFlags |= FLAG_CHANGED;
	return S_OK;
}

HRESULT CArchiveTree::SetGUID(GUID Guid)
{
	m_Guid = Guid;
	m_bGuid = true;
	return S_OK;
}

HRESULT CArchiveTree::SetSort(VARIANT_BOOL bSort)
{
	m_bSort = (bSort == VARIANT_TRUE);
	return S_OK;
}

HRESULT CArchiveTree::FindFile(const char* szFile, CArchiveTreeFile** ppFile)
{
	std::vector<std::string> TokenizedList;
	TokenizeString(szFile, TokenizedList, "\\/");
	if(!TokenizedList.size() || !TokenizedList[0].empty())
		return E_INVALIDARG;

	CArchiveTreeFolder* pFolder = m_pRootFolder;
	if(!pFolder)
		return E_FAIL;
	for(uint32 nToken = 1; nToken < TokenizedList.size() - 1; ++nToken)
	{
		if(!TokenizedList[nToken].empty())
		{
			pFolder = pFolder->FindFolder(TokenizedList[nToken].c_str());
			if(!pFolder)
				return E_FAIL;
		}
	}

	CArchiveTreeFile* pFile = pFolder->FindFile(TokenizedList[TokenizedList.size() - 1].c_str());
	if(!pFile)
		return E_FAIL;
	if(ppFile)
		*ppFile = pFile;
	return S_OK;
}

HRESULT CArchiveTree::FindSubFolder(const char* szFolder, CArchiveTreeFolder** ppFolder)
{
	std::vector<std::string> TokenizedList;
	TokenizeString(szFolder, TokenizedList, "\\/");
	if(!TokenizedList[0].empty())
		return E_INVALIDARG;

	CArchiveTreeFolder* pFolder = m_pRootFolder;
	if(!pFolder)
		return E_FAIL;
	for(uint32 nToken = 1; nToken < TokenizedList.size(); ++nToken)
	{
		if(!TokenizedList[nToken].empty())
		{
			pFolder = pFolder->FindFolder(TokenizedList[nToken].c_str());
			if(!pFolder)
				return E_FAIL;
		}
	}

	if(ppFolder)
		*ppFolder = pFolder;
	return S_OK;
}

HRESULT CArchiveTree::GetFileInternalPath(CArchiveTreeFile* pFile, std::wstring& sPath)
{
	if(!pFile)
		return E_INVALIDARG;

	std::wstring sSeparator(L"\\");
	sPath = MPA2W(pFile->GetName());
	CArchiveTreeFolder* pFolder = pFile->m_pParent;
	while(pFolder)
	{
		sPath = std::wstring(MPA2W(pFolder->GetName())) + sSeparator + sPath;
		pFolder = pFolder->m_pParent;
	}
	return S_OK;
}

HRESULT CArchiveTree::GetFolderInternalPath(CArchiveTreeFolder* pFolder, std::string& sPath)
{
	if(!pFolder)
		return E_INVALIDARG;

	std::string sSeparator("\\");
	sPath = pFolder->GetName();
	pFolder = pFolder->m_pParent;
	while(pFolder)
	{
		sPath = std::string(pFolder->GetName()) + sSeparator + sPath;
		pFolder = pFolder->m_pParent;
	}
	return S_OK;
}

HRESULT CArchiveTree::GetCRCFileName(const GUID& Guid, char* szFile, uint32 nSize)
{
	LTGUID cGUID;
	memcpy(&cGUID, &Guid, sizeof(cGUID));
	char szGuid[MAX_PATH];
	LTGUIDToString(szGuid, LTARRAYSIZE(szGuid), cGUID);
	LTSNPrintF(szFile, nSize, "%s%s", szGuid, g_pszCRCExtension);
	return S_OK;
}

HRESULT CArchiveTree::FindCRCFile(const GUID& Guid, CArchiveTreeFile** ppFile)
{
	if(!ppFile)
		return E_INVALIDARG;

	*ppFile = NULL;
	CArchiveTreeFolder* pFolder = m_pRootFolder->FindFolder(g_pszCRCFolder);
	if(pFolder)
	{
		char szFile[MAX_PATH + 1];
		GetCRCFileName(Guid, szFile, LTARRAYSIZE(szFile));
		*ppFile = pFolder->FindFile(szFile);
	}
	return S_OK;
}

// true when there is no file in the folder and below
bool CArchiveTree::IsFolderEmpty(CArchiveTreeFolder* pFolder)
{
	if(pFolder->m_Files.empty() && pFolder->m_Folders.empty())
		return true;
	if(!pFolder->m_Files.empty())
		return false;

	for(uint32 nFolder = 0; nFolder < pFolder->m_Folders.size(); ++nFolder)
	{
		if(!IsFolderEmpty(pFolder->m_Folders[nFolder]))
			return false;
	}
	return true;
}

HRESULT CArchiveTree::CountFiles(uint32& nFiles, uint32& nFolders, CArchiveTreeFolder* pFolder)
{
	if(IsFolderEmpty(pFolder))
		return S_OK;

	++nFolders;
	if(pFolder)
		nFiles += pFolder->m_Files.size();
	const CArchiveTreeFolder::TFolderList& Folders = pFolder->m_Folders;
	for(uint32 nFolder = 0; nFolder < Folders.size(); ++nFolder)
		CountFiles(nFiles, nFolders, Folders[nFolder]);
	return S_OK;
}
