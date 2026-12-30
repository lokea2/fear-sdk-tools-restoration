// MaterialPropertiesDlg.cpp : edits the parameters of one or more material files
// (File and class name reconstructed.)
#include "bdefs.h"
#include "dedit.h"
#include "materialpropertiesdlg.h"
#include "deditmaterialinstancemgr.h"
#include "materialinfo.h"
#include "materialinfomgr.h"
#include "d_filemgr.h"
#include "edithelpers.h"
#include "editprojectmgr.h"
#include "filefilter.h"
#include "sourcecontrolmgr.h"
#include <algorithm>

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

extern ILTOutStream* OpenOutFile(const char* pszFilename);

//the ID of the window with the properties
#define PROPERTY_WND_ID			15000

BEGIN_MESSAGE_MAP(CMaterialPropertiesDlg, CDialog)
	ON_COMMAND(IDC_SHADER_NAME, OnSelectShader)
	ON_COMMAND(IDC_SHADER_DOCUMENTATION, OnShaderDocumentation)
	ON_WM_PAINT()
END_MESSAGE_MAP()

//---------------------------------------------------------------------------
//Utility functions

//used to sort the properties by their name
static bool CompareProperties(const SMaterialProperty* pProp1, const SMaterialProperty* pProp2)
{
	if(!pProp1)
		return pProp2 ? true : false;
	if(!pProp2)
		return false;

	if(!pProp1->m_pParam && !pProp2->m_pParam)
		return false;
	if(!pProp1->m_pParam)
		return true;
	if(!pProp2->m_pParam)
		return false;

	return _stricmp(pProp1->m_pParam->GetName(), pProp2->m_pParam->GetName()) < 0;
}

//determines if the documentation is on a web page
bool IsWebLink(const char* pszLink)
{
	CString sLink(pszLink);
	if((sLink.GetLength() > 5) && (sLink.Left(5).CompareNoCase("http:") == 0))
		return true;
	return false;
}

//the full name of a documentation file
static CString GetDocumentationFile(const char* pszLink)
{
	CString sBaseDir(GetProject()->m_BaseProjectDir);
	CString sLink(pszLink);
	sLink.Replace('/', '\\');
	sLink.TrimLeft('\\');
	CString sFile = sBaseDir + '\\' + sLink;
	return sFile;
}

/////////////////////////////////////////////////////////////////////////////
// CMaterialPropertiesDlg

CMaterialPropertiesDlg::CMaterialPropertiesDlg(CWnd* pParent) :
	CDialog(CMaterialPropertiesDlg::IDD, pParent),
	m_pMaterialInfo(NULL),
	m_hPreview(NULL)
{
}

CMaterialPropertiesDlg::~CMaterialPropertiesDlg()
{
	DeleteObject(m_hPreview);
}

//the area of a control in the coordinates of the dialog. The control is hidden
CRect CMaterialPropertiesDlg::GetPlaceholderArea(int nID)
{
	CWnd* pWnd = GetDlgItem(nID);
	pWnd->ModifyStyle(WS_VISIBLE, 0);

	CRect rArea;
	pWnd->GetWindowRect(rArea);

	CRect rWindow;
	GetWindowRect(rWindow);

	CRect rClient;
	GetClientRect(rClient);

	rArea.OffsetRect(	-rWindow.left - (rWindow.Width() - rClient.Width()) + GetSystemMetrics(SM_CXFIXEDFRAME),
						-rWindow.top - (rWindow.Height() - rClient.Height()) + GetSystemMetrics(SM_CYFIXEDFRAME));
	return rArea;
}

void CMaterialPropertiesDlg::UpdatePropertyWnd()
{
	m_PropertyWnd.CreatePropertyList(&m_Properties);
}

void CMaterialPropertiesDlg::OnPaint()
{
	CDialog::OnPaint();

	if(!m_hPreview)
		return;

	CDC* pDC = GetDC();
	CBitmap* pBitmap = CBitmap::FromHandle(m_hPreview);
	if(pDC && pBitmap)
	{
		CDC MemDC;
		MemDC.CreateCompatibleDC(pDC);
		::SetStretchBltMode(MemDC.m_hDC, COLORONCOLOR);

		CBitmap* pOldBitmap = MemDC.SelectObject(pBitmap);
		pDC->SetStretchBltMode(HALFTONE);
		::BitBlt(pDC->m_hDC, m_rPreview.left, m_rPreview.top, m_rPreview.right, m_rPreview.bottom, MemDC.m_hDC, 0, 0, SRCCOPY);
		MemDC.SelectObject(pOldBitmap);
	}
}

