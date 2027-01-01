#include "stdafx.h"
#include "resource.h"
#include "ArchiveEdit.h"
#include "ArchiveEditDoc.h"
#include "PropertiesGeneralPage.h"
#include "ltstrutils.h"
#include "resourceextensions.h"
#include <atlbase.h>

IMPLEMENT_DYNAMIC(CPropertiesGeneralPage, CPropertyPage)

BEGIN_MESSAGE_MAP(CPropertiesGeneralPage, CPropertyPage)
	ON_BN_CLICKED(IDC_COMPRESSION, OnCompression)
	ON_WM_HSCROLL()
END_MESSAGE_MAP()

CPropertiesGeneralPage::CPropertiesGeneralPage(CArchiveEditDoc* pDoc, const std::vector<CString>* pFiles, LPCTSTR pszDirectory, int nFolders, LPCTSTR pszFolder, UINT nIDTemplate)
	: CPropertyPage(nIDTemplate), m_pDocument(pDoc), m_pFiles(pFiles), m_sDirectory(pszDirectory), m_nFolders(nFolders)
{
	m_hIcon = NULL;

	if(pszFolder)
	{
		m_sFolder = pszFolder;
		m_bFolder = true;
	}
	else
	{
		m_bFolder = false;
	}
}

CPropertiesGeneralPage::~CPropertiesGeneralPage()
{
	if(m_hIcon)
	{
		DestroyIcon(m_hIcon);
		m_hIcon = NULL;
	}
}

void CPropertiesGeneralPage::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_FILE_ICON, m_IconStatic);
	DDX_Control(pDX, IDC_NAME, m_NameEdit);
	DDX_Control(pDX, IDC_TYPE, m_TypeStatic);
	DDX_Control(pDX, IDC_LOCATION, m_LocationEdit);
	DDX_Control(pDX, IDC_PACKED_SIZE, m_PackedSizeStatic);
	DDX_Control(pDX, IDC_FILE_SIZE, m_SizeStatic);
	DDX_Control(pDX, IDC_RATIO, m_RatioStatic);
	DDX_Control(pDX, IDC_COMPRESSION, m_CompressionCheck);
	DDX_Control(pDX, IDC_COMPRESSION_LEVEL, m_LevelSlider);
	DDX_Control(pDX, IDC_COMPRESSION_TEXT, m_CompressionStatic);
	DDX_Control(pDX, IDC_CONTENTS, m_ContentsStatic);
}

// one file
bool CPropertiesGeneralPage::LoadSingleFile()
{
	SHFILEINFO Info = { 0 };
	SHGetFileInfo((*m_pFiles)[0], FILE_ATTRIBUTE_NORMAL, &Info, sizeof(Info), SHGFI_ICON | SHGFI_TYPENAME | SHGFI_USEFILEATTRIBUTES);
	m_IconStatic.SetIcon(Info.hIcon);
	m_hIcon = Info.hIcon;

	std::wstring sFile = m_sDirectory;
	sFile += (*m_pFiles)[0];

	uint32 nHigh;
	uint32 nLow;
	HRESULT hResult = m_pDocument->m_pArchiveTree->GetUncompressedFileSize(CComBSTR(sFile.c_str()), &nHigh, &nLow);
	if(FAILED(hResult))
		return false;
	uint64 nSize = ((uint64)nHigh << 32) | nLow;

	hResult = m_pDocument->m_pArchiveTree->GetCompressedFileSize(CComBSTR(sFile.c_str()), &nHigh, &nLow);
	if(FAILED(hResult))
		return false;
	uint64 nPackedSize = ((uint64)nHigh << 32) | nLow;

	int nLevel;
	m_pDocument->m_pArchiveTree->GetCompression(CComBSTR(sFile.c_str()), &nLevel);

	CString sSize;
	CString sBytes;
	m_NameEdit.SetWindowText((*m_pFiles)[0]);
	m_TypeStatic.SetWindowText(Info.szTypeName);

	theApp.FormatSize(nPackedSize, sSize);
	theApp.InsertSeparators(sSize);
	sBytes.Format(_T(" (%I64d bytes)"), nPackedSize);
	theApp.InsertSeparators(sBytes);
	m_PackedSizeStatic.SetWindowText(sSize + sBytes);

	theApp.FormatSize(nSize, sSize);
	theApp.InsertSeparators(sSize);
	sBytes.Format(_T(" (%I64d bytes)"), nSize);
	theApp.InsertSeparators(sBytes);
	m_SizeStatic.SetWindowText(sSize + sBytes);

	m_LocationEdit.SetWindowText(m_sDirectory.c_str());
	m_ContentsStatic.SetWindowText(_T("(Not Available)"));
	m_ContentsStatic.EnableWindow(FALSE);

	if(nSize == 0)
	{
		m_RatioStatic.SetWindowText(nPackedSize ? _T("-oo%") : _T("0%"));
	}
	else if(nPackedSize == 0)
	{
		m_RatioStatic.SetWindowText(_T("?"));
	}
	else
	{
		int nRatio = (int)((int64)((nSize - nPackedSize) * 100) / (int64)nSize);
		sSize.Format(_T("%d%%"), nRatio);
		m_RatioStatic.SetWindowText(sSize);
	}

	m_nCompression = BST_UNCHECKED;
	m_nLevel = 0;
	if(nLevel)
	{
		m_CompressionCheck.SetCheck(BST_CHECKED);
		m_LevelSlider.EnableWindow(TRUE);
		m_CompressionStatic.EnableWindow(TRUE);
		m_LevelSlider.SetPos(nLevel);
		m_nCompression = BST_CHECKED;
		m_nLevel = nLevel;
	}
	return true;
}

