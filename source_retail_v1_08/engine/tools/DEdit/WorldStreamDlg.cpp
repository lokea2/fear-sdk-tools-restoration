//------------------------------------------------------------------
// WorldStreamDlg.cpp
//
// The window with the streaming regions of the level
//------------------------------------------------------------------
#include "bdefs.h"
#include "dedit.h"
#include "worldstreamdlg.h"
#include "edithelpers.h"
#include "editprojectmgr.h"
#include "projectbar.h"
#include "regiondoc.h"
#include "levelerror.h"
#include "deditmaterialinstancemgr.h"
#include "materialinstanceparam.h"
#include "spriteeditdlg.h"
#include "resourceextensions.h"
#include "streamingregion.h"
#include "streamingbuilder.h"
#include <tchar.h>

#define REGISTRY_SECTION		"Dialogs\\WorldStreamDlg"

#ifndef HDF_SORTUP
#define HDF_SORTUP				0x0400
#define HDF_SORTDOWN			0x0200
#endif

//the smallest size of the window
#define MIN_WIDTH				650
#define MIN_HEIGHT				440

//the space between the lines of text
#define LINE_HEIGHT				19

//the texts for the severities, the lists only show the icons
static const char* s_pszSeverities[] =
{
	"",
	"Warning",
	"Error"
};

//gives the compiler access to the files of the project, and shows its messages
class CStreamingDlgSource : public IStreamingResourceSource
{
public:

	CStreamingDlgSource(CWorldStreamDlg* pDlg) :
		m_nNumErrors(0),
		m_nNumWarnings(0),
		m_pDlg(pDlg)
	{
	}

	virtual void Report(int32 nSeverity, const char* pszName, uint32 nSourceID, const char* pszMessage)
	{
		uint32 nDlgSeverity = CWorldStreamDlg::eSeverity_None;
		switch(nSeverity)
		{
		case 1:
			nDlgSeverity = CWorldStreamDlg::eSeverity_Warning;
			m_nNumWarnings++;
			break;

		case 2:
		case 3:
			nDlgSeverity = CWorldStreamDlg::eSeverity_Error;
			m_nNumErrors++;
			break;
		}

		m_pDlg->AddCompilerMessage(pszMessage, pszName, nSourceID, nDlgSeverity);
	}

	virtual void GetDependencies(const char* pszResource, CMoArray<std::string*>& Dependencies);

	virtual bool GetFullPath(const char* pszResource, std::string& sPath)
	{
		sPath = dfm_GetFullFilename(GetFileMgr(), pszResource);
		return true;
	}

	virtual bool GetSurfaceType(const char* pszResource, uint32& nSurface)
	{
		if(CResExtUtil::IsFileOfType(pszResource, RESEXT_MATERIAL))
		{
			CDEditMaterialInstance* pMaterial = CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInstance(pszResource);
			if(pMaterial)
			{
				for(uint32 nParam = 0; nParam < pMaterial->GetNumInstanceParams(); nParam++)
				{
					const CMaterialInstanceParam* pParam = pMaterial->GetInstanceParam(nParam);
					if((pParam->GetType() == eMatParamType_Int) && LTStrIEquals(pParam->GetName(), "SurfaceFlags"))
					{
						nSurface = ((const CMaterialInstanceParam_Int*)pParam)->GetValue();
						return true;
					}
				}
			}
		}

		return false;
	}

	uint32				m_nNumErrors;
	uint32				m_nNumWarnings;

private:

	CWorldStreamDlg*	m_pDlg;
};

//the textures of materials and animations
void CStreamingDlgSource::GetDependencies(const char* pszResource, CMoArray<std::string*>& Dependencies)
{
	if(CResExtUtil::IsFileOfType(pszResource, RESEXT_MATERIAL))
	{
		CDEditMaterialInstance* pMaterial = CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInstance(pszResource);
		if(pMaterial)
		{
			for(uint32 nParam = 0; nParam < pMaterial->GetNumInstanceParams(); nParam++)
			{
				const CMaterialInstanceParam* pParam = pMaterial->GetInstanceParam(nParam);
				if(pParam->GetType() == eMatParamType_Texture)
				{
					const char* pszTexture = ((const CMaterialInstanceParam_Texture*)pParam)->GetFilename();
					if(pszTexture)
					{
						std::string* pName = new std::string(pszTexture);
						if(pName)
							Dependencies.Append(pName);
					}
				}
			}
		}
		return;
	}
	if(CResExtUtil::IsFileOfType(pszResource, RESEXT_TEXTUREANIM))
	{
		std::vector<std::string> Frames;
		uint32 nFrameRate = 0;
		if(LoadTextureAnim(pszResource, nFrameRate, Frames))
		{
			for(std::vector<std::string>::iterator it = Frames.begin(); it != Frames.end(); ++it)
			{
				std::string* pName = new std::string(it->c_str());
				if(pName)
					Dependencies.Append(pName);
			}
		}
	}
}

IMPLEMENT_DYNAMIC(CWorldStreamDlg, CDialog)

BEGIN_MESSAGE_MAP(CWorldStreamDlg, CDialog)
	ON_WM_SIZE()
	ON_WM_SIZING()
	ON_NOTIFY(LVN_ITEMACTIVATE, IDC_STREAM_REGION_LIST, OnActivateRegion)
	ON_NOTIFY(LVN_COLUMNCLICK, IDC_STREAM_REGION_LIST, OnSortRegions)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_STREAM_REGION_LIST, OnChangeRegion)
	ON_NOTIFY(LVN_DELETEITEM, IDC_STREAM_REGION_LIST, OnDeleteRegion)
	ON_NOTIFY(LVN_ITEMACTIVATE, IDC_STREAM_LINK_LIST, OnActivateLink)
	ON_NOTIFY(LVN_COLUMNCLICK, IDC_STREAM_LINK_LIST, OnSortLinks)
	ON_NOTIFY(LVN_DELETEITEM, IDC_STREAM_LINK_LIST, OnDeleteLink)
	ON_NOTIFY(LVN_COLUMNCLICK, IDC_STREAM_RESOURCE_LIST, OnSortResources)
	ON_NOTIFY(LVN_ITEMACTIVATE, IDC_STREAM_RESOURCE_LIST, OnActivateResource)
	ON_NOTIFY(LVN_DELETEITEM, IDC_STREAM_RESOURCE_LIST, OnDeleteResource)
	ON_CBN_SELCHANGE(IDC_STREAM_FILTER, OnChangeFilter)
	ON_NOTIFY(LVN_COLUMNCLICK, IDC_STREAM_COMPILER_LIST, OnSortCompiler)
	ON_NOTIFY(LVN_DELETEITEM, IDC_STREAM_COMPILER_LIST, OnDeleteCompiler)
	ON_NOTIFY(LVN_ITEMACTIVATE, IDC_STREAM_COMPILER_LIST, OnActivateCompiler)
	ON_BN_CLICKED(IDC_STREAM_SPREADSHEET, OnButtonSpreadsheet)
	ON_BN_CLICKED(IDC_STREAM_SELECT, OnButtonSelect)
	ON_BN_CLICKED(IDC_STREAM_REBUILD, OnButtonRebuild)
	ON_NOTIFY(HDN_BEGINTRACK, 0, OnBeginTrack)
	ON_WM_DESTROY()
END_MESSAGE_MAP()

static void FormatMegabytes(uint32 nBytes, CString& sText)
{
	double fSize = (double)nBytes;
	fSize /= 1048576.0;
	if((fSize < 0.01) && nBytes)
		fSize = 0.01;

	sText.Format("%.3f", fSize);
	if(sText.Find('.') < 3)
		sText.Delete(4, sText.GetLength());
	else
		sText.Delete(sText.Find('.'), sText.GetLength());
	sText += " MB";

	//separate the thousands
	int nDigits = 0;
	for(int nChar = sText.GetLength() - 1; nChar >= 0; nChar--)
	{
		if(_istdigit(sText.LockBuffer()[nChar]))
			nDigits++;
		sText.UnlockBuffer();

		if(nDigits == 4)
		{
			sText.Insert(nChar + 1, ',');
			nDigits = 1;
		}
	}
}

static void FormatSize(uint32 nBytes, CString& sText)
{
	if(nBytes >= 1048576)
	{
		sText.Format("%.3f", (double)nBytes / 1048576.0);
		if(sText.Find('.') < 3)
			sText.Delete(4, sText.GetLength());
		else
			sText.Delete(sText.Find('.'), sText.GetLength());
		sText += " MB";
	}
	else
	{
		sText.Format("%.3f", (double)nBytes / 1024.0);
		if(sText.Find('.') < 3)
			sText.Delete(4, sText.GetLength());
		else
			sText.Delete(sText.Find('.'), sText.GetLength());
		sText += " KB";
	}

	//separate the thousands
	int nDigits = 0;
	for(int nChar = sText.GetLength() - 1; nChar >= 0; nChar--)
	{
		if(_istdigit(sText.LockBuffer()[nChar]))
			nDigits++;
		sText.UnlockBuffer();

		if(nDigits == 4)
		{
			sText.Insert(nChar + 1, ',');
			nDigits = 1;
		}
	}
}

