// ShaderTrackerDlg.cpp : implementation file
//

#include "bdefs.h"
#include "dedit.h"
#include "shadertrackerdlg.h"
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
// CShaderTrackerDlg dialog


CShaderTrackerDlg::CShaderTrackerDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CShaderTrackerDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CShaderTrackerDlg)
	//}}AFX_DATA_INIT
}


void CShaderTrackerDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CShaderTrackerDlg)
	//}}AFX_DATA_MAP
}

BOOL CShaderTrackerDlg::OnInitDialog()
{
	//change our title text to say shader tracker
	SetWindowText("Shader Tracker");

	CDialog::OnInitDialog();

	return TRUE;
}

void CShaderTrackerDlg::ClearText()
{
	uint32 nTexLen = GetShaderEdit()->GetTextLength();
	GetShaderEdit()->SetSel(0, nTexLen);
	GetShaderEdit()->ReplaceSel("");
}

void CShaderTrackerDlg::AddString(const char* pszStr)
{
	uint32 nTexLen = GetShaderEdit()->GetTextLength();
	GetShaderEdit()->SetSel(nTexLen, nTexLen);
	GetShaderEdit()->ReplaceSel(pszStr);
}


void CShaderTrackerDlg::OnButtonGenerate()
{
	CWaitCursor WaitCursor;
	m_Shaders.SetSize(0);
	ClearText();

	CDirDialog MaterialDir;
	MaterialDir.m_hwndOwner = m_hWnd;
	MaterialDir.m_strInitDir = GetProject()->m_BaseProjectDir;
	MaterialDir.m_strTitle = "Select Material Directory";
	if(!MaterialDir.DoBrowse())
		return;

	// Include both public and internal shaders from the project.
	const char* ppszShaderExts[] = { RESEXT_SHADER_SOURCE, RESEXT_SHADER_INTERNAL };
	CMoArray<CString> sShaders;
	CFileUtils::GetAllFiles(GetProject()->m_BaseProjectDir, sShaders, ppszShaderExts, LTARRAYSIZE(ppszShaderExts));
	for(uint32 nCurrShader = 0; nCurrShader < sShaders.GetSize(); nCurrShader++)
	{
		SShaderInfo NewShader;
		NewShader.m_sFilename = CFileUtils::GetRelativePath(sShaders[nCurrShader]);
		NewShader.m_bValid = true;
		m_Shaders.Append(NewShader);
	}

	const char* pszMaterialExt = RESEXT_MATERIAL;
	CMoArray<CString> sMaterials;
	CFileUtils::GetAllFiles(MaterialDir.m_strPath, sMaterials, &pszMaterialExt, 1);
	for(uint32 nCurrMaterial = 0; nCurrMaterial < sMaterials.GetSize(); nCurrMaterial++)
	{
		CString sMaterial = CFileUtils::GetRelativePath(sMaterials[nCurrMaterial]);
		CDEditMaterialInstance* pMaterial = CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInstance(sMaterial);
		if(pMaterial && pMaterial->GetMaterialName())
		{
			CString sShader = pMaterial->GetMaterialName();
			bool bFoundShader = false;
			for(uint32 nCurrShader = 0; nCurrShader < m_Shaders.GetSize(); nCurrShader++)
			{
				if(sShader.CompareNoCase(m_Shaders[nCurrShader].m_sFilename) == 0)
				{
					m_Shaders[nCurrShader].m_References.Append(sMaterial);
					bFoundShader = true;
					break;
				}
			}

			// Record shader names that were referenced but did not appear on disk.
			if(!bFoundShader)
			{
				SShaderInfo NewShader;
				NewShader.m_sFilename = sShader;
				NewShader.m_bValid = false;
				NewShader.m_References.Append(sMaterial);
				m_Shaders.Append(NewShader);
			}
		}
	}

	FillEditText();
}

void CShaderTrackerDlg::FillEditText()
{
	CWaitCursor WaitCursor;
	ClearText();

	//now we need to fill in the text into the window
	CString sFinalText;

	bool bShowReferences = IsShowReferences();

	for(uint32 nCurrShader = 0; nCurrShader < m_Shaders.GetSize(); nCurrShader++)
	{
		CString sText;
		sText.Format("%s%s: %d\r\n", m_Shaders[nCurrShader].m_bValid ? "" : "(Invalid) ", m_Shaders[nCurrShader].m_sFilename, m_Shaders[nCurrShader].m_References.GetSize());
		sFinalText += sText;

		if(bShowReferences)
		{
			for(uint32 nCurrRef = 0; nCurrRef < m_Shaders[nCurrShader].m_References.GetSize(); nCurrRef++)
			{
				sText.Format("%s\r\n", m_Shaders[nCurrShader].m_References[nCurrRef]);
				sFinalText += sText;
			}

			sFinalText += "\r\n";
		}
	}
	AddString(sFinalText);
}



void CShaderTrackerDlg::OnButtonSave()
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
	for(uint32 nCurrShader = 0; nCurrShader < m_Shaders.GetSize(); nCurrShader++)
	{
		CString sText;

#if _MSC_VER >= 1300
		OutFile << m_Shaders[nCurrShader].m_sFilename << ", " << m_Shaders[nCurrShader].m_References.GetSize();
		OutFile << (m_Shaders[nCurrShader].m_bValid ? "" : ", Invalid") << std::endl;
#else
		OutFile << m_Shaders[nCurrShader].m_sFilename << ", " << m_Shaders[nCurrShader].m_References.GetSize();
		OutFile << (m_Shaders[nCurrShader].m_bValid ? "" : ", Invalid") << endl;
#endif
		if(bShowReferences)
		{
			for(uint32 nCurrRef = 0; nCurrRef < m_Shaders[nCurrShader].m_References.GetSize(); nCurrRef++)
			{
#if _MSC_VER >= 1300
				OutFile << m_Shaders[nCurrShader].m_References[nCurrRef] << std::endl;
#else
				OutFile << m_Shaders[nCurrShader].m_References[nCurrRef] << endl;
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

void CShaderTrackerDlg::OnCheckShowReferences()
{
	//we just need to refill the edit text
	FillEditText();
}


BEGIN_MESSAGE_MAP(CShaderTrackerDlg, CDialog)
	//{{AFX_MSG_MAP(CShaderTrackerDlg)
		ON_BN_CLICKED(ID_BUTTON_GENERATE, OnButtonGenerate)
		ON_BN_CLICKED(ID_BUTTON_SAVE, OnButtonSave)
		ON_BN_CLICKED(IDC_CHECK_SHOWFILEREFERENCES, OnCheckShowReferences)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()