//creates the window with the properties
void CMaterialPropertiesDlg::CreatePropertyWnd()
{
	CRect rArea = GetPlaceholderArea(IDC_MATERIAL_PROPERTY_LIST);

	m_PropertyWnd.CreateEx(0, AfxRegisterWndClass(0, AfxGetApp()->LoadStandardCursor(IDC_ARROW), (HBRUSH)(COLOR_BTNFACE + 1)),
							"Property List", WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_TABSTOP, rArea, this, PROPERTY_WND_ID);

	//use the same font as the dialog
	LOGFONT Font;
	GetDlgItem(IDC_MATERIAL_PROPERTY_LIST)->GetFont()->GetLogFont(&Font);
	m_PropertyWnd.m_Font.CreateFontIndirect(&Font);
}

const CMaterialInfo* CMaterialPropertiesDlg::GetMaterialInfo()
{
	if(m_pMaterialInfo)
		return m_pMaterialInfo;

	for(uint32 nMaterial = 0; nMaterial < m_Materials.GetSize(); nMaterial++)
	{
		DFileIdent* pIdent = m_Materials[nMaterial];
		if(!pIdent)
			continue;

		CDEditMaterialInstance* pInstance = CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInstance(pIdent);
		if(pInstance && pInstance->GetMaterialInfo())
			return pInstance->GetMaterialInfo();
	}

	return NULL;
}

const char* CMaterialPropertiesDlg::GetMaterialName()
{
	if(m_pMaterialInfo)
		return m_pMaterialInfo->GetFilename();

	for(uint32 nMaterial = 0; nMaterial < m_Materials.GetSize(); nMaterial++)
	{
		DFileIdent* pIdent = m_Materials[nMaterial];
		if(!pIdent)
			continue;

		CDEditMaterialInstance* pInstance = CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInstance(pIdent);
		if(pInstance && pInstance->GetMaterialName())
			return pInstance->GetMaterialName();
	}

	return NULL;
}

void CMaterialPropertiesDlg::UpdateShaderInfo()
{
	const CMaterialInfo* pMaterialInfo = GetMaterialInfo();
	const char* pszName = pMaterialInfo ? pMaterialInfo->GetFilename() : GetMaterialName();

	CString sName(pszName ? pszName : "...");
	GetDlgItem(IDC_SHADER_NAME)->SetWindowText(sName);

	//the description
	CString sDescription;
	if(!pMaterialInfo)
	{
		if(!pszName)
			sDescription = "There is no shader assigned to these materials. Please select a material by pressing the button below.";
		else
			sDescription = "There is a shader assigned to this material but it was not able to be properly loaded. Please contact an engineer about resolving this issue.";
	}
	else
	{
		if(pMaterialInfo->GetDescription())
			sDescription = pMaterialInfo->GetDescription();
		else
			sDescription = "There is no description associated with this shader. Please consult relevant documentation or the creator of this shader.";
	}
	GetDlgItem(IDC_SHADER_DESCRIPTION)->SetWindowText(sDescription);

	//see if the documentation is available
	bool bDocumentation = false;
	if(pMaterialInfo && pMaterialInfo->GetDocumentationLink())
	{
		if(!IsWebLink(pMaterialInfo->GetDocumentationLink()))
		{
			CString sFile = GetDocumentationFile(pMaterialInfo->GetDocumentationLink());
			CFileStatus Status;
			if(CFile::GetStatus(sFile, Status))
				bDocumentation = true;
		}
		else
		{
			bDocumentation = true;
		}
	}
	GetDlgItem(IDC_SHADER_DOCUMENTATION)->EnableWindow(bDocumentation);

	//the picture is next to the shader
	DeleteObject(m_hPreview);
	m_hPreview = NULL;

	if(pszName)
	{
		CString sPicture(pszName);
		sPicture.Replace('/', '\\');

		int nDotPos = sPicture.ReverseFind('.');
		int nSlashPos = sPicture.ReverseFind('\\');
		if((nDotPos != -1) || (nSlashPos < nDotPos))
			sPicture = sPicture.Left(nDotPos);
		sPicture += ".bmp";

		CString sFullName = dfm_GetFullFilename(GetFileMgr(), sPicture);
		m_hPreview = (HBITMAP)LoadImage(NULL, sFullName, IMAGE_BITMAP, m_rPreview.Width(), m_rPreview.Height(), LR_LOADFROMFILE | LR_CREATEDIBSECTION);
	}
}

