//------------------------------------------------------------------
// ArchiveConfig.cpp
//
// The settings of an archive, read from a script
//------------------------------------------------------------------
#include "stdafx.h"
#include "ArchiveConfig.h"
#include "MFCUtil.h"
#include "PathUtil.h"
#include "resourceextensions.h"
#include "UnicodeFileParse.h"
#include "resource.h"
#include <algorithm>
#include <atlbase.h>
#include <functional>
#include <shlwapi.h>
#include <string>


inline int FindSeparator(const CString& sFolder, int nStart)
{
	CString sPath(sFolder);
	sPath.Replace(_T('/'), _T('\\'));
	return sPath.Find(_T('\\'), nStart);
}

inline CArchiveConfig::TEntryList::const_iterator FindEntry(CArchiveConfig::TEntryList& Entries, LPCTSTR pszName)
{
	return std::find(Entries.begin(), Entries.end(), pszName);
}

CArchiveConfig::CArchiveConfig()
{
	Clear();
}

void CArchiveConfig::Clear()
{
	m_sFolder.Empty();
	m_sPacked.Empty();
	m_bSort = false;
	m_nCompression = 0;
	m_nPriority = PRIORITY_EXTENSION;
	m_bDefaultInclude = true;
	m_bDownload = false;
	m_bRetail = false;
	m_bCRC = true;
	m_bHasGUID = false;
	memset(&m_GUID, 0, sizeof(m_GUID));
	m_bCRCFile = true;
	m_FolderInclude.resize(0);
	m_ExtensionInclude.resize(0);
	m_FolderCompression.resize(0);
	m_ExtensionCompression.resize(0);
	m_FileCompression.resize(0);
	m_FileInclude.resize(0);
	m_RootFolders.resize(0);
}