CWorldStreamDlg::CWorldStreamDlg(CWnd* pParent) :
	CDialog(CWorldStreamDlg::IDD, pParent)
{
	m_pDoc		= NULL;
	m_pData		= NULL;
	m_pRegion	= NULL;

	m_hErrorIcon	= LoadIcon(NULL, IDI_ERROR);
	m_hWarningIcon	= LoadIcon(NULL, IDI_WARNING);

	m_ImageList.Create(16, 16, ILC_COLOR24 | ILC_MASK, 2, 0);
	m_ImageList.SetBkColor(GetSysColor(COLOR_WINDOW));
	m_ImageList.Add(m_hWarningIcon);
	m_ImageList.Add(m_hErrorIcon);
}

CWorldStreamDlg::~CWorldStreamDlg()
{
	if(m_pData)
		delete m_pData;

	m_pData		= NULL;
	m_pRegion	= NULL;
	m_pDoc		= NULL;

	if(m_hErrorIcon)
	{
		DestroyIcon(m_hErrorIcon);
		m_hErrorIcon = NULL;
	}

	if(m_hWarningIcon)
	{
		DestroyIcon(m_hWarningIcon);
		m_hWarningIcon = NULL;
	}
}

void CWorldStreamDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_STREAM_REGION_TITLE, m_RegionTitle);
	DDX_Control(pDX, IDC_STREAM_REGION_LIST, m_RegionList);
	DDX_Control(pDX, IDC_STREAM_RESOURCE_LIST, m_ResourceList);
	DDX_Control(pDX, IDC_STREAM_FILTER, m_FilterCombo);
	DDX_Control(pDX, IDC_STREAM_FILTER_LABEL, m_FilterLabel);
	DDX_Control(pDX, IDC_STREAM_RESOURCE_TITLE, m_ResourceTitle);
	DDX_Control(pDX, IDC_STREAM_LINK_TITLE, m_LinkTitle);
	DDX_Control(pDX, IDC_STREAM_INFO_TITLE, m_InfoTitle);
	DDX_Control(pDX, IDC_STREAM_LIMIT_TITLE, m_LimitTitle);
	DDX_Control(pDX, IDC_STREAM_COMPILER_TITLE, m_CompilerTitle);
	DDX_Control(pDX, IDC_STREAM_LINK_LIST, m_LinkList);
	DDX_Control(pDX, IDC_STREAM_COMPILER_LIST, m_CompilerList);
	DDX_Control(pDX, IDC_STREAM_SPREADSHEET, m_SpreadsheetButton);
	DDX_Control(pDX, IDC_STREAM_SELECT, m_SelectButton);
	DDX_Control(pDX, IDC_STREAM_REBUILD, m_RebuildButton);
	DDX_Control(pDX, IDC_STREAM_SIZE_GRIP, m_SizeGrip);
	DDX_Control(pDX, IDC_STREAM_RESOURCE_SIZE_LABEL, m_ResourceSizeLabel);
	DDX_Control(pDX, IDC_STREAM_MAXIMUM_SIZE_LABEL, m_MaximumSizeLabel);
	DDX_Control(pDX, IDC_STREAM_LARGEST_LINKED_LABEL, m_LargestLinkedLabel);
	DDX_Control(pDX, IDC_STREAM_CONVEX_REGIONS_LABEL, m_ConvexRegionsLabel);
	DDX_Control(pDX, IDC_STREAM_MAXIMUM_LINKED_LABEL, m_MaximumLinkedLabel);
	DDX_Control(pDX, IDC_STREAM_MAXIMUM_GLOBAL_LABEL, m_MaximumGlobalLabel);
	DDX_Control(pDX, IDC_STREAM_TOTAL_RESOURCES_LABEL, m_TotalResourcesLabel);
	DDX_Control(pDX, IDC_STREAM_RESOURCE_SIZE, m_ResourceSize);
	DDX_Control(pDX, IDC_STREAM_MAXIMUM_SIZE, m_MaximumSize);
	DDX_Control(pDX, IDC_STREAM_LARGEST_LINKED, m_LargestLinked);
	DDX_Control(pDX, IDC_STREAM_CONVEX_REGIONS, m_ConvexRegions);
	DDX_Control(pDX, IDC_STREAM_MAXIMUM_LINKED, m_MaximumLinked);
	DDX_Control(pDX, IDC_STREAM_MAXIMUM_GLOBAL, m_MaximumGlobal);
	DDX_Control(pDX, IDC_STREAM_TOTAL_RESOURCES, m_TotalResources);
	DDX_Control(pDX, IDC_STREAM_ERRORS_LABEL, m_ErrorsLabel);
	DDX_Control(pDX, IDC_STREAM_WARNINGS_LABEL, m_WarningsLabel);
	DDX_Control(pDX, IDC_STREAM_STATUS, m_StatusText);
	DDX_Control(pDX, IDC_STREAM_ERRORS, m_NumErrors);
	DDX_Control(pDX, IDC_STREAM_WARNINGS, m_NumWarnings);
	DDX_Control(pDX, IDC_STREAM_RESOURCE_SIZE_ICON, m_ResourceSizeIcon);
	DDX_Control(pDX, IDC_STREAM_MAXIMUM_SIZE_ICON, m_MaximumSizeIcon);
	DDX_Control(pDX, IDC_STREAM_LARGEST_LINKED_ICON, m_LargestLinkedIcon);
	DDX_Control(pDX, IDC_STREAM_CONVEX_REGIONS_ICON, m_ConvexRegionsIcon);
	DDX_Control(pDX, IDC_STREAM_ERROR_ICON, m_ErrorIcon);
	DDX_Control(pDX, IDC_STREAM_WARNING_ICON, m_WarningIcon);
}

BOOL CWorldStreamDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_nRegionSort	= 0;
	m_nLinkSort		= 0;
	m_nResourceSort	= 0;
	m_nCompilerSort	= 0;

	//prevents the flicker when the window changes its size
	m_CompilerTitle.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_InfoTitle.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_LinkTitle.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_LimitTitle.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_RegionTitle.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_ResourceTitle.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_CompilerList.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_LinkList.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_RegionList.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_ResourceList.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_ResourceSizeLabel.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_MaximumSizeLabel.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_LargestLinkedLabel.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_ConvexRegionsLabel.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_MaximumLinkedLabel.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_MaximumGlobalLabel.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_TotalResourcesLabel.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_ResourceSize.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_MaximumSize.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_LargestLinked.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_ConvexRegions.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_MaximumLinked.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_MaximumGlobal.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_TotalResources.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_ErrorsLabel.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_NumErrors.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_WarningsLabel.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_NumWarnings.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_StatusText.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_FilterLabel.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_SizeGrip.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_SelectButton.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_RebuildButton.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_SpreadsheetButton.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_ResourceSizeIcon.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_MaximumSizeIcon.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_LargestLinkedIcon.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_ConvexRegionsIcon.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_ErrorIcon.ModifyStyle(0, WS_CLIPSIBLINGS);
	m_WarningIcon.ModifyStyle(0, WS_CLIPSIBLINGS);

	m_ErrorIcon.SetIcon(m_hErrorIcon);
	m_WarningIcon.SetIcon(m_hWarningIcon);

	m_ResourceSizeIcon.SetWindowPos(NULL, 0, 0, 16, 16, SWP_NOMOVE | SWP_NOZORDER);
	m_MaximumSizeIcon.SetWindowPos(NULL, 0, 0, 16, 16, SWP_NOMOVE | SWP_NOZORDER);
	m_LargestLinkedIcon.SetWindowPos(NULL, 0, 0, 16, 16, SWP_NOMOVE | SWP_NOZORDER);
	m_ConvexRegionsIcon.SetWindowPos(NULL, 0, 0, 16, 16, SWP_NOMOVE | SWP_NOZORDER);
	m_ErrorIcon.SetWindowPos(NULL, 0, 0, 16, 16, SWP_NOMOVE | SWP_NOZORDER);
	m_WarningIcon.SetWindowPos(NULL, 0, 0, 16, 16, SWP_NOMOVE | SWP_NOZORDER);

	m_RegionList.InsertColumn(0, "", LVCFMT_CENTER, 20);
	m_RegionList.InsertColumn(1, "Name", LVCFMT_LEFT, 100);
	m_RegionList.InsertColumn(2, "Size", LVCFMT_RIGHT, 60);

	m_LinkList.InsertColumn(0, "", LVCFMT_CENTER, 20);
	m_LinkList.InsertColumn(1, "Name", LVCFMT_LEFT, 100);
	m_LinkList.InsertColumn(2, "Size", LVCFMT_RIGHT, 60);

	m_ResourceList.InsertColumn(0, "File", LVCFMT_LEFT, 300);
	m_ResourceList.InsertColumn(1, "Size", LVCFMT_RIGHT, 60);
	m_ResourceList.InsertColumn(2, "Geom", LVCFMT_RIGHT, 60);
	m_ResourceList.InsertColumn(3, "Asset List", LVCFMT_RIGHT, 60);
	m_ResourceList.InsertColumn(4, "Objects", LVCFMT_RIGHT, 60);
	m_ResourceList.InsertColumn(5, "Promoted", LVCFMT_RIGHT, 60);

	m_CompilerList.InsertColumn(0, "", LVCFMT_LEFT, 20);
	m_CompilerList.InsertColumn(1, "Object", LVCFMT_LEFT, 200);
	m_CompilerList.InsertColumn(2, "Issue", LVCFMT_LEFT, 350);

	m_RegionList.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_LABELTIP);
	m_LinkList.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_LABELTIP);
	m_ResourceList.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_LABELTIP);
	m_CompilerList.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_LABELTIP);

	m_RegionList.SetImageList(&m_ImageList, LVSIL_SMALL);
	m_LinkList.SetImageList(&m_ImageList, LVSIL_SMALL);
	m_CompilerList.SetImageList(&m_ImageList, LVSIL_SMALL);

	const char* pszFilters[] =
	{
		"[none]",
		"Materials",
		"Models",
		"Sounds",
		"Textures",
		"Video",
		"Meshes"
	};
	for(uint32 nFilter = 0; nFilter < LTARRAYSIZE(pszFilters); nFilter++)
	{
		m_FilterCombo.AddString(pszFilters[nFilter]);
	}
	m_FilterCombo.SetCurSel(0);

	Load();

	CRect rcClient;
	GetClientRect(&rcClient);
	UpdateLayout(rcClient.Width(), rcClient.Height());

	Clear();
	return TRUE;
}