void CMaterialPropertiesDlg::OnShaderDocumentation()
{
	const CMaterialInfo* pMaterialInfo = GetMaterialInfo();
	if(!pMaterialInfo || !pMaterialInfo->GetDocumentationLink())
		return;

	if(IsWebLink(pMaterialInfo->GetDocumentationLink()))
	{
		ShellExecute(AfxGetMainWnd()->GetSafeHwnd(), "open", pMaterialInfo->GetDocumentationLink(), NULL, NULL, SW_SHOW);
	}
	else
	{
		CString sFile = GetDocumentationFile(pMaterialInfo->GetDocumentationLink());
		ShellExecute(AfxGetMainWnd()->GetSafeHwnd(), "open", sFile, NULL, NULL, SW_SHOW);
	}
}

void CMaterialPropertiesDlg::SaveProperties()
{
	for(uint32 nMaterial = 0; nMaterial < m_Materials.GetSize(); nMaterial++)
	{
		DFileIdent* pIdent = m_Materials[nMaterial];
		if(!pIdent)
			continue;

		CString sFilename = dfm_GetFullFilename(GetFileMgr(), pIdent->m_Filename);

		CFileStatus Status;
		if(!CFile::GetStatus(sFilename, Status))
			continue;

		if(!CSourceControlMgr::GetSingleton().EditFile(sFilename))
		{
			CString sError;
			sError.Format("Error: Unable to check out the file %s for saving. This material instance was not updated", sFilename);
			MessageBox(sError, "Error Saving", MB_OK | MB_ICONWARNING);
			continue;
		}

		CDEditMaterialInstance* pInstance = CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInstance(pIdent);
		if(!pInstance)
			continue;

		if(m_pMaterialInfo)
		{
			pInstance->SetMaterialInfo(m_pMaterialInfo, false);
			pInstance->BuildTexturePasses();
		}

		//put the values into the material
		bool bModified = false;
		for(uint32 nParam = 0; nParam < pInstance->GetNumInstanceParams(); nParam++)
		{
			CMaterialInstanceParam* pParam = (CMaterialInstanceParam*)pInstance->GetInstanceParam(nParam);
			if(!pParam)
				continue;

			for(uint32 nProp = 0; nProp < m_Properties.size(); nProp++)
			{
				SMaterialProperty* pProp = m_Properties[nProp];
				if(!pProp)
					continue;

				CMaterialInstanceParam* pNewParam = pProp->m_pParam;
				if(!pNewParam)
					continue;

				//only change what the user changed
				if(!pProp->m_bModified && !m_pMaterialInfo)
					continue;

				if(pParam->Compare(pNewParam))
				{
					pParam->CopyValue(pNewParam);
					bModified = true;
				}
			}
		}

		if(bModified || m_pMaterialInfo)
		{
			pInstance->UpdateTextures();

			CString sSaveFilename = dfm_GetFullFilename(GetFileMgr(), pIdent->m_Filename);
			if(!CSourceControlMgr::GetSingleton().EditFile(sSaveFilename))
			{
				CString sError;
				sError.Format("Error: Unable to check out the file %s for saving. This material instance was not updated", sSaveFilename);
				MessageBox(sError, "Error Saving", MB_OK | MB_ICONWARNING);
				continue;
			}

			ILTOutStream* pFile = OpenOutFile(sSaveFilename);
			if(!pFile)
			{
				CString sError;
				sError.Format("Error: Unable to open the file %s for saving. This material instance was not updated", sSaveFilename);
				MessageBox(sError, "Error Saving", MB_OK | MB_ICONWARNING);
			}
			else
			{
				pInstance->Save(*pFile);
				LTSafeRelease(pFile);
			}
		}
	}
}

void CMaterialPropertiesDlg::FreeProperties()
{
	for(uint32 nProp = 0; nProp < m_Properties.size(); nProp++)
	{
		delete m_Properties[nProp];
	}
	m_Properties.clear();
}

void CMaterialPropertiesDlg::OnOK()
{
	m_PropertyWnd.EmptyPropertyList();
	SaveProperties();
	FreeProperties();
	CDialog::OnOK();
}

void CMaterialPropertiesDlg::OnCancel()
{
	m_PropertyWnd.EmptyPropertyList();
	FreeProperties();
	CDialog::OnCancel();
}

void CMaterialPropertiesDlg::SortProperties()
{
	std::sort(m_Properties.begin(), m_Properties.end(), CompareProperties);
}