// a selection of files
bool CPropertiesGeneralPage::InitFiles()
{
	CString sContents;
	sContents.Format(_T("%d Files, %d Folders"), m_pFiles->size(), m_nFolders);
	m_ContentsStatic.SetWindowText(sContents);
	m_NameEdit.SetWindowText(_T("Multiple Selection"));
	m_TypeStatic.SetWindowText(_T("Multiple Selection"));

	m_hIcon = LoadShellIcon(133, 32);
	m_IconStatic.SetIcon(m_hIcon);

	uint64 nSize = 0;
	uint64 nPackedSize = 0;

	std::wstring sFile = m_sDirectory;
	sFile += (*m_pFiles)[0];

	bool bSameLevel = true;
	int nLevel;
	m_pDocument->m_pArchiveTree->GetCompression(CComBSTR(sFile.c_str()), &nLevel);

	int nFirstLevel = nLevel;
	for(uint32 nFile = 0; nFile < m_pFiles->size(); nFile++)
	{
		sFile = m_sDirectory;
		sFile += (*m_pFiles)[nFile];

		uint32 nHigh;
		uint32 nLow;
		HRESULT hResult = m_pDocument->m_pArchiveTree->GetUncompressedFileSize(CComBSTR(sFile.c_str()), &nHigh, &nLow);
		if(SUCCEEDED(hResult))
			nSize += ((uint64)nHigh << 32) | nLow;
		hResult = m_pDocument->m_pArchiveTree->GetCompressedFileSize(CComBSTR(sFile.c_str()), &nHigh, &nLow);
		if(SUCCEEDED(hResult))
			nPackedSize += ((uint64)nHigh << 32) | nLow;
		hResult = m_pDocument->m_pArchiveTree->GetCompression(CComBSTR(sFile.c_str()), &nLevel);
		if(SUCCEEDED(hResult))
		{
			if(nLevel != nFirstLevel)
				bSameLevel = false;
		}
	}

	CString sSize;
	CString sBytes;
	theApp.FormatSize(nPackedSize, sSize);
	theApp.InsertSeparators(sSize);
	sBytes.Format(_T(" (%I64d bytes)"), nPackedSize);
	theApp.InsertSeparators(sBytes);
	m_PackedSizeStatic.SetWindowText(sSize + sBytes);

	theApp.FormatSize(nSize, sSize);
	theApp.InsertSeparators(sSize);
	sBytes.Format(_T(" (%I64d bytes)"), nSize);
	theApp.InsertSeparators(sBytes);
	m_SizeStatic.SetWindowText(sSize + sBytes);

	m_LocationEdit.SetWindowText(m_sDirectory.c_str());

	if(nSize == 0)
	{
		m_RatioStatic.SetWindowText(nPackedSize ? _T("-oo%") : _T("0%"));
	}
	else if(nPackedSize == 0)
	{
		m_RatioStatic.SetWindowText(_T("?"));
	}
	else
	{
		sSize.Format(_T("%d%%"), (int)((int64)((nSize - nPackedSize) * 100) / (int64)nSize));
		m_RatioStatic.SetWindowText(sSize);
	}

	m_nCompression = BST_UNCHECKED;
	m_nLevel = 0;
	if(bSameLevel)
	{
		if(nLevel)
		{
			m_CompressionCheck.SetCheck(BST_CHECKED);
			m_LevelSlider.EnableWindow(TRUE);
			m_CompressionStatic.EnableWindow(TRUE);
			m_LevelSlider.SetPos(nLevel);
			m_nCompression = BST_CHECKED;
			m_nLevel = nLevel;
		}
	}
	else
	{
		m_CompressionCheck.ModifyStyle(BS_AUTO3STATE | BS_AUTOCHECKBOX, BS_AUTO3STATE, SWP_FRAMECHANGED);
		m_CompressionCheck.SetCheck(BST_INDETERMINATE);
		m_nCompression = BST_INDETERMINATE;
	}
	return true;
}