void CWorldStreamDlg::NotifyDocumentClosed(CRegionDoc* pDoc)
{
	if(pDoc == m_pDoc)
		Clear();
}

void CWorldStreamDlg::OnButtonRebuild()
{
	CRegionDoc* pDoc = GetActiveRegionDoc();
	if(!pDoc)
	{
		MessageBox("A level must be opened before this operation can be performed", "Error Compiling Streaming Data", MB_OK | MB_ICONWARNING);
		return;
	}

	Clear();
	m_pDoc = pDoc;

	CWaitCursor WaitCursor;
	CStreamingDlgSource Source(this);

	CString sFilename = m_pDoc->m_FileName;
	dfm_GetRelativeFilename(GetFileMgr(), sFilename);

	CStreamingBuilder Builder;
	m_pData = Builder.Build(pDoc->GetRegion()->GetRootNode(), true, sFilename, GetProject()->m_hModule, pDoc->m_pSectorList, LTVector(0.0f, 0.0f, 0.0f), Source);

	SetNumErrors(Source.m_nNumErrors);
	SetNumWarnings(Source.m_nNumWarnings);

	if(m_pData)
	{
		uint32 nGlobalSize = m_pData->m_GlobalRegion.m_Assets.GetTotalSize();
		AddRegion("Global", nGlobalSize, &m_pData->m_GlobalRegion, GetSeverity(nGlobalSize, m_pData->m_GlobalRegion.m_nMemoryLimit));

		uint32 nTotalSize = nGlobalSize;

		for(uint32 nRegion = 0; nRegion < m_pData->m_Regions.GetSize(); nRegion++)
		{
			CStreamingRegion* pRegion = m_pData->m_Regions[nRegion];
			uint32 nSize = pRegion->m_Assets.GetTotalSize();
			nTotalSize += nSize;
			AddRegion(pRegion->m_sName.c_str(), nSize, pRegion, GetSeverity(nSize, pRegion->m_nMemoryLimit));
		}

		m_RegionList.EnableWindow(TRUE);
		m_SpreadsheetButton.EnableWindow(TRUE);

		SetMaximumLinked(m_pData->m_nStreamingMemory);
		SetMaximumGlobal(m_pData->m_GlobalRegion.m_nMemoryLimit);
		SetTotalResources(nTotalSize);
	}
}

void CWorldStreamDlg::OnButtonSpreadsheet()
{
	if(!m_pData)
		return;

	CFileDialog Dlg(FALSE, "csv", NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, "CSV Files (*.csv)|*.csv|All Files (*.*)|*.*||", this);
	if(Dlg.DoModal() != IDOK)
		return;

	bool bError = !m_pData->SaveSpreadsheet(m_pDoc->m_FileName, Dlg.GetPathName());
	if(bError)
		MessageBox("There was an error writing to the file. Please make sure that it is writable and not in use by another application.", "Error Writing File", MB_OK | MB_ICONWARNING);

}


















































































































































































































































































bool CWorldStreamDlg::SetRegionData(SRegionItem* pStream)
{
	if(!pStream)
	{
		LTASSERT(pStream, "CWorldStreamDlg::SetRegionData");
		return false;
	}

	SetRegion(pStream->m_pRegion);
	return true;
}

bool CWorldStreamDlg::ClearRegionList()
{
	return m_RegionList.DeleteAllItems() == TRUE;
}

bool CWorldStreamDlg::ClearLinkList()
{
	return m_LinkList.DeleteAllItems() == TRUE;
}

bool CWorldStreamDlg::ClearResourceList()
{
	return m_ResourceList.DeleteAllItems() == TRUE;
}

bool CWorldStreamDlg::ClearCompilerList()
{
	return m_CompilerList.DeleteAllItems() == TRUE;
}

void CWorldStreamDlg::SetRegion(CStreamingRegion* pRegion)
{
	m_pRegion = pRegion;

	ClearLinkList();
	ClearResourceList();

	BOOL bEnable = (pRegion != NULL);
	m_LinkList.EnableWindow(bEnable);
	m_ResourceList.EnableWindow(bEnable);
	m_FilterCombo.EnableWindow(bEnable);

	uint32 nConvexRegions = 0;
	uint32 nLargestLinked = 0;
	uint32 nSize = 0;
	uint32 nLimit = 0;
	uint32 nStreamingMemory = 0;

	if(pRegion && m_pData)
	{
		nStreamingMemory = m_pData->m_nStreamingMemory;
		nConvexRegions = pRegion->m_Regions.GetSize();
		nSize = pRegion->m_Assets.GetTotalSize();
		nLimit = pRegion->m_nMemoryLimit;

		for(uint32 nLink = 0; nLink < pRegion->m_Links.GetSize(); nLink++)
		{
			CLinkingRegion* pLink = pRegion->m_Links[nLink];
			nConvexRegions += pLink->m_Regions.GetSize();

			uint32 nLinkSize = pLink->m_pLink->m_Assets.GetTotalSize();
			uint32 nLinkedSize = nLinkSize + nSize;
			if(nLinkedSize >= nLargestLinked)
				nLargestLinked = nLinkedSize;

			AddLink(pLink->m_pLink->m_sName.c_str(), nLinkSize, pLink, GetSeverity(nLinkedSize, nStreamingMemory));
		}

		UpdateResources();
	}

	SetResourceSize(nSize, GetSeverity(nSize, nLimit));
	SetLargestLinked(nLargestLinked, GetSeverity(nLargestLinked, nStreamingMemory));
	SetConvexRegions(nConvexRegions, eSeverity_None);
	SetMaximumSize(nLimit, GetSeverity(nLimit, nStreamingMemory));
}

void CWorldStreamDlg::UpdateResources()
{
	ClearResourceList();

	if(!GetRegion())
		return;

	uint32 nFilter = 0;
	int nSel = m_FilterCombo.GetCurSel();
	if((nSel >= 0) && (nSel < 7))
		nFilter = nSel;

	CRegionAssetList::TAssetMap& Assets = GetRegion()->m_Assets.m_Assets;
	for(CRegionAssetList::TAssetMap::iterator it = Assets.begin(); it != Assets.end(); ++it)
	{
		SRegionAsset* pAsset = it->second;
		const char* pszName = pAsset->m_sName.c_str();
		uint32 nSize = pAsset->m_nSize;

		switch(nFilter)
		{
		case 1:
			if(!CResExtUtil::IsFileOfType(pszName, RESEXT_MATERIAL))
				continue;
			break;

		case 2:
			if(!CResExtUtil::IsFileOfType(pszName, RESEXT_MODEL_PACKED))
				continue;
			break;

		case 3:
			if(!CResExtUtil::IsFileOfType(pszName, "wav"))
				continue;
			break;

		case 4:
			if(!CResExtUtil::IsFileOfType(pszName, RESEXT_TEXTURE))
				continue;
			break;

		case 5:
			if(!CResExtUtil::IsFileOfType(pszName, RESEXT_VIDEO_BINK))
				continue;
			break;

		case 6:
			if(!CResExtUtil::IsFileOfType(pszName, RESEXT_MESH_PACKED))
				continue;
			break;
		}

		AddResource(pszName, nSize, pAsset->m_nAutomaticRefs, pAsset->m_nManualRefs, pAsset->m_nOptionalRefs, pAsset->m_bGlobal);
	}
}

