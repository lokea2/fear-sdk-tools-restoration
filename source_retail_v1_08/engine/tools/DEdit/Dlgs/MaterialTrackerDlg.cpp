// MaterialTrackerDlg.cpp : implementation file
//

#include "bdefs.h"
#include "dedit.h"
#include "materialtrackerdlg.h"
#include "dirdialog.h"
#include "fileutils.h"
#include "ltamgr.h"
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

//given a full filename, it will return the file name without the project path
//with no leading \'s
static CString RemoveProjectPath(const CString& sFile)
{
	//get the project path
	CString sProjPath = GetProject()->m_BaseProjectDir;

	//make sure that the other file is longer than this
	if(sFile.GetLength() <= sProjPath.GetLength())
		return sFile;

	//see if we have a matching front end
	if(sFile.Left(sProjPath.GetLength()).CompareNoCase(sProjPath) == 0)
	{
		//it matches
		return sFile.Mid(sProjPath.GetLength() + 1);
	}

	return sFile;
}

/////////////////////////////////////////////////////////////////////////////
// CMaterialTrackerDlg dialog


CMaterialTrackerDlg::CMaterialTrackerDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CMaterialTrackerDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CMaterialTrackerDlg)
	//}}AFX_DATA_INIT
}


void CMaterialTrackerDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CMaterialTrackerDlg)
	//}}AFX_DATA_MAP
}

BOOL CMaterialTrackerDlg::OnInitDialog()
{
	//change our title text to say material tracker
	SetWindowText("Material Tracker");

	CDialog::OnInitDialog();

	return TRUE;
}

void CMaterialTrackerDlg::ClearText()
{
	uint32 nTexLen = GetMaterialEdit()->GetTextLength();
	GetMaterialEdit()->SetSel(0, nTexLen);
	GetMaterialEdit()->ReplaceSel("");
}

void CMaterialTrackerDlg::AddString(const char* pszStr)
{
	uint32 nTexLen = GetMaterialEdit()->GetTextLength();
	GetMaterialEdit()->SetSel(nTexLen, nTexLen);
	GetMaterialEdit()->ReplaceSel(pszStr);
}


void CMaterialTrackerDlg::OnButtonGenerate()
{
	CWaitCursor WaitCursor;
	m_Materials.SetSize(0);
	ClearText();

	CDirDialog MaterialDir;
	MaterialDir.m_hwndOwner = m_hWnd;
	MaterialDir.m_strInitDir = GetProject()->m_BaseProjectDir;
	MaterialDir.m_strTitle = "Select Material Directory";
	if(!MaterialDir.DoBrowse())
		return;

	CDirDialog WorldDir;
	WorldDir.m_hwndOwner = m_hWnd;
	WorldDir.m_strInitDir = GetProject()->m_BaseProjectDir;
	WorldDir.m_strTitle = "Select World Directory";
	if(!WorldDir.DoBrowse())
		return;

	const char* pszMaterialExt = RESEXT_MATERIAL;
	CMoArray<CString> sMaterials;
	CFileUtils::GetAllFiles(MaterialDir.m_strPath, sMaterials, &pszMaterialExt, 1);

	CMoArray<CString> sWorlds;
	CFileUtils::GetAllWorldFiles(WorldDir.m_strPath, sWorlds);

	// Start with the materials found on disk, including those with no references.
	m_Materials.SetSize(sMaterials.GetSize());
	for(uint32 nCurrMaterial = 0; nCurrMaterial < sMaterials.GetSize(); nCurrMaterial++)
	{
		m_Materials[nCurrMaterial].m_sFilename = RemoveProjectPath(sMaterials[nCurrMaterial]);
		m_Materials[nCurrMaterial].m_nTotalRefCount = 0;
		m_Materials[nCurrMaterial].m_bValid = true;
		m_Materials[nCurrMaterial].m_References.SetSize(0);
	}

	for(uint32 nCurrWorld = 0; nCurrWorld < sWorlds.GetSize(); nCurrWorld++)
	{
		CString sWorld = sWorlds[nCurrWorld];
		CString sRelativeWorld = RemoveProjectPath(sWorld);

		CLTALoadOnlyAlloc Allocator(512 * 1024);
		CLTAReader File;
		if(!File.Open(sWorld, CLTAUtil::IsFileCompressed(sWorld)))
			continue;

		CLTANode* pWorld = CLTANodeReader::LoadNode(&File, "world", &Allocator);
		File.Close();

		if(pWorld == NULL)
		{
			Allocator.FreeNode(pWorld);
			Allocator.FreeAllMemory();
			continue;
		}

		CLTANodeIterator Iter(pWorld);
		CLTANode* pMaterialName;
		while((pMaterialName = Iter.FindNextList("material")) != NULL)
		{
			if(!pMaterialName->IsList() || pMaterialName->GetNumElements() < 2)
				continue;

			CLTANode* pValue = pMaterialName->GetElement(1);
			if(pValue->IsList())
				continue;

			const char* pszMaterial = pValue->GetValue();
			if(!pszMaterial)
				continue;

			// Material names in worlds may be prefixed with path separators.
			while(*pszMaterial == '\\' || *pszMaterial == '/')
				pszMaterial++;
			if(!*pszMaterial)
				continue;

			SMaterialInfo* pMaterial = NULL;
			for(uint32 nCurrMaterial = 0; nCurrMaterial < m_Materials.GetSize(); nCurrMaterial++)
			{
				if(m_Materials[nCurrMaterial].m_sFilename.CompareNoCase(pszMaterial) == 0)
				{
					pMaterial = &m_Materials[nCurrMaterial];
					break;
				}
			}

			// Include missing materials in the report as invalid entries.
			if(!pMaterial)
			{
				SMaterialInfo NewMaterial;
				NewMaterial.m_sFilename = pszMaterial;
				NewMaterial.m_nTotalRefCount = 0;
				NewMaterial.m_bValid = false;
				uint32 nIndex = m_Materials.GetSize();
				m_Materials.Append(NewMaterial);
				pMaterial = &m_Materials[nIndex];
			}

			bool bFoundRef = false;
			for(uint32 nCurrRef = 0; nCurrRef < pMaterial->m_References.GetSize(); nCurrRef++)
			{
				if(pMaterial->m_References[nCurrRef].m_sFile.CompareNoCase(sRelativeWorld) == 0)
				{
					pMaterial->m_References[nCurrRef].m_nRefCount++;
					bFoundRef = true;
					break;
				}
			}
			if(!bFoundRef)
			{
				SMaterialInfo::SMaterialRef NewRef;
				NewRef.m_sFile = sRelativeWorld;
				NewRef.m_nRefCount = 1;
				pMaterial->m_References.Append(NewRef);
			}
			pMaterial->m_nTotalRefCount++;
		}

		Allocator.FreeNode(pWorld);
		Allocator.FreeAllMemory();
	}

	FillEditText();
}

