// BasePreviewDlg.cpp : a resource window with a picture and a description of the selected item
//

#include "bdefs.h"
#include "dedit.h"
#include "baseimgdlg.h"
#include "helpers.h"
#include "resourceextensions.h"
#include "resourceinfodlg.h"

#include <fstream>

BEGIN_MESSAGE_MAP(CBasePreviewDlg, CBaseImgDlg)
END_MESSAGE_MAP()

CBasePreviewDlg::CBasePreviewDlg()
{
	m_pDescriptionSplitter = NULL;
	m_fTreeTop = 0.0f;
	m_fTreeHeight = 0.25f;
	m_fListTop = 0.25f;
	m_fListHeight = 0.25f;
	m_fPreviewTop = 0.5f;
	m_fPreviewHeight = 0.25f;
	m_hCurrentItem = NULL;
}

CBasePreviewDlg::~CBasePreviewDlg()
{
	if(m_pDescriptionSplitter)
	{
		delete m_pDescriptionSplitter;
		m_pDescriptionSplitter = NULL;
	}
}

void CBasePreviewDlg::InitPreviewDlg(CListCtrl* pList, CTreeCtrl* pTree,
	CPreviewCtrl* pPreview, CEdit* pDescription, uint32 nDefaultIcon)
{
	InitBaseImgDlg(pList, pTree, pPreview, nDefaultIcon);
	m_pDescriptionSplitter = CreateSimpleSplitter(pPreview, pDescription, 0x24);
	m_pDescriptionSplitter->SetSize(4);
	m_pDescriptionSplitter->SetRatio(0.5f);
	m_Layout.Insert(m_pDescriptionSplitter);
}

bool CBasePreviewDlg::LoadDescription(const char* pszFilename, CString& sText)
{
	std::ifstream File(pszFilename);

	while(File.good())
	{
		char cChar = File.get();
		if(!File.eof())
			sText += cChar;
	}
	File.close();

	// The edit control needs the whole line end
	for(int nChar = 0; (uint32)nChar < (uint32)sText.GetLength(); nChar++)
	{
		if((sText[nChar] == '\n') && ((nChar == 0) || (sText[nChar - 1] != '\r')))
			sText.Insert(nChar, '\r');
	}

	return true;
}

bool CBasePreviewDlg::SaveDescription(const char* pszFilename, const char* pszText)
{
	std::ofstream File(pszFilename);

	if(File.good())
	{
		File << pszText;
		File.close();
		return true;
	}

	CString sMessage;
	sMessage.Format("Failed to create the text file %s. An effect may already exist with that name", pszFilename);
	MessageBox(sMessage, "Error Saving Effect", MB_ICONWARNING);
	return false;
}

CString CBasePreviewDlg::GetPreviewFilename(const char* pszFilename)
{
	CString sFilename(pszFilename);

	int nDot = sFilename.ReverseFind('.');
	if(nDot < 0)
		nDot = sFilename.GetLength();

	sFilename = sFilename.Left(nDot) + ".bmp";
	return sFilename;
}

CString CBasePreviewDlg::GetDescriptionFilename(const char* pszFilename)
{
	CString sFilename(pszFilename);

	int nDot = sFilename.ReverseFind('.');
	if(nDot < 0)
		nDot = sFilename.GetLength();

	sFilename = sFilename.Left(nDot) + ".txt";
	return sFilename;
}

void CBasePreviewDlg::ShowDescription(const char* pszFilename, CEdit* pEdit)
{
	if(!pszFilename || !pEdit)
		return;

	CString sFilename = GetDescriptionFilename(pszFilename);

	CString sText;
	LoadDescription(sFilename, sText);
	pEdit->SetWindowText(sText);
}

bool CBasePreviewDlg::CopyPreview(const char* pszSource, const char* pszDest)
{
	if((stricmp(pszSource, pszDest) == 0) || (strlen(pszDest) == 0) || (strlen(pszSource) == 0))
		return false;

	CFileStatus Status;
	if(!CFile::GetStatus(pszSource, Status))
		return false;

	CopyFile(pszSource, pszDest, FALSE);
	return true;
}