void CWorldStreamDlg::Clear()
{
	SetRegion(NULL);

	ClearRegionList();
	m_RegionList.EnableWindow(FALSE);
	ClearCompilerList();

	SetNumErrors(0);
	SetNumWarnings(0);
	SetMaximumLinked(0);
	SetMaximumGlobal(0);
	SetTotalResources(0);

	m_SpreadsheetButton.EnableWindow(FALSE);

	delete m_pData;
	m_pData = NULL;
	m_pDoc = NULL;
}

//selects the object in the level
void CWorldStreamDlg::SelectObject(uint32 nID)
{
	if(m_pDoc && (nID != INVALID_STREAMING_REGION_SAVE_ID))
	{
		CWorldNode* pNode = CLevelError::FindNodeInRegion(m_pDoc, nID);
		if(pNode)
		{
			m_pDoc->GetRegion()->ClearSelections();
			m_pDoc->GetRegion()->SelectNode(pNode);
			m_pDoc->NotifySelectionChange();
			m_pDoc->RedrawAllViews();
		}
	}
}

bool CWorldStreamDlg::SetIcon(CStatic& Icon, uint32 nSeverity)
{
	switch(nSeverity)
	{
	case eSeverity_Warning:
		Icon.SetIcon(m_hWarningIcon);
		break;

	case eSeverity_Error:
		Icon.SetIcon(m_hErrorIcon);
		break;

	default:
		Icon.SetIcon(NULL);
		break;
	}

	Icon.SetWindowPos(NULL, 0, 0, 16, 16, SWP_NOMOVE | SWP_NOZORDER);
	Icon.Invalidate();
	return true;
}

bool CWorldStreamDlg::SetResourceSize(uint32 nSize, uint32 nSeverity)
{
	CString sText;
	FormatMegabytes(nSize, sText);
	m_ResourceSize.SetWindowText(sText);
	SetIcon(m_ResourceSizeIcon, nSeverity);
	return true;
}

bool CWorldStreamDlg::SetMaximumSize(uint32 nSize, uint32 nSeverity)
{
	CString sText;
	FormatMegabytes(nSize, sText);
	m_MaximumSize.SetWindowText(sText);
	SetIcon(m_MaximumSizeIcon, nSeverity);
	return true;
}

bool CWorldStreamDlg::SetLargestLinked(uint32 nSize, uint32 nSeverity)
{
	CString sText;
	FormatMegabytes(nSize, sText);
	m_LargestLinked.SetWindowText(sText);
	SetIcon(m_LargestLinkedIcon, nSeverity);
	return true;
}

bool CWorldStreamDlg::SetConvexRegions(uint32 nCount, uint32 nSeverity)
{
	CString sText;
	sText.Format("%d", nCount);
	m_ConvexRegions.SetWindowText(sText);
	SetIcon(m_ConvexRegionsIcon, nSeverity);
	return true;
}

bool CWorldStreamDlg::SetMaximumLinked(uint32 nSize)
{
	CString sText;
	FormatMegabytes(nSize, sText);
	m_MaximumLinked.SetWindowText(sText);
	return true;
}

bool CWorldStreamDlg::SetMaximumGlobal(uint32 nSize)
{
	CString sText;
	FormatMegabytes(nSize, sText);
	m_MaximumGlobal.SetWindowText(sText);
	return true;
}

bool CWorldStreamDlg::SetTotalResources(uint32 nSize)
{
	CString sText;
	FormatMegabytes(nSize, sText);
	m_TotalResources.SetWindowText(sText);
	return true;
}

bool CWorldStreamDlg::SetNumErrors(uint32 nCount)
{
	CString sText;
	sText.Format("%d", nCount);
	m_NumErrors.SetWindowText(sText);
	return true;
}

bool CWorldStreamDlg::SetNumWarnings(uint32 nCount)
{
	CString sText;
	sText.Format("%d", nCount);
	m_NumWarnings.SetWindowText(sText);
	return true;
}

bool CWorldStreamDlg::AddRegion(const char* pszName, uint32 nSize, CStreamingRegion* pRegion, uint32 nSeverity)
{
	SRegionItem* pItem = new SRegionItem(nSeverity, pszName, nSize, pRegion);
	if(!pItem)
		return false;

	int nItem = m_RegionList.InsertItem(LVIF_TEXT | LVIF_IMAGE | LVIF_PARAM, m_RegionList.GetItemCount(), s_pszSeverities[nSeverity], 0, 0, nSeverity - 1, (LPARAM)pItem);
	if(nItem == -1)
		return false;

	m_RegionList.SetItem(nItem, 1, LVIF_TEXT, pszName, 0, 0, 0, 0);

	CString sSize;
	FormatMegabytes(nSize, sSize);
	m_RegionList.SetItem(nItem, 2, LVIF_TEXT, sSize, 0, 0, 0, 0);
	return true;
}

bool CWorldStreamDlg::RemoveRegion(CStreamingRegion* pRegion)
{
	uint32 nNumItems = m_RegionList.GetItemCount();
	for(uint32 nItem = 0; nItem < nNumItems; nItem++)
	{
		SRegionItem* pItem = (SRegionItem*)m_RegionList.GetItemData(nItem);
		if(pItem && (pItem->m_pRegion == pRegion))
		{
			m_RegionList.DeleteItem(nItem);
			return true;
		}
	}

	return false;
}

bool CWorldStreamDlg::AddLink(const char* pszName, uint32 nSize, CLinkingRegion* pLink, uint32 nSeverity)
{
	SLinkItem* pItem = new SLinkItem(nSeverity, pszName, nSize, pLink);
	if(!pItem)
		return false;

	int nItem = m_LinkList.InsertItem(LVIF_TEXT | LVIF_IMAGE | LVIF_PARAM, m_LinkList.GetItemCount(), s_pszSeverities[nSeverity], 0, 0, nSeverity - 1, (LPARAM)pItem);
	if(nItem == -1)
		return false;

	m_LinkList.SetItem(nItem, 1, LVIF_TEXT, pszName, 0, 0, 0, 0);

	CString sSize;
	FormatMegabytes(nSize, sSize);
	m_LinkList.SetItem(nItem, 2, LVIF_TEXT, sSize, 0, 0, 0, 0);
	return true;
}

bool CWorldStreamDlg::RemoveLink(CLinkingRegion* pLink)
{
	uint32 nNumItems = m_LinkList.GetItemCount();
	for(uint32 nItem = 0; nItem < nNumItems; nItem++)
	{
		SLinkItem* pItem = (SLinkItem*)m_LinkList.GetItemData(nItem);
		if(pItem && (pItem->m_pLink == pLink))
		{
			m_LinkList.DeleteItem(nItem);
			return true;
		}
	}

	return false;
}

bool CWorldStreamDlg::AddResource(const char* pszName, uint32 nSize, uint32 nGeometryRefs, uint32 nAssetListRefs, uint32 nObjectRefs, bool bPromoted)
{
	SResourceItem* pItem = new SResourceItem(pszName, nSize, nGeometryRefs, nAssetListRefs, nObjectRefs, bPromoted);
	if(!pItem)
		return false;

	int nItem = m_ResourceList.InsertItem(LVIF_TEXT | LVIF_PARAM, m_ResourceList.GetItemCount(), pszName, 0, 0, 0, (LPARAM)pItem);
	if(nItem == -1)
		return false;

	CString sSize;
	FormatSize(nSize, sSize);
	m_ResourceList.SetItem(nItem, 1, LVIF_TEXT, sSize, 0, 0, 0, 0);

	char szText[128];
	LTSNPrintF(szText, LTARRAYSIZE(szText), "%d", nGeometryRefs);
	m_ResourceList.SetItem(nItem, 2, LVIF_TEXT, szText, 0, 0, 0, 0);
	LTSNPrintF(szText, LTARRAYSIZE(szText), "%d", nAssetListRefs);
	m_ResourceList.SetItem(nItem, 3, LVIF_TEXT, szText, 0, 0, 0, 0);
	LTSNPrintF(szText, LTARRAYSIZE(szText), "%d", nObjectRefs);
	m_ResourceList.SetItem(nItem, 4, LVIF_TEXT, szText, 0, 0, 0, 0);
	m_ResourceList.SetItem(nItem, 5, LVIF_TEXT, bPromoted ? "Y" : "N", 0, 0, 0, 0);
	return true;
}