void CMaterialPropertiesDlg::OnSelectShader()
{
	std::string sFilter;
	BuildFileFilter(sFilter, 2, eFileFilter_Shader, eFileFilter_All);

	CFileDialog Dlg(TRUE, "fx", NULL, OFN_FILEMUSTEXIST, sFilter.c_str());
	if(Dlg.DoModal() != IDOK)
		return;

	CString sFilename = Dlg.GetPathName();
	if(!dfm_GetRelativeFilename(GetFileMgr(), sFilename))
	{
		CString sError;
		sError.Format("Error: The file %s is not located within a valid resource directory.", Dlg.GetPathName());
		MessageBox(sError, "Error", MB_OK | MB_ICONERROR);
		return;
	}

	const CMaterialInfo* pMaterialInfo = CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInfoMgr().GetMaterialInfo(sFilename);
	if(!pMaterialInfo)
	{
		CString sError;
		sError.Format("Error: The material %s was unable to be loaded.", sFilename);
		MessageBox(sError, "Error loading material", MB_OK | MB_ICONWARNING);
		return;
	}

	//create the properties for the new shader, but keep the values that we have already
	TMaterialPropertyList NewProperties;
	for(uint32 nParam = 0; nParam < pMaterialInfo->GetNumInstanceParams(); nParam++)
	{
		const CMaterialInstanceParam* pParam = pMaterialInfo->GetInstanceParam(nParam);
		if(!pParam)
			continue;

		CMaterialInstanceParam* pNewParam = NULL;
		for(uint32 nProp = 0; nProp < m_Properties.size(); nProp++)
		{
			SMaterialProperty* pProp = m_Properties[nProp];
			if(!pProp)
				continue;

			CMaterialInstanceParam* pOldParam = pProp->m_pParam;
			if(!pOldParam)
				continue;

			if(pOldParam->Compare(pParam))
			{
				pNewParam = pOldParam->Clone();
				break;
			}
		}

		if(!pNewParam)
			pNewParam = pParam->Clone();
		if(!pNewParam)
			continue;

		SMaterialProperty* pProp = new SMaterialProperty;
		if(!pProp)
			continue;

		pProp->m_pParam = pNewParam;
		NewProperties.push_back(pProp);
	}

	FreeProperties();
	m_Properties.swap(NewProperties);
	SortProperties();
	UpdatePropertyWnd();

	m_pMaterialInfo = pMaterialInfo;
	UpdateShaderInfo();
}

//collects the parameters of all the materials
void CMaterialPropertiesDlg::LoadProperties()
{
	FreeProperties();

	for(uint32 nMaterial = 0; nMaterial < m_Materials.GetSize(); nMaterial++)
	{
		DFileIdent* pIdent = m_Materials[nMaterial];
		if(!pIdent)
			continue;

		CDEditMaterialInstance* pInstance = CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInstance(pIdent);
		if(!pInstance)
			continue;

		CString sFilename = dfm_GetFullFilename(GetFileMgr(), pIdent->m_Filename);

		CFileStatus Status;
		if(!CFile::GetStatus(sFilename, Status))
			continue;

		for(uint32 nParam = 0; nParam < pInstance->GetNumInstanceParams(); nParam++)
		{
			const CMaterialInstanceParam* pParam = pInstance->GetInstanceParam(nParam);
			if(!pParam)
				continue;

			//see if we have it from another material
			bool bFound = false;
			for(uint32 nProp = 0; nProp < m_Properties.size(); nProp++)
			{
				SMaterialProperty* pProp = m_Properties[nProp];
				if(!pProp)
					continue;

				CMaterialInstanceParam* pOldParam = pProp->m_pParam;
				if(!pOldParam)
					continue;

				if(pParam->Compare(pOldParam))
				{
					bFound = true;
					break;
				}
			}
			if(bFound)
				continue;

			SMaterialProperty* pProp = new SMaterialProperty;
			if(!pProp)
				continue;

			pProp->m_bEnabled = true;
			pProp->m_pParam = pParam->Clone();
			m_Properties.push_back(pProp);
		}
	}

	SortProperties();
}

BOOL CMaterialPropertiesDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_pMaterialInfo = NULL;

	CreatePropertyWnd();
	m_PropertyWnd.SetFocus();

	LoadProperties();
	UpdatePropertyWnd();

	m_ToolTip.Create(this);
	m_ToolTip.AddWindowTool(GetDlgItem(IDC_SHADER_NAME), IDS_TOOLTIP_SELECT_SHADER);
	m_ToolTip.AddWindowTool(GetDlgItem(IDC_SHADER_DOCUMENTATION), IDS_TOOLTIP_SHADER_DOCUMENTATION);

	m_rPreview = GetPlaceholderArea(IDC_SHADER_PREVIEW);

	UpdateShaderInfo();
	GetDlgItem(IDC_SHADER_NAME)->EnableWindow(TRUE);

	return FALSE;
}