// a folder with everything in it
bool CPropertiesGeneralPage::InitFolder()
{
	CString sContents;
	sContents.Format(_T("%d Files, %d Folders"), m_pFiles->size(), m_nFolders - 1);
	m_ContentsStatic.SetWindowText(sContents);

	if(m_sFolder.empty())
	{
		wchar_t szName[256];
		LTStrCpy(szName, m_pDocument->GetTitle(), 256);
		CResExtUtil::StripFileExtension(szName, 256);
		m_NameEdit.SetWindowText(szName);
		m_IconStatic.SetIcon((HICON)LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDI_ARCHIVE), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR));
		m_TypeStatic.SetWindowText(_T("Root Folder"));
	}
	else
	{
		m_NameEdit.SetWindowText(m_sFolder.c_str());

		SHFILEINFO Info;
		SHGetFileInfo(_T("C:\\Windows"), FILE_ATTRIBUTE_DIRECTORY, &Info, sizeof(Info), SHGFI_ICON | SHGFI_TYPENAME | SHGFI_USEFILEATTRIBUTES);
		m_IconStatic.SetIcon(Info.hIcon);
		m_TypeStatic.SetWindowText(Info.szTypeName);
	}

	uint64 nSize = 0;
	uint64 nPackedSize = 0;
	bool bSameLevel = true;
	int nLevel = 0;

	if(m_pFiles->size())
	{
		std::wstring sFile = m_sDirectory;
		sFile += (*m_pFiles)[0];
		m_pDocument->m_pArchiveTree->GetCompression(CComBSTR(sFile.c_str()), &nLevel);

		int nFirstLevel = nLevel;
		for(uint32 nFile = 0; nFile < m_pFiles->size(); nFile++)
		{
			sFile = m_sDirectory;
			sFile += (*m_pFiles)[nFile];

			uint32 nHigh;
			uint32 nLow;
			HRESULT hResult = m_pDocument->m_pArchiveTree->GetUncompressedFileSize(CComBSTR(sFile.c_str()), &nHigh, &nLow);
			if(SUCCEEDED(hResult))
				nSize += ((uint64)nHigh << 32) | nLow;
			hResult = m_pDocument->m_pArchiveTree->GetCompressedFileSize(CComBSTR(sFile.c_str()), &nHigh, &nLow);
			if(SUCCEEDED(hResult))
				nPackedSize += ((uint64)nHigh << 32) | nLow;
			hResult = m_pDocument->m_pArchiveTree->GetCompression(CComBSTR(sFile.c_str()), &nLevel);
			if(SUCCEEDED(hResult))
			{
				if(nLevel != nFirstLevel)
					bSameLevel = false;
			}
		}
	}

	CString sSize;
	CString sBytes;
	theApp.FormatSize(nPackedSize, sSize);
	theApp.InsertSeparators(sSize);
	sBytes.Format(_T(" (%I64d bytes)"), nPackedSize);
	theApp.InsertSeparators(sBytes);
	m_PackedSizeStatic.SetWindowText(sSize + sBytes);

	theApp.FormatSize(nSize, sSize);
	theApp.InsertSeparators(sSize);
	sBytes.Format(_T(" (%I64d bytes)"), nSize);
	theApp.InsertSeparators(sBytes);
	m_SizeStatic.SetWindowText(sSize + sBytes);

	m_LocationEdit.SetWindowText(m_sDirectory.c_str());

	if(nSize == 0)
	{
		m_RatioStatic.SetWindowText(nPackedSize ? _T("-oo%") : _T("0%"));
	}
	else if(nPackedSize == 0)
	{
		m_RatioStatic.SetWindowText(_T("?"));
	}
	else
	{
		sSize.Format(_T("%d%%"), (int)((int64)((nSize - nPackedSize) * 100) / (int64)nSize));
		m_RatioStatic.SetWindowText(sSize);
	}

	m_nCompression = BST_UNCHECKED;
	m_nLevel = 0;
	if(bSameLevel)
	{
		if(nLevel)
		{
			m_CompressionCheck.SetCheck(BST_CHECKED);
			m_LevelSlider.EnableWindow(TRUE);
			m_CompressionStatic.EnableWindow(TRUE);
			m_LevelSlider.SetPos(nLevel);
			m_nCompression = BST_CHECKED;
			m_nLevel = nLevel;
		}
	}
	else
	{
		m_CompressionCheck.ModifyStyle(BS_AUTO3STATE | BS_AUTOCHECKBOX, BS_AUTO3STATE, SWP_FRAMECHANGED);
		m_CompressionCheck.SetCheck(BST_INDETERMINATE);
		m_nCompression = BST_INDETERMINATE;
	}
	return true;
}

