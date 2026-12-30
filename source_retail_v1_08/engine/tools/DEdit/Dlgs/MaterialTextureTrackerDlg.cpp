// MaterialTextureTrackerDlg.cpp : implementation file
//

#include "bdefs.h"
#include "dedit.h"
#include "materialtexturetrackerdlg.h"
#include "dirdialog.h"
#include "fileutils.h"
#include "deditmaterialinstancemgr.h"
#include "resourceextensions.h"
#include "editprojectmgr.h"

#if _MSC_VER >= 1300
#include <fstream>
#else
#include <fstream.h>
#endif

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CMaterialTextureTrackerDlg dialog


CMaterialTextureTrackerDlg::CMaterialTextureTrackerDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CMaterialTextureTrackerDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CMaterialTextureTrackerDlg)
	//}}AFX_DATA_INIT
}


void CMaterialTextureTrackerDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CMaterialTextureTrackerDlg)
	//}}AFX_DATA_MAP
}

BOOL CMaterialTextureTrackerDlg::OnInitDialog()
{
	//change our title text to say material texture tracker
	SetWindowText("Material Texture Tracker");

	CDialog::OnInitDialog();

	return TRUE;
}

void CMaterialTextureTrackerDlg::ClearText()
{
	uint32 nTexLen = GetTextureEdit()->GetTextLength();
	GetTextureEdit()->SetSel(0, nTexLen);
	GetTextureEdit()->ReplaceSel("");
}

void CMaterialTextureTrackerDlg::AddString(const char* pszStr)
{
	uint32 nTexLen = GetTextureEdit()->GetTextLength();
	GetTextureEdit()->SetSel(nTexLen, nTexLen);
	GetTextureEdit()->ReplaceSel(pszStr);
}


void CMaterialTextureTrackerDlg::OnButtonGenerate()
{
	CWaitCursor WaitCursor;
	m_Textures.SetSize(0);
	ClearText();

	CDirDialog MaterialDir;
	MaterialDir.m_hwndOwner = m_hWnd;
	MaterialDir.m_strInitDir = GetProject()->m_BaseProjectDir;
	MaterialDir.m_strTitle = "Select Material Directory";
	if(!MaterialDir.DoBrowse())
		return;

	// Start with all textures in the project, even if no selected material uses them.
	const char* ppszTextureExts[] = { RESEXT_TEXTURE };
	CMoArray<CString> sTextures;
	CFileUtils::GetAllFiles(GetProject()->m_BaseProjectDir, sTextures, ppszTextureExts, LTARRAYSIZE(ppszTextureExts));
	for(uint32 nCurrTexture = 0; nCurrTexture < sTextures.GetSize(); nCurrTexture++)
	{
		STextureInfo NewTexture;
		NewTexture.m_sFilename = CFileUtils::GetRelativePath(sTextures[nCurrTexture]);
		NewTexture.m_bValid = true;
		m_Textures.Append(NewTexture);
	}

	const char* pszMaterialExt = RESEXT_MATERIAL;
	CMoArray<CString> sMaterials;
	CFileUtils::GetAllFiles(MaterialDir.m_strPath, sMaterials, &pszMaterialExt, 1);
	for(uint32 nCurrMaterial = 0; nCurrMaterial < sMaterials.GetSize(); nCurrMaterial++)
	{
		CString sMaterial = CFileUtils::GetRelativePath(sMaterials[nCurrMaterial]);
		CDEditMaterialInstance* pMaterial = CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInstance(sMaterial);
		if(!pMaterial)
			continue;

		for(uint32 nCurrPass = 0; nCurrPass < pMaterial->GetNumPasses(); nCurrPass++)
		{
			for(uint32 nCurrStage = 0; nCurrStage < pMaterial->GetNumTextures(nCurrPass); nCurrStage++)
			{
				DFileIdent* pTexture = pMaterial->GetTexture(nCurrPass, nCurrStage);
				if(!pTexture)
					continue;

				bool bFoundTexture = false;
				for(uint32 nCurrTexture = 0; nCurrTexture < m_Textures.GetSize(); nCurrTexture++)
				{
					if(LTStrIEquals(pTexture->m_Filename, m_Textures[nCurrTexture].m_sFilename))
					{
						m_Textures[nCurrTexture].m_References.Append(sMaterial);
						bFoundTexture = true;
						break;
					}
				}

				if(!bFoundTexture)
				{
					STextureInfo NewTexture;
					NewTexture.m_sFilename = pTexture->m_Filename;
					NewTexture.m_bValid = false;
					NewTexture.m_References.Append(sMaterial);
					m_Textures.Append(NewTexture);
				}
			}
		}
	}

	FillEditText();
}