bool CWorldStreamDlg::AddCompilerMessage(const char* pszIssue, const char* pszObject, uint32 nSourceID, uint32 nSeverity)
{
	SCompilerItem* pItem = new SCompilerItem(nSeverity, pszObject, pszIssue, nSourceID);
	if(!pItem)
		return false;

	int nItem = m_CompilerList.InsertItem(LVIF_TEXT | LVIF_IMAGE | LVIF_PARAM, m_CompilerList.GetItemCount(), s_pszSeverities[nSeverity], 0, 0, nSeverity - 1, (LPARAM)pItem);
	if(nItem == -1)
		return false;

	m_CompilerList.SetItem(nItem, 1, LVIF_TEXT, pszObject, 0, 0, 0, 0);
	m_CompilerList.SetItem(nItem, 2, LVIF_TEXT, pszIssue, 0, 0, 0, 0);
	return true;
}

void CWorldStreamDlg::OnChangeRegion(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	int nItem = m_RegionList.GetNextItem(-1, LVNI_SELECTED);
	if(nItem != -1)
	{
		SRegionItem* pItem = (SRegionItem*)m_RegionList.GetItemData(nItem);
		if(pItem)
			SetRegionData(pItem);
	}
}

void CWorldStreamDlg::OnActivateRegion(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	int nItem = m_RegionList.GetNextItem(-1, LVNI_SELECTED);
	if(nItem != -1)
	{
		SRegionItem* pItem = (SRegionItem*)m_RegionList.GetItemData(nItem);
		if(pItem)
			SelectObject(pItem->m_pRegion->m_nSourceID);
	}
}