BOOL CPropertiesGeneralPage::OnApply()
{
	if(!m_pDocument)
		return FALSE;

	int nCompression = m_CompressionCheck.GetCheck();
	int nLevel = m_LevelSlider.GetPos();
	if((nCompression != BST_INDETERMINATE) && ((m_nCompression != nCompression) || (m_nLevel != nLevel)))
	{
		int nNewLevel = 0;
		if(nCompression == BST_CHECKED)
			nNewLevel = nLevel;

		std::wstring sFile;
		for(uint32 nFile = 0; nFile < m_pFiles->size(); nFile++)
		{
			sFile = m_sDirectory;
			sFile += (*m_pFiles)[nFile];

			int nOldLevel;
			HRESULT hResult = m_pDocument->m_pArchiveTree->GetCompression(CComBSTR(sFile.c_str()), &nOldLevel);
			if(FAILED(hResult) || (nOldLevel != nNewLevel))
				m_pDocument->SetCompressState(sFile.c_str(), nNewLevel);
		}

		m_nCompression = nCompression;
		m_nLevel = nLevel;
		m_CompressionCheck.ModifyStyle(BS_AUTO3STATE | BS_AUTOCHECKBOX, BS_AUTOCHECKBOX, SWP_FRAMECHANGED);
	}

	SetModified(FALSE);
	return CPropertyPage::OnApply();
}

BOOL CPropertiesGeneralPage::OnInitDialog()
{
	CPropertyPage::OnInitDialog();

	if(!m_pDocument || !m_pDocument->m_pArchiveTree)
		return FALSE;

	m_LevelSlider.SetRange(1, 9, TRUE);

	if(m_bFolder)
		InitFolder();
	else if(m_pFiles->size() == 1)
		LoadSingleFile();
	else
		InitFiles();

	m_CompressionCheck.EnableWindow(FALSE);
	m_CompressionCheck.ShowWindow(SW_HIDE);
	m_LevelSlider.EnableWindow(FALSE);
	m_LevelSlider.ShowWindow(SW_HIDE);
	m_CompressionStatic.EnableWindow(FALSE);
	m_CompressionStatic.ShowWindow(SW_HIDE);

	m_PackedSizeStatic.ShowWindow(SW_HIDE);
	m_SizeStatic.ShowWindow(SW_HIDE);
	m_RatioStatic.ShowWindow(SW_HIDE);

	CWnd* pWnd = GetDlgItem(IDC_SIZE_TEXT);
	if(pWnd)
		pWnd->ShowWindow(SW_HIDE);
	pWnd = GetDlgItem(IDC_PACKED_SIZE_TEXT);
	if(pWnd)
		pWnd->ShowWindow(SW_HIDE);
	pWnd = GetDlgItem(IDC_RATIO_TEXT);
	if(pWnd)
		pWnd->ShowWindow(SW_HIDE);
	return TRUE;
}

void CPropertiesGeneralPage::OnCompression()
{
	BOOL bCompress = m_CompressionCheck.GetCheck() == BST_CHECKED;
	m_LevelSlider.EnableWindow(bCompress);
	m_CompressionStatic.EnableWindow(bCompress);
	SetModified(TRUE);
}

void CPropertiesGeneralPage::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	SetModified(TRUE);
	CPropertyPage::OnHScroll(nSBCode, nPos, pScrollBar);
}

BOOL CPropertiesGeneralPage::OnSetActive()
{
	return CPropertyPage::OnSetActive();
}