bool CArchiveConfig::Load(LPCTSTR pszFile)
{
	if(GetFileAttributes(pszFile) == INVALID_FILE_ATTRIBUTES)
		return false;

	CUnicodeFileParse_ReadOnly Parser;
	if(!Parser.Import(pszFile))
		return false;

	m_sFolder = pszFile;

	int nSlash = m_sFolder.ReverseFind(_T('\\'));
	if(nSlash <= m_sFolder.ReverseFind(_T('/')))
		nSlash = m_sFolder.ReverseFind(_T('/'));
	if(nSlash != -1)
		m_sFolder.Delete(nSlash + 1, m_sFolder.GetLength());

	if(!Parser.IsKey(L"General", L"Version") || Parser.ReadInteger(L"General", L"Version") != 2)
	{
		CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR, IDS_SCRIPT_VERSION_TITLE, IDS_SCRIPT_VERSION, 2);
		return false;
	}

	std::wstring sPacked;
	Parser.ReadString(L"General", L"Packed", sPacked);

	if(Parser.IsKey(L"General", L"Default Extension Include"))
		m_bDefaultInclude = Parser.ReadBoolean(L"General", L"Default Extension Include");

	m_nCompression = 0;

	if(Parser.IsKey(L"General", L"Compression Priority"))
	{
		std::wstring sPriority;
		Parser.ReadString(L"General", L"Compression Priority", sPriority);
		m_nPriority = LTStrIEquals(sPriority.c_str(), L"Folder") ? PRIORITY_FOLDER : PRIORITY_EXTENSION;
	}

	if(Parser.IsKey(L"General", L"Download"))
		m_bDownload = Parser.ReadBoolean(L"General", L"Download");

	m_bRetail = false;

	if(Parser.IsKey(L"General", L"CRC"))
		m_bCRC = Parser.ReadBoolean(L"General", L"CRC");

	if(Parser.IsKey(L"General", L"GUID"))
	{
		std::wstring sGUID;
		Parser.ReadString(L"General", L"GUID", sGUID);

		CComBSTR bstrGUID(sGUID.c_str());
		CLSIDFromString(bstrGUID, &m_GUID);
		m_bHasGUID = true;
	}

	if(Parser.IsKey(L"General", L"NoCRCFile"))
		m_bCRCFile = false;


	// "folder" = "Folders:True,Files:True"
	CUnicodeFileParse_ReadOnly::TSectionList::const_iterator itSection = std::find(Parser.GetSections().begin(), Parser.GetSections().end(), L"Folder Include");
	if(itSection != Parser.GetSections().end())
	{
		const CUnicodeFileParse_ReadOnly::TKeyList& Keys = itSection->m_Keys;
		CString sOptions;
		for(uint32 nKey = 0; nKey < Keys.size(); ++nKey)
		{
			CString sFolder(Keys[nKey].GetName());

			int nLast = sFolder.ReverseFind(_T('\\'));
			if(nLast <= sFolder.ReverseFind(_T('/')))
				nLast = sFolder.ReverseFind(_T('/'));
			if(nLast != sFolder.GetLength() - 1)
				sFolder += _T("\\");

			int nInclude = 0;
			sOptions = Keys[nKey].GetValue();
			sOptions.Trim();

			int nPos = 0;
			CString sOption = sOptions.Tokenize(_T(","), nPos);
			while(sOption != _T(""))
			{
				sOption.Trim();

				int nColon = sOption.Find(_T(':'));
				CString sName = sOption.Left(nColon);
				CString sValue = sOption.Mid(nColon + 1);

				if(LTStrIEquals(sName, _T("Folders")) && LTStrIEquals(sValue, _T("True")))
					nInclude |= INCLUDE_FOLDERS;
				if(LTStrIEquals(sName, _T("Files")) && LTStrIEquals(sValue, _T("True")))
					nInclude |= INCLUDE_FILES;

				sOption = sOptions.Tokenize(_T(","), nPos);
			}

			CString sPath(m_sFolder);
			sPath += sFolder;

			TCHAR szPath[512];
			if(!PathCanonicalize(szPath, sPath))
				LTStrCpy(szPath, sPath, LTARRAYSIZE(szPath));

			m_FolderInclude.push_back(SEntry(szPath, nInclude));
		}
	}

	itSection = std::find(Parser.GetSections().begin(), Parser.GetSections().end(), L"File Include");
	if(itSection != Parser.GetSections().end())
	{
		const CUnicodeFileParse_ReadOnly::TKeyList& Keys = itSection->m_Keys;
		for(uint32 nKey = 0; nKey < Keys.size(); ++nKey)
		{
			int nInclude;
			if(LTStrIEquals(Keys[nKey].GetValue(), L"True"))
				nInclude = 1;
			else
				nInclude = 0;

			LPCTSTR szName = Keys[nKey].GetName();
			CString sFile(szName);
			m_FileInclude.push_back(SEntry(sFile, nInclude));
		}
	}

	itSection = std::find(Parser.GetSections().begin(), Parser.GetSections().end(), L"Extension Include");
	if(itSection != Parser.GetSections().end())
	{
		const CUnicodeFileParse_ReadOnly::TKeyList& Keys = itSection->m_Keys;
		for(uint32 nKey = 0; nKey < Keys.size(); ++nKey)
		{
			int nInclude;
			if(LTStrIEquals(Keys[nKey].GetValue(), L"True"))
				nInclude = 1;
			else
				nInclude = 0;

			m_ExtensionInclude.push_back(SEntry(Keys[nKey].GetName(), nInclude));
		}
	}


	if(!sPacked.empty())
	{
		std::wstring sFull(m_sFolder);
		sFull += sPacked;

		std::wstring sPath;
		NormalizePath(sFull.c_str(), sPath);
		m_sPacked = sPath.c_str();
	}

	return true;
}

void CArchiveConfig::BuildRootFolders()
{
	for(uint32 nFolder = 0; nFolder < m_FolderInclude.size(); ++nFolder)
	{
		CString sFolder(m_FolderInclude[nFolder].m_sName);
		sFolder.MakeLower();
		m_RootFolders.push_back(sFolder);
	}

	std::sort(m_RootFolders.begin(), m_RootFolders.end(), std::greater<CString>());
	m_RootFolders.erase(std::unique(m_RootFolders.begin(), m_RootFolders.end()), m_RootFolders.end());

	int i;
	for(i = (int)m_RootFolders.size() - 2; i >= 0; --i)
	{
		const CString& sFolder = m_RootFolders[i];
		const CString& sNext = m_RootFolders[i + 1];

		if(LTStrLen(sFolder) > LTStrLen(sNext))
		{
			if(LTSubStrEquals(sFolder, sNext, LTStrLen(sNext)))
				m_RootFolders.erase(m_RootFolders.begin() + i);
		}
		else
		{
			if(LTSubStrEquals(sFolder, sNext, LTStrLen(sFolder)))
				m_RootFolders.erase(m_RootFolders.begin() + i + 1);
		}
	}

	// the loop is in the exe and does nothing, probably the rest of an output for debugging
	for(i = 0; i < (int)m_RootFolders.size(); ++i)
	{
	}
}