void CMaterialTextureTrackerDlg::FillEditText()
{
	CWaitCursor WaitCursor;
	ClearText();

	//now we need to fill in the text into the window
	CString sFinalText;

	bool bShowReferences = IsShowReferences();

	for(uint32 nCurrTexture = 0; nCurrTexture < m_Textures.GetSize(); nCurrTexture++)
	{
		CString sText;
		sText.Format("%s%s: %d\r\n", m_Textures[nCurrTexture].m_bValid ? "" : "(Invalid) ", m_Textures[nCurrTexture].m_sFilename, m_Textures[nCurrTexture].m_References.GetSize());
		sFinalText += sText;

		if(bShowReferences)
		{
			for(uint32 nCurrRef = 0; nCurrRef < m_Textures[nCurrTexture].m_References.GetSize(); nCurrRef++)
			{
				sText.Format("%s\r\n", m_Textures[nCurrTexture].m_References[nCurrRef]);
				sFinalText += sText;
			}

			sFinalText += "\r\n";
		}
	}
	AddString(sFinalText);
}



void CMaterialTextureTrackerDlg::OnButtonSave()
{
	CFileDialog Dlg(FALSE, ".csv", NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, "CSV Files(*.csv)|*.csv|All Files(*.*)|*.*||");

	if(Dlg.DoModal() != IDOK)
		return;
#if _MSC_VER >= 1300
	std::ofstream OutFile(Dlg.GetPathName());
#else
	ofstream OutFile(Dlg.GetPathName());
#endif
	if(!OutFile.good())
	{
		CString sError;
		sError.Format("Error opening file %s for writing", Dlg.GetPathName());
		MessageBox(sError, "Error opening file", MB_ICONEXCLAMATION | MB_OK);
		return;
	}

	bool bShowReferences = IsShowReferences();

	//now we need to fill in the text into the window
	for(uint32 nCurrTexture = 0; nCurrTexture < m_Textures.GetSize(); nCurrTexture++)
	{
		CString sText;

#if _MSC_VER >= 1300
		OutFile << m_Textures[nCurrTexture].m_sFilename << ", " << m_Textures[nCurrTexture].m_References.GetSize();
		OutFile << (m_Textures[nCurrTexture].m_bValid ? "" : ", Invalid") << std::endl;
#else
		OutFile << m_Textures[nCurrTexture].m_sFilename << ", " << m_Textures[nCurrTexture].m_References.GetSize();
		OutFile << (m_Textures[nCurrTexture].m_bValid ? "" : ", Invalid") << endl;
#endif
		if(bShowReferences)
		{
			for(uint32 nCurrRef = 0; nCurrRef < m_Textures[nCurrTexture].m_References.GetSize(); nCurrRef++)
			{
#if _MSC_VER >= 1300
				OutFile << m_Textures[nCurrTexture].m_References[nCurrRef] << std::endl;
#else
				OutFile << m_Textures[nCurrTexture].m_References[nCurrRef] << endl;
#endif
			}

#if _MSC_VER >= 1300
			OutFile << std::endl;
#else
			OutFile << endl;
#endif
		}
	}
}

void CMaterialTextureTrackerDlg::OnCheckShowReferences()
{
	//we just need to refill the edit text
	FillEditText();
}


BEGIN_MESSAGE_MAP(CMaterialTextureTrackerDlg, CDialog)
	//{{AFX_MSG_MAP(CMaterialTextureTrackerDlg)
		ON_BN_CLICKED(ID_BUTTON_GENERATE, OnButtonGenerate)
		ON_BN_CLICKED(ID_BUTTON_SAVE, OnButtonSave)
		ON_BN_CLICKED(IDC_CHECK_SHOWFILEREFERENCES, OnCheckShowReferences)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()