void CMaterialTrackerDlg::FillEditText()
{
	CWaitCursor WaitCursor;
	ClearText();

	//now we need to fill in the text into the window
	CString sFinalText;

	bool bShowReferences = IsShowReferences();

	for(uint32 nCurrMaterial = 0; nCurrMaterial < m_Materials.GetSize(); nCurrMaterial++)
	{
		CString sText;
		sText.Format("%s%s: %d\r\n", m_Materials[nCurrMaterial].m_bValid ? "" : "(Invalid) ", m_Materials[nCurrMaterial].m_sFilename, m_Materials[nCurrMaterial].m_nTotalRefCount);
		sFinalText += sText;

		if(bShowReferences)
		{
			for(uint32 nCurrRef = 0; nCurrRef < m_Materials[nCurrMaterial].m_References.GetSize(); nCurrRef++)
			{
				sText.Format("%s: %d\r\n", m_Materials[nCurrMaterial].m_References[nCurrRef].m_sFile, m_Materials[nCurrMaterial].m_References[nCurrRef].m_nRefCount);
				sFinalText += sText;
			}

			sFinalText += "\r\n";
		}
	}
	AddString(sFinalText);
}



void CMaterialTrackerDlg::OnButtonSave()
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
	for(uint32 nCurrMaterial = 0; nCurrMaterial < m_Materials.GetSize(); nCurrMaterial++)
	{
		CString sText;

#if _MSC_VER >= 1300
		OutFile << m_Materials[nCurrMaterial].m_sFilename << ", " << m_Materials[nCurrMaterial].m_nTotalRefCount;
		OutFile << (m_Materials[nCurrMaterial].m_bValid ? "" : ", Invalid") << std::endl;
#else
		OutFile << m_Materials[nCurrMaterial].m_sFilename << ", " << m_Materials[nCurrMaterial].m_nTotalRefCount;
		OutFile << (m_Materials[nCurrMaterial].m_bValid ? "" : ", Invalid") << endl;
#endif
		if(bShowReferences)
		{
			for(uint32 nCurrRef = 0; nCurrRef < m_Materials[nCurrMaterial].m_References.GetSize(); nCurrRef++)
			{
#if _MSC_VER >= 1300
				OutFile << m_Materials[nCurrMaterial].m_References[nCurrRef].m_sFile << ", " << m_Materials[nCurrMaterial].m_References[nCurrRef].m_nRefCount << std::endl;
#else
				OutFile << m_Materials[nCurrMaterial].m_References[nCurrRef].m_sFile << ", " << m_Materials[nCurrMaterial].m_References[nCurrRef].m_nRefCount << endl;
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

void CMaterialTrackerDlg::OnCheckShowReferences()
{
	//we just need to refill the edit text
	FillEditText();
}


BEGIN_MESSAGE_MAP(CMaterialTrackerDlg, CDialog)
	//{{AFX_MSG_MAP(CMaterialTrackerDlg)
		ON_BN_CLICKED(ID_BUTTON_GENERATE, OnButtonGenerate)
		ON_BN_CLICKED(ID_BUTTON_SAVE, OnButtonSave)
		ON_BN_CLICKED(IDC_CHECK_SHOWFILEREFERENCES, OnCheckShowReferences)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()