bool CArchiveConfig::GetFolderInclude(LPCTSTR pszFolder, int& nInclude)
{
	TEntryList::const_iterator it = std::find(m_FolderInclude.begin(), m_FolderInclude.end(), pszFolder);
	if(it != m_FolderInclude.end())
	{
		nInclude = it->m_nValue;
		return true;
	}
	return false;
}

bool CArchiveConfig::IsExtensionIncluded(LPCTSTR pszFile)
{
	CString sExtension;
	int nExtension = CResExtUtil::GetExtensionIndex(pszFile);
	if(nExtension != -1)
		sExtension = &pszFile[nExtension];

	bool bInclude = m_bDefaultInclude;
	TEntryList::const_iterator it = std::find(m_ExtensionInclude.begin(), m_ExtensionInclude.end(), sExtension);
	if(it != m_ExtensionInclude.end())
		bInclude = it->m_nValue != 0;

	return bInclude;
}

int CArchiveConfig::GetFolderCompression(LPCTSTR pszFolder, bool& bFound)
{
	CString sFolder(pszFolder);
	sFolder.Delete(0, m_sFolder.GetLength());

	int nCompression = m_nCompression;
	bFound = false;

	int nPos = 0;
	while((nPos = FindSeparator(sFolder, nPos)) != -1)
	{
		++nPos;
		CString sParent = sFolder.Left(nPos);
		TEntryList::const_iterator it = std::find(m_FolderCompression.begin(), m_FolderCompression.end(), sParent);
		if(it != m_FolderCompression.end())
		{
			nCompression = it->m_nValue;
			bFound = true;
		}
	}

	return nCompression;
}

int CArchiveConfig::GetFileCompression(LPCTSTR pszFile, int nFolderCompression, bool bFolderFound)
{
	CString sFile(pszFile);
	sFile.Delete(0, m_sFolder.GetLength());

	TEntryList::const_iterator it = std::find(m_FileCompression.begin(), m_FileCompression.end(), sFile);
	if(it != m_FileCompression.end())
		return it->m_nValue;

	if(m_nPriority == PRIORITY_FOLDER && bFolderFound)
		return nFolderCompression;

	CString sExtension;
	int nExtension = CResExtUtil::GetExtensionIndex(pszFile);
	if(nExtension != -1)
		sExtension = &pszFile[nExtension];

	int nCompression = nFolderCompression;
	it = std::find(m_ExtensionCompression.begin(), m_ExtensionCompression.end(), sExtension);
	if(it != m_ExtensionCompression.end())
		nCompression = it->m_nValue;

	return nCompression;
}

int CArchiveConfig::GetCompression(LPCTSTR pszFile)
{
	TEntryList::const_iterator it = FindEntry(m_FileCompression, pszFile);
	if(it != m_FileCompression.end())
		return it->m_nValue;

	bool bFound;
	if(m_nPriority == PRIORITY_EXTENSION)
	{
		LPCTSTR pszExtension = pszFile;
		int nExtension = CResExtUtil::GetExtensionIndex(pszFile);
		if(nExtension != -1)
			pszExtension = &pszFile[nExtension];

		it = FindEntry(m_ExtensionCompression, pszExtension);
		if(it != m_ExtensionCompression.end())
			return it->m_nValue;

		CString sFile(m_sFolder);
		sFile += pszFile;
		return GetFolderCompression(sFile, bFound);
	}
	else if(m_nPriority == PRIORITY_FOLDER)
	{
		CString sFile(m_sFolder);
		sFile += pszFile;
		return GetFolderCompression(sFile, bFound);
	}

	return m_nCompression;
}