void CWorldStreamDlg::OnSortRegions(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	ClearRegionSort(&m_RegionList, m_nRegionSort);

	NMLISTVIEW* pNMListView = (NMLISTVIEW*)pNMHDR;

	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	m_RegionList.GetHeaderCtrl()->GetItem(pNMListView->iSubItem, &Item);

	switch(pNMListView->iSubItem)
	{
	case 0:
		if(m_nRegionSort == 1)
		{
			m_nRegionSort = 2;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nRegionSort = 1;
			Item.fmt |= HDF_SORTUP;
		}
		break;

	case 1:
		if(m_nRegionSort == 3)
		{
			m_nRegionSort = 4;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nRegionSort = 3;
			Item.fmt |= HDF_SORTUP;
		}
		break;

	case 2:
		if(m_nRegionSort == 5)
		{
			m_nRegionSort = 6;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nRegionSort = 5;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	}

	m_RegionList.SortItems(SortRegionList, m_nRegionSort);
	m_RegionList.GetHeaderCtrl()->SetItem(pNMListView->iSubItem, &Item);
}

void CWorldStreamDlg::OnDeleteRegion(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	NMLISTVIEW* pNMListView = (NMLISTVIEW*)pNMHDR;
	SRegionItem* pItem = (SRegionItem*)m_RegionList.GetItemData(pNMListView->iItem);
	if(pItem)
		delete pItem;
}

void CWorldStreamDlg::OnActivateLink(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	int nItem = m_LinkList.GetNextItem(-1, LVNI_SELECTED);
	if(nItem != -1)
	{
		SLinkItem* pItem = (SLinkItem*)m_LinkList.GetItemData(nItem);
		if(pItem)
			SelectObject(pItem->m_pLink->m_nSourceID);
	}
}

void CWorldStreamDlg::OnSortLinks(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	ClearRegionSort(&m_LinkList, m_nLinkSort);

	NMLISTVIEW* pNMListView = (NMLISTVIEW*)pNMHDR;

	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	m_LinkList.GetHeaderCtrl()->GetItem(pNMListView->iSubItem, &Item);

	switch(pNMListView->iSubItem)
	{
	case 0:
		if(m_nLinkSort == 1)
		{
			m_nLinkSort = 2;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nLinkSort = 1;
			Item.fmt |= HDF_SORTUP;
		}
		break;

	case 1:
		if(m_nLinkSort == 3)
		{
			m_nLinkSort = 4;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nLinkSort = 3;
			Item.fmt |= HDF_SORTUP;
		}
		break;

	case 2:
		if(m_nLinkSort == 5)
		{
			m_nLinkSort = 6;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nLinkSort = 5;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	}

	m_LinkList.SortItems(SortRegionList, m_nLinkSort);
	m_LinkList.GetHeaderCtrl()->SetItem(pNMListView->iSubItem, &Item);
}

void CWorldStreamDlg::OnDeleteLink(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	NMLISTVIEW* pNMListView = (NMLISTVIEW*)pNMHDR;
	SLinkItem* pItem = (SLinkItem*)m_LinkList.GetItemData(pNMListView->iItem);
	if(pItem)
		delete pItem;
}

void CWorldStreamDlg::OnSortResources(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	ClearResourceSort(&m_ResourceList, m_nResourceSort);

	NMLISTVIEW* pNMListView = (NMLISTVIEW*)pNMHDR;

	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	m_ResourceList.GetHeaderCtrl()->GetItem(pNMListView->iSubItem, &Item);

	switch(pNMListView->iSubItem)
	{
	case 0:
		if(m_nResourceSort == 1)
		{
			m_nResourceSort = 2;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nResourceSort = 1;
			Item.fmt |= HDF_SORTUP;
		}
		break;

	case 1:
		if(m_nResourceSort == 3)
		{
			m_nResourceSort = 4;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nResourceSort = 3;
			Item.fmt |= HDF_SORTUP;
		}
		break;

	case 2:
		if(m_nResourceSort == 5)
		{
			m_nResourceSort = 6;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nResourceSort = 5;
			Item.fmt |= HDF_SORTUP;
		}
		break;

	case 3:
		if(m_nResourceSort == 7)
		{
			m_nResourceSort = 8;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nResourceSort = 7;
			Item.fmt |= HDF_SORTUP;
		}
		break;

	case 4:
		if(m_nResourceSort == 9)
		{
			m_nResourceSort = 10;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nResourceSort = 9;
			Item.fmt |= HDF_SORTUP;
		}
		break;

	case 5:
		if(m_nResourceSort == 11)
		{
			m_nResourceSort = 12;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nResourceSort = 11;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	}

	m_ResourceList.SortItems(SortResourceList, m_nResourceSort);
	m_ResourceList.GetHeaderCtrl()->SetItem(pNMListView->iSubItem, &Item);
}

void CWorldStreamDlg::OnActivateResource(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	POSITION Pos = m_ResourceList.GetFirstSelectedItemPosition();
	if(Pos)
	{
		int nItem = m_ResourceList.GetNextSelectedItem(Pos);
		CString sFilename = m_ResourceList.GetItemText(nItem, 0);
		GetProjectBar()->EditFile(sFilename);
	}
}

void CWorldStreamDlg::OnDeleteResource(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	NMLISTVIEW* pNMListView = (NMLISTVIEW*)pNMHDR;
	SResourceItem* pItem = (SResourceItem*)m_ResourceList.GetItemData(pNMListView->iItem);
	if(pItem)
		delete pItem;
}

void CWorldStreamDlg::OnChangeFilter()
{
	UpdateResources();
}

void CWorldStreamDlg::OnSortCompiler(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	ClearCompilerSort(&m_CompilerList, m_nCompilerSort);

	NMLISTVIEW* pNMListView = (NMLISTVIEW*)pNMHDR;

	HDITEM Item = { 0 };
	Item.mask = HDI_FORMAT;
	m_CompilerList.GetHeaderCtrl()->GetItem(pNMListView->iSubItem, &Item);

	switch(pNMListView->iSubItem)
	{
	case 0:
		if(m_nCompilerSort == 1)
		{
			m_nCompilerSort = 2;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nCompilerSort = 1;
			Item.fmt |= HDF_SORTUP;
		}
		break;

	case 1:
		if(m_nCompilerSort == 3)
		{
			m_nCompilerSort = 4;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nCompilerSort = 3;
			Item.fmt |= HDF_SORTUP;
		}
		break;

	case 2:
		if(m_nCompilerSort == 5)
		{
			m_nCompilerSort = 6;
			Item.fmt |= HDF_SORTDOWN;
		}
		else
		{
			m_nCompilerSort = 5;
			Item.fmt |= HDF_SORTUP;
		}
		break;
	}

	m_CompilerList.SortItems(SortCompilerList, m_nCompilerSort);
	m_CompilerList.GetHeaderCtrl()->SetItem(pNMListView->iSubItem, &Item);
}

void CWorldStreamDlg::OnDeleteCompiler(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	NMLISTVIEW* pNMListView = (NMLISTVIEW*)pNMHDR;
	SCompilerItem* pItem = (SCompilerItem*)m_CompilerList.GetItemData(pNMListView->iItem);
	if(pItem)
		delete pItem;
}

void CWorldStreamDlg::OnActivateCompiler(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	int nItem = m_CompilerList.GetNextItem(-1, LVNI_SELECTED);
	if(nItem != -1)
	{
		SCompilerItem* pItem = (SCompilerItem*)m_CompilerList.GetItemData(nItem);
		if(pItem)
			SelectObject(pItem->m_nSourceID);
	}
}

void CWorldStreamDlg::OnButtonSelect()
{
	int nItem = m_CompilerList.GetNextItem(-1, LVNI_SELECTED);
	if(nItem != -1)
	{
		SCompilerItem* pItem = (SCompilerItem*)m_CompilerList.GetItemData(nItem);
		if(pItem)
			SelectObject(pItem->m_nSourceID);
	}
}

//the first column has only the icon, its size does not change
void CWorldStreamDlg::OnBeginTrack(NMHDR* pNMHDR, LRESULT* pResult)
{
	*pResult = 0;

	if((m_RegionList.GetHeaderCtrl() && (pNMHDR->hwndFrom == m_RegionList.GetHeaderCtrl()->GetSafeHwnd())) ||
		(m_LinkList.GetHeaderCtrl() && (pNMHDR->hwndFrom == m_LinkList.GetHeaderCtrl()->GetSafeHwnd())) ||
		(m_CompilerList.GetHeaderCtrl() && (pNMHDR->hwndFrom == m_CompilerList.GetHeaderCtrl()->GetSafeHwnd())))
	{
		if(((NMHEADER*)pNMHDR)->iItem == 0)
			*pResult = TRUE;
	}
}

void CWorldStreamDlg::OnDestroy()
{
	Save();
	CDialog::OnDestroy();
}

void CWorldStreamDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	UpdateLayout(cx, cy);
}

void CWorldStreamDlg::OnSizing(UINT nSide, LPRECT pRect)
{
	CDialog::OnSizing(nSide, pRect);

	switch(nSide)
	{
	case WMSZ_LEFT:
		pRect->left = LTMIN(pRect->right - MIN_WIDTH, pRect->left);
		break;

	case WMSZ_RIGHT:
		pRect->right = LTMAX(pRect->left + MIN_WIDTH, pRect->right);
		break;

	case WMSZ_TOP:
		pRect->top = LTMIN(pRect->bottom - MIN_HEIGHT, pRect->top);
		break;

	case WMSZ_TOPLEFT:
		pRect->top = LTMIN(pRect->bottom - MIN_HEIGHT, pRect->top);
		pRect->left = LTMIN(pRect->right - MIN_WIDTH, pRect->left);
		break;

	case WMSZ_TOPRIGHT:
		pRect->top = LTMIN(pRect->bottom - MIN_HEIGHT, pRect->top);
		pRect->right = LTMAX(pRect->left + MIN_WIDTH, pRect->right);
		break;

	case WMSZ_BOTTOM:
		pRect->bottom = LTMAX(pRect->top + MIN_HEIGHT, pRect->bottom);
		break;

	case WMSZ_BOTTOMLEFT:
		pRect->left = LTMIN(pRect->right - MIN_WIDTH, pRect->left);
		pRect->bottom = LTMAX(pRect->top + MIN_HEIGHT, pRect->bottom);
		break;

	case WMSZ_BOTTOMRIGHT:
		pRect->right = LTMAX(pRect->left + MIN_WIDTH, pRect->right);
		pRect->bottom = LTMAX(pRect->top + MIN_HEIGHT, pRect->bottom);
		break;
	}
}

void CWorldStreamDlg::UpdateLayout(int cx, int cy)
{
	CRect rcClient(14, 14, cx - 14, cy - 14);

	if(::IsWindow(m_SizeGrip.GetSafeHwnd()))
	{
		CRect rcGrip;
		m_SizeGrip.GetWindowRect(&rcGrip);
		m_SizeGrip.SetWindowPos(NULL, cx - rcGrip.Width(), cy - rcGrip.Height(), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
		m_SizeGrip.ShowWindow(IsZoomed() ? SW_HIDE : SW_SHOW);
	}

	//the regions are above the links and the information, the compiler is at the bottom
	CRect rcCompiler = rcClient;
	rcCompiler.top = rcCompiler.bottom - 146;

	CRect rcInfo = rcClient;
	rcInfo.bottom = rcCompiler.top - 12;
	rcInfo.top = rcInfo.bottom - 106;

	CRect rcRegions = rcClient;
	rcRegions.bottom = rcInfo.top - 12;

	LayoutRegions(rcRegions);
	LayoutInfo(rcInfo);
	LayoutCompiler(rcCompiler);
}

void CWorldStreamDlg::LayoutRegions(const CRect& rcArea)
{
	int nWidth = rcArea.Width() / 3;

	if(::IsWindow(m_RegionTitle.GetSafeHwnd()))
	{
		m_RegionTitle.SetWindowPos(NULL, rcArea.left, rcArea.top, nWidth - 6, 16, SWP_NOZORDER);
		m_RegionTitle.Invalidate();
	}

	if(::IsWindow(m_RegionList.GetSafeHwnd()))
		m_RegionList.SetWindowPos(NULL, rcArea.left, rcArea.top + 22, nWidth - 6, rcArea.Height() - 22, SWP_NOZORDER);

	if(::IsWindow(m_ResourceTitle.GetSafeHwnd()))
	{
		m_ResourceTitle.SetWindowPos(NULL, rcArea.left + nWidth + 3, rcArea.top, nWidth * 2 - 6, 16, SWP_NOZORDER);
		m_ResourceTitle.Invalidate();
	}

	if(::IsWindow(m_FilterLabel.GetSafeHwnd()))
		m_FilterLabel.SetWindowPos(NULL, rcArea.left + nWidth + 3, rcArea.top + 26, 0, 0, SWP_NOSIZE | SWP_NOZORDER);

	if(::IsWindow(m_FilterCombo.GetSafeHwnd()))
	{
		CRect rcControl;
		m_FilterCombo.GetWindowRect(&rcControl);
		m_FilterCombo.SetWindowPos(NULL, rcArea.left + nWidth + 43, rcArea.top + 22, nWidth * 2 - 46, rcControl.Height(), SWP_NOZORDER);
	}

	if(::IsWindow(m_ResourceList.GetSafeHwnd()))
		m_ResourceList.SetWindowPos(NULL, rcArea.left + nWidth + 3, rcArea.top + 48, nWidth * 2 - 6, rcArea.Height() - 48, SWP_NOZORDER);
}

void CWorldStreamDlg::LayoutInfo(const CRect& rcArea)
{
	UINT nLabels[] = { IDC_STREAM_RESOURCE_SIZE_LABEL, IDC_STREAM_MAXIMUM_SIZE_LABEL, IDC_STREAM_LARGEST_LINKED_LABEL, IDC_STREAM_CONVEX_REGIONS_LABEL };
	UINT nValues[] = { IDC_STREAM_RESOURCE_SIZE, IDC_STREAM_MAXIMUM_SIZE, IDC_STREAM_LARGEST_LINKED, IDC_STREAM_CONVEX_REGIONS };
	UINT nIcons[] = { IDC_STREAM_RESOURCE_SIZE_ICON, IDC_STREAM_MAXIMUM_SIZE_ICON, IDC_STREAM_LARGEST_LINKED_ICON, IDC_STREAM_CONVEX_REGIONS_ICON };
	UINT nLimitLabels[] = { IDC_STREAM_MAXIMUM_LINKED_LABEL, IDC_STREAM_MAXIMUM_GLOBAL_LABEL, IDC_STREAM_TOTAL_RESOURCES_LABEL };
	UINT nLimitValues[] = { IDC_STREAM_MAXIMUM_LINKED, IDC_STREAM_MAXIMUM_GLOBAL, IDC_STREAM_TOTAL_RESOURCES };

	int nWidth = rcArea.Width() / 3;

	if(::IsWindow(m_LinkTitle.GetSafeHwnd()))
	{
		m_LinkTitle.SetWindowPos(NULL, rcArea.left, rcArea.top, nWidth - 6, 16, SWP_NOZORDER);
		m_LinkTitle.Invalidate();
	}

	if(::IsWindow(m_LinkList.GetSafeHwnd()))
		m_LinkList.SetWindowPos(NULL, rcArea.left, rcArea.top + 22, nWidth - 6, rcArea.Height() - 22, SWP_NOZORDER);

	if(::IsWindow(m_InfoTitle.GetSafeHwnd()))
	{
		m_InfoTitle.SetWindowPos(NULL, rcArea.left + nWidth + 3, rcArea.top, nWidth - 6, 16, SWP_NOZORDER);
		m_InfoTitle.Invalidate();
	}

	if(::IsWindow(m_LimitTitle.GetSafeHwnd()))
	{
		m_LimitTitle.SetWindowPos(NULL, rcArea.left + nWidth * 2 + 5, rcArea.top, nWidth - 6, 16, SWP_NOZORDER);
		m_LimitTitle.Invalidate();
	}

	for(uint32 nIcon = 0; nIcon < LTARRAYSIZE(nIcons); nIcon++)
	{
		CWnd* pWnd = GetDlgItem(nIcons[nIcon]);
		if(pWnd && ::IsWindow(pWnd->GetSafeHwnd()))
			pWnd->SetWindowPos(NULL, rcArea.left + nWidth + 6, rcArea.top + nIcon * LINE_HEIGHT + 21, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}

	for(uint32 nLabel = 0; nLabel < LTARRAYSIZE(nLabels); nLabel++)
	{
		CWnd* pWnd = GetDlgItem(nLabels[nLabel]);
		if(pWnd && ::IsWindow(pWnd->GetSafeHwnd()))
			pWnd->SetWindowPos(NULL, rcArea.left + nWidth + 28, rcArea.top + nLabel * LINE_HEIGHT + 23, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}

	for(uint32 nValue = 0; nValue < LTARRAYSIZE(nValues); nValue++)
	{
		CWnd* pWnd = GetDlgItem(nValues[nValue]);
		if(pWnd && ::IsWindow(pWnd->GetSafeHwnd()))
			pWnd->SetWindowPos(NULL, rcArea.left + nWidth * 2 - 73, rcArea.top + nValue * LINE_HEIGHT + 23, 70, 13, SWP_NOZORDER);
	}

	for(uint32 nLimitLabel = 0; nLimitLabel < LTARRAYSIZE(nLimitLabels); nLimitLabel++)
	{
		CWnd* pWnd = GetDlgItem(nLimitLabels[nLimitLabel]);
		if(pWnd && ::IsWindow(pWnd->GetSafeHwnd()))
			pWnd->SetWindowPos(NULL, rcArea.left + nWidth * 2 + 6, rcArea.top + nLimitLabel * LINE_HEIGHT + 23, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}

	for(uint32 nLimitValue = 0; nLimitValue < LTARRAYSIZE(nLimitValues); nLimitValue++)
	{
		CWnd* pWnd = GetDlgItem(nLimitValues[nLimitValue]);
		if(pWnd && ::IsWindow(pWnd->GetSafeHwnd()))
			pWnd->SetWindowPos(NULL, rcArea.right - 73, rcArea.top + nLimitValue * LINE_HEIGHT + 23, 70, 13, SWP_NOZORDER);
	}
}

void CWorldStreamDlg::LayoutCompiler(const CRect& rcArea)
{
	UINT nLabels[] = { IDC_STREAM_ERRORS_LABEL, IDC_STREAM_WARNINGS_LABEL };
	UINT nValues[] = { IDC_STREAM_ERRORS, IDC_STREAM_WARNINGS };
	UINT nIcons[] = { IDC_STREAM_ERROR_ICON, IDC_STREAM_WARNING_ICON };

	if(::IsWindow(m_CompilerTitle.GetSafeHwnd()))
	{
		m_CompilerTitle.SetWindowPos(NULL, rcArea.left, rcArea.top, rcArea.Width(), 16, SWP_NOZORDER);
		m_CompilerTitle.Invalidate();
	}

	if(::IsWindow(m_CompilerList.GetSafeHwnd()))
		m_CompilerList.SetWindowPos(NULL, rcArea.left, rcArea.top + 22, rcArea.Width(), rcArea.Height() - 60, SWP_NOZORDER);

	if(::IsWindow(m_RebuildButton.GetSafeHwnd()))
	{
		CRect rcControl;
		m_RebuildButton.GetWindowRect(&rcControl);
		m_RebuildButton.SetWindowPos(NULL, rcArea.right - rcControl.Width(), rcArea.bottom - rcControl.Height(), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}

	if(::IsWindow(m_SelectButton.GetSafeHwnd()))
	{
		CRect rcControl;
		m_SelectButton.GetWindowRect(&rcControl);
		m_SelectButton.SetWindowPos(NULL, rcArea.right - rcControl.Width() * 2 - 12, rcArea.bottom - rcControl.Height(), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}

	if(::IsWindow(m_SpreadsheetButton.GetSafeHwnd()))
	{
		CRect rcControl;
		m_SpreadsheetButton.GetWindowRect(&rcControl);
		m_SpreadsheetButton.SetWindowPos(NULL, rcArea.right - rcControl.Width() * 2 - 24, rcArea.bottom - rcControl.Height(), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}

	if(::IsWindow(m_StatusText.GetSafeHwnd()))
		m_StatusText.SetWindowPos(NULL, rcArea.left + 120, rcArea.bottom - 14, 0, 0, SWP_NOSIZE | SWP_NOZORDER);

	for(uint32 nIcon = 0; nIcon < LTARRAYSIZE(nIcons); nIcon++)
	{
		CWnd* pWnd = GetDlgItem(nIcons[nIcon]);
		if(pWnd && ::IsWindow(pWnd->GetSafeHwnd()))
			pWnd->SetWindowPos(NULL, rcArea.left, rcArea.bottom + nIcon * LINE_HEIGHT - 35, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	}

	for(uint32 nLabel = 0; nLabel < LTARRAYSIZE(nLabels); nLabel++)
	{
		CWnd* pWnd = GetDlgItem(nLabels[nLabel]);
		if(pWnd && ::IsWindow(pWnd->GetSafeHwnd()))
			pWnd->SetWindowPos(NULL, rcArea.left + 22, rcArea.bottom + nLabel * LINE_HEIGHT - 33, 50, 13, SWP_NOZORDER);
	}

	for(uint32 nValue = 0; nValue < LTARRAYSIZE(nValues); nValue++)
	{
		CWnd* pWnd = GetDlgItem(nValues[nValue]);
		if(pWnd && ::IsWindow(pWnd->GetSafeHwnd()))
			pWnd->SetWindowPos(NULL, rcArea.left + 80, rcArea.bottom + nValue * LINE_HEIGHT - 33, 30, 13, SWP_NOZORDER);
	}
}

void CWorldStreamDlg::ClearRegionSort(CListCtrl* pList, uint32 nSort)
{
	HDITEM Item = { HDI_FORMAT };

	switch(nSort)
	{
	case 1:
	case 2:
		pList->GetHeaderCtrl()->GetItem(0, &Item);
		Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
		pList->GetHeaderCtrl()->SetItem(0, &Item);
		break;

	case 3:
	case 4:
		pList->GetHeaderCtrl()->GetItem(1, &Item);
		Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
		pList->GetHeaderCtrl()->SetItem(1, &Item);
		break;

	case 5:
	case 6:
		pList->GetHeaderCtrl()->GetItem(2, &Item);
		Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
		pList->GetHeaderCtrl()->SetItem(2, &Item);
		break;
	}
}




























































int CALLBACK CWorldStreamDlg::SortRegionList(LPARAM lParam1, LPARAM lParam2, LPARAM lSort)
{
	SRegionItem* pStream1 = (SRegionItem*)lParam1;
	SRegionItem* pStream2 = (SRegionItem*)lParam2;
	LTASSERT(pStream1, "CWorldStreamDlg::SortRegionList");
	LTASSERT(pStream2, "CWorldStreamDlg::SortRegionList");

	if(!pStream1 || !pStream2)
		return 0;

	switch(lSort)
	{
	case 1:
		return pStream1->m_nSeverity - pStream2->m_nSeverity;
	case 2:
		return pStream2->m_nSeverity - pStream1->m_nSeverity;

	case 3:
		return LTStrICmp(pStream1->m_sName, pStream2->m_sName);
	case 4:
		return LTStrICmp(pStream2->m_sName, pStream1->m_sName);

	case 5:
		if(pStream1->m_nSize == pStream2->m_nSize)
			return 0;
		return (pStream1->m_nSize > pStream2->m_nSize) ? 1 : -1;
	case 6:
		if(pStream1->m_nSize == pStream2->m_nSize)
			return 0;
		return (pStream1->m_nSize < pStream2->m_nSize) ? 1 : -1;
	}

	return 0;
}

void CWorldStreamDlg::ClearResourceSort(CListCtrl* pList, uint32 nSort)
{
	HDITEM Item = { HDI_FORMAT };

	uint32 nColumn;
	switch(nSort)
	{
	case 3:
	case 4:
		nColumn = 1;
		break;

	case 5:
	case 6:
		nColumn = 2;
		break;

	case 7:
	case 8:
		nColumn = 3;
		break;

	case 9:
	case 10:
		nColumn = 4;
		break;

	case 11:
	case 12:
		nColumn = 5;
		break;

	default:
		nColumn = 0;
		break;
	}

	pList->GetHeaderCtrl()->GetItem(nColumn, &Item);
	Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
	pList->GetHeaderCtrl()->SetItem(nColumn, &Item);
}
int CALLBACK CWorldStreamDlg::SortResourceList(LPARAM lParam1, LPARAM lParam2, LPARAM lSort)
{
	SResourceItem* pResource1 = (SResourceItem*)lParam1;
	SResourceItem* pResource2 = (SResourceItem*)lParam2;
	LTASSERT(pResource1, "CWorldStreamDlg::SortResourceList");
	LTASSERT(pResource2, "CWorldStreamDlg::SortResourceList");

	if(!pResource1 || !pResource2)
		return 0;

	switch(lSort)
	{
	case 1:
		return LTStrICmp(pResource1->m_sName, pResource2->m_sName);
	case 2:
		return LTStrICmp(pResource2->m_sName, pResource1->m_sName);

	case 3:
		return pResource1->m_nSize - pResource2->m_nSize;
	case 4:
		return pResource2->m_nSize - pResource1->m_nSize;

	case 5:
		return pResource1->m_nGeometryRefs - pResource2->m_nGeometryRefs;
	case 6:
		return pResource2->m_nGeometryRefs - pResource1->m_nGeometryRefs;

	case 7:
		return pResource1->m_nAssetListRefs - pResource2->m_nAssetListRefs;
	case 8:
		return pResource2->m_nAssetListRefs - pResource1->m_nAssetListRefs;

	case 9:
		return pResource1->m_nObjectRefs - pResource2->m_nObjectRefs;
	case 10:
		return pResource2->m_nObjectRefs - pResource1->m_nObjectRefs;

	case 11:
		return pResource1->m_bPromoted - pResource2->m_bPromoted;
	case 12:
		return pResource2->m_bPromoted - pResource1->m_bPromoted;
	}

	return 0;
}

void CWorldStreamDlg::ClearCompilerSort(CListCtrl* pList, uint32 nSort)
{
	HDITEM Item = { HDI_FORMAT };

	switch(nSort)
	{
	case 1:
	case 2:
		pList->GetHeaderCtrl()->GetItem(0, &Item);
		Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
		pList->GetHeaderCtrl()->SetItem(0, &Item);
		break;

	case 3:
	case 4:
		pList->GetHeaderCtrl()->GetItem(1, &Item);
		Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
		pList->GetHeaderCtrl()->SetItem(1, &Item);
		break;

	case 5:
	case 6:
		pList->GetHeaderCtrl()->GetItem(2, &Item);
		Item.fmt &= ~(HDF_SORTUP | HDF_SORTDOWN);
		pList->GetHeaderCtrl()->SetItem(2, &Item);
		break;
	}
}
int CALLBACK CWorldStreamDlg::SortCompilerList(LPARAM lParam1, LPARAM lParam2, LPARAM lSort)
{
	SCompilerItem* pStream1 = (SCompilerItem*)lParam1;
	SCompilerItem* pStream2 = (SCompilerItem*)lParam2;
	LTASSERT(pStream1, "CWorldStreamDlg::SortCompilerList");
	LTASSERT(pStream2, "CWorldStreamDlg::SortCompilerList");

	if(!pStream1 || !pStream2)
		return 0;

	switch(lSort)
	{
	case 1:
		return pStream1->m_nSeverity - pStream2->m_nSeverity;
	case 2:
		return pStream2->m_nSeverity - pStream1->m_nSeverity;

	case 3:
	case 4:
		return LTStrICmp(pStream1->m_sObject, pStream2->m_sObject);

	case 5:
	case 6:
		return LTStrICmp(pStream1->m_sIssue, pStream2->m_sIssue);
	}
	return 0;
}
void CWorldStreamDlg::Load()
{
	CWinApp* pApp = AfxGetApp();
	if(!pApp)
	{
		LTASSERT(pApp, "CWorldStreamDlg::Load");
		return;
	}

	CRect rcWindow;
	GetWindowRect(&rcWindow);

	rcWindow.left	= pApp->GetProfileInt(REGISTRY_SECTION, "Window.Left", rcWindow.left);
	rcWindow.right	= pApp->GetProfileInt(REGISTRY_SECTION, "Window.Right", rcWindow.right);
	rcWindow.top	= pApp->GetProfileInt(REGISTRY_SECTION, "Window.Top", rcWindow.top);
	rcWindow.bottom	= pApp->GetProfileInt(REGISTRY_SECTION, "Window.Bottom", rcWindow.bottom);
	SetWindowPos(NULL, rcWindow.left, rcWindow.top, rcWindow.Width(), rcWindow.Height(), SWP_NOZORDER);

	if(pApp->GetProfileInt(REGISTRY_SECTION, "Zoomed", 0))
		ShowWindow(SW_SHOWMAXIMIZED);

	uint32 nColumn;
	uint32 nNumColumns;
	nNumColumns = m_RegionList.GetHeaderCtrl()->GetItemCount();
	for(nColumn = 1; nColumn < nNumColumns; nColumn++)
	{
		CString sEntry;
		sEntry.Format("RegionsList.%d", nColumn);
		m_RegionList.SetColumnWidth(nColumn, pApp->GetProfileInt(REGISTRY_SECTION, sEntry, m_RegionList.GetColumnWidth(nColumn)));
	}
	m_RegionList.SetColumnWidth(0, 20);

	nNumColumns = m_LinkList.GetHeaderCtrl()->GetItemCount();
	for(nColumn = 1; nColumn < nNumColumns; nColumn++)
	{
		CString sEntry;
		sEntry.Format("LinksList.%d", nColumn);
		m_LinkList.SetColumnWidth(nColumn, pApp->GetProfileInt(REGISTRY_SECTION, sEntry, m_LinkList.GetColumnWidth(nColumn)));
	}
	m_LinkList.SetColumnWidth(0, 20);

	nNumColumns = m_ResourceList.GetHeaderCtrl()->GetItemCount();
	for(nColumn = 0; nColumn < nNumColumns; nColumn++)
	{
		CString sEntry;
		sEntry.Format("ResourcesList.%d", nColumn);
		m_ResourceList.SetColumnWidth(nColumn, pApp->GetProfileInt(REGISTRY_SECTION, sEntry, m_ResourceList.GetColumnWidth(nColumn)));
	}

	nNumColumns = m_CompilerList.GetHeaderCtrl()->GetItemCount();
	for(nColumn = 1; nColumn < nNumColumns; nColumn++)
	{
		CString sEntry;
		sEntry.Format("CompilerList.%d", nColumn);
		m_CompilerList.SetColumnWidth(nColumn, pApp->GetProfileInt(REGISTRY_SECTION, sEntry, m_CompilerList.GetColumnWidth(nColumn)));
	}
	m_CompilerList.SetColumnWidth(0, 20);
}














void CWorldStreamDlg::Save()
{
	CWinApp* pApp = AfxGetApp();
	if(!pApp)
	{
		LTASSERT(pApp, "CWorldStreamDlg::Save");
		return;
	}

	CRect rcWindow;
	GetWindowRect(&rcWindow);

	if(!IsZoomed() && !IsIconic())
	{
		pApp->WriteProfileInt(REGISTRY_SECTION, "Window.Left", rcWindow.left);
		pApp->WriteProfileInt(REGISTRY_SECTION, "Window.Right", rcWindow.right);
		pApp->WriteProfileInt(REGISTRY_SECTION, "Window.Top", rcWindow.top);
		pApp->WriteProfileInt(REGISTRY_SECTION, "Window.Bottom", rcWindow.bottom);
	}

	if(!IsIconic())
		pApp->WriteProfileInt(REGISTRY_SECTION, "Zoomed", IsZoomed() == TRUE);

	uint32 nColumn;
	uint32 nNumColumns;
	nNumColumns = m_RegionList.GetHeaderCtrl()->GetItemCount();
	for(nColumn = 0; nColumn < nNumColumns; nColumn++)
	{
		CString sEntry;
		sEntry.Format("RegionsList.%d", nColumn);
		pApp->WriteProfileInt(REGISTRY_SECTION, sEntry, m_RegionList.GetColumnWidth(nColumn));
	}

	nNumColumns = m_LinkList.GetHeaderCtrl()->GetItemCount();
	for(nColumn = 0; nColumn < nNumColumns; nColumn++)
	{
		CString sEntry;
		sEntry.Format("LinksList.%d", nColumn);
		pApp->WriteProfileInt(REGISTRY_SECTION, sEntry, m_LinkList.GetColumnWidth(nColumn));
	}

	nNumColumns = m_ResourceList.GetHeaderCtrl()->GetItemCount();
	for(nColumn = 0; nColumn < nNumColumns; nColumn++)
	{
		CString sEntry;
		sEntry.Format("ResourcesList.%d", nColumn);
		pApp->WriteProfileInt(REGISTRY_SECTION, sEntry, m_ResourceList.GetColumnWidth(nColumn));
	}

	nNumColumns = m_CompilerList.GetHeaderCtrl()->GetItemCount();
	for(nColumn = 0; nColumn < nNumColumns; nColumn++)
	{
		CString sEntry;
		sEntry.Format("CompilerList.%d", nColumn);
		pApp->WriteProfileInt(REGISTRY_SECTION, sEntry, m_CompilerList.GetColumnWidth(nColumn));
	}
}