bool CBasePreviewDlg::RenderPreviewIcon(const char* pszFilename, HDC hDC, uint32 nXOff, uint32 nImgSize)
{
	CString sFilename = GetPreviewFilename(pszFilename);

	HBITMAP hPicture = (HBITMAP)LoadImage(NULL, sFilename, IMAGE_BITMAP, nImgSize, nImgSize, LR_LOADFROMFILE | LR_CREATEDIBSECTION);
	if(!hPicture)
		return false;

	CBitmap* pPicture = CBitmap::FromHandle(hPicture);
	if(!pPicture)
	{
		DeleteObject(hPicture);
		return false;
	}

	BITMAP Bitmap;
	GetObject(hPicture, sizeof(Bitmap), &Bitmap);

	// Keep the proportions of the picture
	float fWidth = (float)Bitmap.bmWidth;
	float fHeight = (float)Bitmap.bmHeight;
	float fAspect = fWidth / fHeight;

	uint32 nWidth = nImgSize;
	uint32 nHeight = nImgSize;
	if(fAspect < 1.0f)
		nWidth = (uint32)((float)nImgSize * fAspect);
	else if(fAspect > 1.0f)
		nHeight = (uint32)((float)nImgSize * (1.0f / fAspect));

	uint32 nX = nXOff + (nImgSize - nWidth) / 2;
	uint32 nY = (nImgSize - nHeight) / 2;

	CDC dcPicture;
	dcPicture.CreateCompatibleDC(CDC::FromHandle(hDC));
	::SetStretchBltMode(dcPicture.m_hDC, COLORONCOLOR);

	CBitmap* pOldBitmap = dcPicture.SelectObject(pPicture);
	StretchBlt(hDC, nX, nY, nWidth, nHeight, dcPicture.m_hDC, 0, 0, Bitmap.bmWidth, Bitmap.bmHeight, SRCCOPY);
	dcPicture.SelectObject(pOldBitmap);

	DeleteObject(hPicture);
	return true;
}

void CBasePreviewDlg::ShowPreview(const char* pszFilename, CPreviewCtrl* pPreview)
{
	CString sFilename = GetPreviewFilename(pszFilename);
	HBITMAP hPicture = (HBITMAP)LoadImage(NULL, sFilename, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE | LR_CREATEDIBSECTION);

	char szTitle[MAX_PATH];
	CHelpers::ExtractNames(sFilename, NULL, NULL, szTitle, NULL);

	pPreview->SetCaption(szTitle);
	pPreview->SetBitmap(hPicture);
	DeleteObject(hPicture);
}

bool CBasePreviewDlg::EditDescription(const char* pszFilename, const char* pszName)
{
	CResourceInfoDlg Dlg;
	Dlg.m_bEnableName = false;
	Dlg.m_sName = pszName;
	Dlg.m_sPreview = GetPreviewFilename(pszFilename);
	LoadDescription(GetDescriptionFilename(pszFilename), Dlg.m_sDescription);

	if(Dlg.DoModal() == IDOK)
	{
		CSourceControlMgr::TFileList Files;
		GetSourceControlFiles(pszFilename, Files);
		CSourceControlMgr::GetSingleton().EditFiles(Files);

		SaveDescription(GetDescriptionFilename(pszFilename), Dlg.m_sDescription);
		CopyPreview(Dlg.m_sPreview, GetPreviewFilename(pszFilename));
		return true;
	}

	return false;
}

// Lists the file together with its picture and description
void AddPreviewFiles(const char* pszFile, std::vector<CString>& FileList)
{
	const char* pszName = pszFile;
	FileList.push_back(pszName);

	std::string sPreview(pszName);
	CResExtUtil::SetFileExtension(sPreview, "bmp");
	FileList.push_back(sPreview.c_str());

	std::string sDescription(pszName);
	CResExtUtil::SetFileExtension(sDescription, "txt");
	FileList.push_back(sDescription.c_str());
}

void CBasePreviewDlg::GetSourceControlFiles(const char* pszFile, CSourceControlMgr::TFileList& Files)
{
	AddPreviewFiles(pszFile, Files);
}
