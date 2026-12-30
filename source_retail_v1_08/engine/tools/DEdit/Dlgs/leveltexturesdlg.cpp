#include "bdefs.h"
#include "leveltexturesdlg.h"
#include "mpframemgr.h"
#include "simplesplitter.h"
#include "resource.h"
#include "edithelpers.h"
#include "editprojectmgr.h"
#include "texture.h"
#include "ddsfile.h"
#include "deditmaterialinstancemgr.h"
#include "regiondoc.h"
#include "worldnode.h"
#include "ProjectBar.h"
#include "iltinstream.h"

#include <fstream>
#include <iostream>

extern ILTInStream* OpenInFile(const char* pszFilename);

#define IMAGE_SIZE			32

//----------------------------------------------------------------------------
// CLevelTexturesDlg


BEGIN_MESSAGE_MAP (CLevelTexturesDlg, CMPFrameDialog)
	ON_BN_CLICKED(IDC_BUTTON_SELECT_BRUSHES, OnButtonSelectBrushes)	
	ON_BN_CLICKED(IDC_BUTTON_UPDATE, OnButtonUpdate)	
	ON_BN_CLICKED(IDC_BUTTON_SAVE, OnButtonSave)
	ON_BN_CLICKED(IDC_BUTTON_OPTIONS, OnButtonOptions)
	ON_BN_CLICKED(IDC_RADIO_SHOW_TEXTURES, OnDisplayChange)
	ON_BN_CLICKED(IDC_RADIO_SHOW_MATERIALS, OnDisplayChange)

	ON_NOTIFY(LVN_COLUMNCLICK, IDC_LIST_TEXTURE_INFO, OnSortItems)
	ON_NOTIFY(LVN_ITEMACTIVATE, IDC_LIST_TEXTURE_INFO, OnActivateItem)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_TEXTURE_INFO, OnSelectionChange)

END_MESSAGE_MAP()

//arranges the controls
bool CLevelTexturesDlg::CreateLayout()
{
	RECT rcClient;
	GetClientRect(&rcClient);

	CMPFrameContainer* pRoot = NULL;
	if(!CMPFrameMgr::GetSingleton().CreateContainer(NULL, this, rcClient, CMPFrameLayout::eLayout_Border, &pRoot))
		return false;

	m_pContainer = pRoot;
	m_pContainer->SetMargins(11, 11, 11, 11);

	m_SizeGrip.Create(WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | SBS_SIZEBOXBOTTOMRIGHTALIGN | SBS_SIZEGRIP,
						CRect(0, 0, GetSystemMetrics(SM_CXHTHUMB), GetSystemMetrics(SM_CYVTHUMB)), m_pContainer, 100);

	//the list is above the statistics
	CMPFrameSplitContainer* pSplit = NULL;
	if(!CMPFrameMgr::GetSingleton().CreateSplitContainer(m_pContainer, pRoot, rcClient, CMPFrameLayout::eLayout_Border, CMPFrameLayout::eLayout_Border,
														SSS_HORZ | SSS_NOEDGE | SSS_TRACKSOLID, 0, &pSplit))
		return false;

	CMPFrameContainer* pTop = pSplit->GetContainerA();
	pTop->SetMargins(0, 0, 0, 0);
	pTop->AddControl(new CMPFrameControlWnd(m_TextureList.GetSafeHwnd()));

	CMPFrameContainer* pPanel = pSplit->GetContainerB();
	pPanel->SetMargins(0, 0, 0, 0);

	CMPFrameContainer* pBottom = pPanel;
	if(!CMPFrameMgr::GetSingleton().CreateContainer(m_pContainer, pBottom, rcClient, CMPFrameLayout::eLayout_Border, &pPanel))
		return false;

	pPanel->SetMargins(0, 0, 0, 0);
	pPanel->AddControl(new CMPFrameControlWnd(m_StatsList.GetSafeHwnd()));
	pBottom->AddControl(pPanel);
	pPanel = pBottom;
	((CMPFrameLayoutBorder*)pPanel->GetLayout())->SetPosition(pPanel->GetNumControls() - 1, CMPFrameLayoutBorder::ePosition_Center);

	//the buttons are on the right side of the statistics
	pBottom = pPanel;
	if(!CMPFrameMgr::GetSingleton().CreateContainer(m_pContainer, pBottom, rcClient, CMPFrameLayout::eLayout_Absolute, &pPanel))
		return false;

	pPanel->SetMargins(10, 0, 0, 4);
	pPanel->AddControl(new CMPFrameControlWnd(GetDlgItem(IDC_BUTTON_UPDATE)->GetSafeHwnd()));
	pPanel->AddControl(new CMPFrameControlWnd(GetDlgItem(IDC_BUTTON_SELECT_BRUSHES)->GetSafeHwnd()));
	pPanel->AddControl(new CMPFrameControlWnd(GetDlgItem(IDC_RADIO_SHOW_TEXTURES)->GetSafeHwnd()));
	pPanel->AddControl(new CMPFrameControlWnd(GetDlgItem(IDC_RADIO_SHOW_MATERIALS)->GetSafeHwnd()));
	pPanel->AddControl(new CMPFrameControlWnd(GetDlgItem(IDC_BUTTON_SAVE)->GetSafeHwnd()));
	pPanel->AddControl(new CMPFrameControlWnd(GetDlgItem(IDC_BUTTON_OPTIONS)->GetSafeHwnd()));
	pBottom->AddControl(pPanel);
	pPanel = pBottom;
	((CMPFrameLayoutBorder*)pPanel->GetLayout())->SetPosition(pPanel->GetNumControls() - 1, CMPFrameLayoutBorder::ePosition_Right);

	pRoot->AddControl(pSplit);

	int cx = rcClient.right - rcClient.left;
	int cy = rcClient.bottom - rcClient.top;

	//the grip is in the lower right corner
	if(::IsWindow(m_SizeGrip.GetSafeHwnd()))
	{
		RECT rcGrip;
		m_SizeGrip.GetWindowRect(&rcGrip);
		m_SizeGrip.SetWindowPos(NULL, cx - (rcGrip.right - rcGrip.left), cy - (rcGrip.bottom - rcGrip.top), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
		m_SizeGrip.ShowWindow(IsZoomed() ? SW_HIDE : SW_SHOW);
	}

	if(m_pContainer)
		m_pContainer->SetRect(CRect(0, 0, cx, cy));

	CMPFrameMgr::GetSingleton().Load(m_pContainer, this, "CLevelTexturesDlg");
	return true;
}

void CLevelTexturesDlg::SaveLayout()
{
	CMPFrameMgr::GetSingleton().Save(m_pContainer, this, "CLevelTexturesDlg");
}

void CLevelTexturesDlg::DoDataExchange(CDataExchange* pDX)
{
	CMPFrameDialog::DoDataExchange(pDX);

	DDX_Control(pDX, IDC_LIST_TEXTURE_INFO, m_TextureList);
	DDX_Control(pDX, IDC_LIST_TEXTURE_STATS, m_StatsList);
	DDX_Control(pDX, IDC_BUTTON_SELECT_BRUSHES, m_SelectBrushes);
	DDX_Control(pDX, IDC_RADIO_SHOW_TEXTURES, m_TexturesRadio);
	DDX_Control(pDX, IDC_RADIO_SHOW_MATERIALS, m_MaterialsRadio);
}

CLevelTexturesDlg::CLevelTexturesDlg() :	
	CMPFrameDialog(IDD_LEVEL_TEXTURES, NULL),
	m_nNumControlColumns(0),
	m_bShowTextures(true),
	m_pIconBitmap(NULL),
	m_bIgnoreFrozen(false),
	m_bIgnoreHidden(false)
{
	InitColumns();
}

CLevelTexturesDlg::~CLevelTexturesDlg()
{
	//free up the bitmap
	delete m_pIconBitmap;
}



//---------------------------------------------------------------------------------------
// User Interface
//
// Functions for handling the user interface of the dialog
//
//---------------------------------------------------------------------------------------


//this will initialize all the columns
void CLevelTexturesDlg::InitColumns()
{
	m_TextureColumns[COL_TEXTURE].Init("Texture", false, 200);
	m_TextureColumns[COL_WIDTH].Init("Width", true, 50);
	m_TextureColumns[COL_HEIGHT].Init("Height", true, 50);
	m_TextureColumns[COL_MEMORY].Init("Memory", true, 50);
	m_TextureColumns[COL_UNCOMPRESSEDMEMORY].Init("Uncompressed Memory", true, 90);
	m_TextureColumns[COL_REFCOUNT].Init("Uses", true, 40);
	m_TextureColumns[COL_MIPMAPS].Init("MipMaps", true, 50);
	m_TextureColumns[COL_FORMAT].Init("Format", true, 70);
	m_TextureColumns[COL_TEXTURETYPE].Init("Texture Type", true, 80);

	m_MaterialColumns[COL_MATERIAL].Init("Material", false, 200);
	m_MaterialColumns[COL_MATERIAL_WIDTH].Init("Width", true, 50);
	m_MaterialColumns[COL_MATERIAL_HEIGHT].Init("Height", true, 50);
	m_MaterialColumns[COL_MATERIAL_MEMORY].Init("Memory", true, 50);
	m_MaterialColumns[COL_MATERIAL_UNCOMPRESSEDMEMORY].Init("Uncompressed Memory", true, 90);
	m_MaterialColumns[COL_MATERIAL_REFCOUNT].Init("Uses", true, 40);
	m_MaterialColumns[COL_MATERIAL_SHADER].Init("Shader", true, 200);
}

//standard button handlers
void CLevelTexturesDlg::OnOK()
{
	//don't call the base OK....
	ShowWindow(SW_HIDE);
}

void CLevelTexturesDlg::OnCancel()
{
	//don't call the base cancel, but hide ourselves...
	ShowWindow(SW_HIDE);
}

//handle initialization and loading of icons
BOOL CLevelTexturesDlg::OnInitDialog()
{
	if(!CMPFrameDialog::OnInitDialog())
		return FALSE;

	//make it so the user can select any part of that row. Makes it much easier to use
	m_TextureList.SetExtendedStyle( LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES );
	m_StatsList.SetExtendedStyle( LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES );

	//update the enabled status
	UpdateEnabled();

	//setup the icon list
	m_IconList.Create(IMAGE_SIZE,IMAGE_SIZE,ILC_COLOR24,1,1);
	m_IconList.SetBkColor(RGB(0,128,128));
	m_IconList.Add(AfxGetApp()->LoadIcon(IDI_TEXTURE_TAB_ICON));
	m_TextureList.SetImageList(&m_IconList, LVSIL_SMALL);

	//add our columns to the stat list
	m_StatsList.InsertColumn(0, "Stat", LVCFMT_LEFT, 250);
	m_StatsList.InsertColumn(1, "Value", LVCFMT_LEFT, 75);

	m_TexturesRadio.SetCheck(m_bShowTextures);

	return TRUE;
}

//determines the number of items selected
uint32 CLevelTexturesDlg::GetNumSelected()
{
	return (uint32)m_TextureList.GetSelectedCount();
}

//handles updating the various controls
void CLevelTexturesDlg::UpdateEnabled()
{
	//get the number of items selected in the list
	DWORD nNumSelected = GetNumSelected();

	m_SelectBrushes.EnableWindow(nNumSelected > 0);
}

//handle when the selection changes
void CLevelTexturesDlg::OnSelectionChange(NMHDR* pmnh, LRESULT* pResult)
{
	//see if this is actually a change
	NMLISTVIEW* pLVHdr = (NMLISTVIEW*)pmnh;

	if(pLVHdr->uChanged & LVIF_STATE)
	{
		UpdateEnabled();
	}
}

//removes the items from the list of the stats
void CLevelTexturesDlg::ClearStatsList()
{
	GetStatsList()->DeleteAllItems();
}

//removes the items and the columns from the list
void CLevelTexturesDlg::ClearTextureList()
{
	GetTextureList()->DeleteAllItems();

	//remove all the columns
	for(int32 nCol = m_nNumControlColumns - 1; nCol >= 0; nCol--)
	{
		m_TextureList.DeleteColumn(nCol);
	}
	m_nNumControlColumns = 0;
}

//clears out the old lists and controls
void CLevelTexturesDlg::ClearTextureInfo()
{
	ClearStatsList();
	ClearTextureList();

	//reset all the counts
	memset(m_nTexSizeRefCount, 0, sizeof(m_nTexSizeRefCount));
	memset(m_nCompressionRefCount, 0, sizeof(m_nCompressionRefCount));

	m_nTotalMemory = 0;
	m_nTotalUncompressedMemory = 0;

	m_Textures.SetSize(0);
	m_Materials.SetSize(0);
}

//finds a texture that is already in the list
CLevelTexturesDlg::STexture* CLevelTexturesDlg::FindTexture(const char* pszFile)
{
	for(uint32 nCurrTex = 0; nCurrTex < m_Textures.GetSize(); nCurrTex++)
	{
		if(m_Textures[nCurrTex].m_sFilename.CompareNoCase(pszFile) == 0)
			return &m_Textures[nCurrTex];
	}

	return NULL;
}

//adds a texture to the list
void CLevelTexturesDlg::AddTexture(const char* pszTextureName)
{
	if(!pszTextureName || !pszTextureName[0])
		return;

	//first off see if this is already in the list, if so, all we need to do is increment the ref
	//count
	STexture* pTexture = FindTexture(pszTextureName);
	if(pTexture)
	{
		pTexture->m_nRefCount++;
		return;
	}

	//no match, we need to add the new texture
	AddNewTexture(pszTextureName);
}

//adds the material of a polygon and its textures to the lists
void CLevelTexturesDlg::AddMaterial(CEditPoly* pPoly)
{
	if(!pPoly || !pPoly->GetMaterial() || !pPoly->GetMaterial()[0])
		return;

	CDEditMaterialInstance* pInstance = CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInstance(pPoly->GetMaterialFile());
	if(pInstance)
	{
		for(uint32 nPass = 0; nPass < pInstance->GetNumPasses(); nPass++)
		{
			for(uint32 nTexture = 0; nTexture < pInstance->GetNumTextures(nPass); nTexture++)
			{
				DFileIdent* pIdent = pInstance->GetTexture(nPass, nTexture);
				if(pIdent)
					AddTexture(pIdent->m_Filename);
			}
		}
	}

	const char* pszMaterial = pPoly->GetMaterial();
	for(uint32 nCurrMaterial = 0; nCurrMaterial < m_Materials.GetSize(); nCurrMaterial++)
	{
		if(LTStrIEquals(m_Materials[nCurrMaterial].m_sFilename, pszMaterial))
		{
			m_Materials[nCurrMaterial].m_nRefCount++;
			return;
		}
	}

	AddNewMaterial(pszMaterial, pInstance);
}

//collects the information of a node and its children
void CLevelTexturesDlg::BuildTextureInfoR(const CWorldNode* pNode)
{
	if(!pNode)
		return;

	if(!(m_bIgnoreFrozen && pNode->IsFlagSet(NODEFLAG_FROZEN)) && !(m_bIgnoreHidden && pNode->IsFlagSet(NODEFLAG_HIDDEN)))
	{
		//see if this is a brush
		if(pNode->GetType() == Node_Brush)
		{
			//this is a brush, add its texture info
			CEditBrush* pBrush = (CEditBrush*)pNode;

			for(uint32 nCurrPoly = 0; nCurrPoly < pBrush->m_Polies.GetSize(); nCurrPoly++)
			{
				AddMaterial(pBrush->m_Polies[nCurrPoly]);
			}
		}
		else if(pNode->GetType() == Node_PrefabRef)
		{
			//this is a prefab, recurse into its tree
			if(((CPrefabRef*)pNode)->GetPrefabTree())
				BuildTextureInfoR(((CPrefabRef*)pNode)->GetPrefabTree());
		}
	}

	//now we need to recurse into the children of this node
	GPOS Pos;
	for( Pos = const_cast<CWorldNode*>(pNode)->m_Children; Pos; )
	{
		CWorldNode* pChild = pNode->m_Children.GetNext(Pos);
		BuildTextureInfoR(pChild);
	}
}


//handle the button for saving the list to a csv
void CLevelTexturesDlg::OnButtonSave()
{
	//alright, first prompt for a filename
	CFileDialog Dlg(FALSE, ".csv", NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, "CSV Files(*.csv)|*.csv|All Files(*.*)|*.*||");

	if(Dlg.DoModal() != IDOK)
		return;

	std::ofstream OutFile(Dlg.GetPathName());
	if(!OutFile.good())
	{
		CString sError;
		sError.Format("Error opening file %s for writing", Dlg.GetPathName());
		MessageBox(sError, "Error opening file", MB_ICONEXCLAMATION | MB_OK);
		return;
	}

	const CLevelTexturesColumn* pColumns = m_TextureColumns;
	uint32 nNumColumns = NUM_TEXTURE_COLS;
	if(!m_bShowTextures)
	{
		pColumns = m_MaterialColumns;
		nNumColumns = NUM_MATERIAL_COLS;
	}

	//save out the header
	uint32 nCurrCol;
	for(nCurrCol = 0; nCurrCol < nNumColumns; nCurrCol++)
	{
		if(pColumns[nCurrCol].m_nColID != 0xFFFFFFFF)
			OutFile << (const char*)pColumns[nCurrCol].m_sName << ", ";
	}
	OutFile << std::endl;

	//now we need to save out each row and each field
	uint32 nCurrItem;
	for(nCurrItem = 0; nCurrItem < m_TextureList.GetItemCount(); nCurrItem++)
	{
		for(nCurrCol = 0; nCurrCol < nNumColumns; nCurrCol++)
		{
			if(pColumns[nCurrCol].m_nColID != 0xFFFFFFFF)
				OutFile << (const char*)m_TextureList.GetItemText(nCurrItem, pColumns[nCurrCol].m_nColID) << ", ";
		}
		OutFile << std::endl;
	}

	//now save out the stats
	OutFile << std::endl;
	OutFile << "Stat, Value" << std::endl;

	for(nCurrItem = 0; nCurrItem < m_StatsList.GetItemCount(); nCurrItem++)
	{
		for(nCurrCol = 0; nCurrCol < 2; nCurrCol++)
		{
			OutFile << (const char*)m_StatsList.GetItemText(nCurrItem, nCurrCol) << ", ";
		}
		OutFile << std::endl;
	}

	//and we are done...	
}

//remembers the widths of the columns
void CLevelTexturesDlg::StoreColumnWidths(CLevelTexturesColumn* pColumns, uint32 nNumColumns)
{
	for(uint32 nCurrCol = 0; nCurrCol < nNumColumns; nCurrCol++)
	{
		if(pColumns[nCurrCol].m_nColID != 0xFFFFFFFF)
			pColumns[nCurrCol].m_nWidth = m_TextureList.GetColumnWidth(pColumns[nCurrCol].m_nColID);
	}
}

void CLevelTexturesDlg::StoreColumnWidths()
{
	if(m_bShowTextures)
		StoreColumnWidths(m_TextureColumns, NUM_TEXTURE_COLS);
	else
		StoreColumnWidths(m_MaterialColumns, NUM_MATERIAL_COLS);
}

//this replaces the columns of the list
void CLevelTexturesDlg::InsertColumns(CLevelTexturesColumn* pColumns, uint32 nNumColumns)
{
	ClearTextureList();

	for(uint32 nCurrCol = 0; nCurrCol < nNumColumns; nCurrCol++)
	{
		if(pColumns[nCurrCol].m_bEnabled)
		{
			pColumns[nCurrCol].m_nColID = m_TextureList.InsertColumn(m_nNumControlColumns, pColumns[nCurrCol].m_sName, LVCFMT_LEFT, pColumns[nCurrCol].m_nWidth);
			m_nNumControlColumns++;
		}
		else
		{
			pColumns[nCurrCol].m_nColID = 0xFFFFFFFF;
		}
	}
}

//display the textures
void CLevelTexturesDlg::ShowTextures()
{
	InsertColumns(m_TextureColumns, NUM_TEXTURE_COLS);

	for(uint32 nCurrTex = 0; nCurrTex < m_Textures.GetSize(); nCurrTex++)
	{
		STexture* pTexture = &m_Textures[nCurrTex];

		//add the actual item to the table
		uint32 nItem = m_TextureList.InsertItem(0, pTexture->m_sFilename);
		m_TextureList.SetItemData(nItem, (DWORD)pTexture);

		//put its data into the appropriate fields
		AddTableData(nItem, m_TextureColumns[COL_WIDTH], pTexture->m_nWidth);
		AddTableData(nItem, m_TextureColumns[COL_HEIGHT], pTexture->m_nHeight);
		AddTableData(nItem, m_TextureColumns[COL_MEMORY], pTexture->m_nMemory / 1024);
		AddTableData(nItem, m_TextureColumns[COL_UNCOMPRESSEDMEMORY], pTexture->m_nUncompressedMemory / 1024);
		AddTableData(nItem, m_TextureColumns[COL_REFCOUNT], pTexture->m_nRefCount);
		AddTableData(nItem, m_TextureColumns[COL_MIPMAPS], pTexture->m_nMipMaps);
		AddTableData(nItem, m_TextureColumns[COL_FORMAT], pTexture->m_sFormat);
		AddTableData(nItem, m_TextureColumns[COL_TEXTURETYPE], pTexture->m_sTextureType);
	}

	UpdateIcons();
	UpdateEnabled();
}

//display the materials
void CLevelTexturesDlg::ShowMaterials()
{
	InsertColumns(m_MaterialColumns, NUM_MATERIAL_COLS);

	for(uint32 nCurrMaterial = 0; nCurrMaterial < m_Materials.GetSize(); nCurrMaterial++)
	{
		SMaterial* pMaterial = &m_Materials[nCurrMaterial];

		//add the actual item to the table
		uint32 nItem = m_TextureList.InsertItem(0, pMaterial->m_sFilename);
		m_TextureList.SetItemData(nItem, (DWORD)pMaterial);

		//put its data into the appropriate fields
		AddTableData(nItem, m_MaterialColumns[COL_MATERIAL_WIDTH], pMaterial->m_fWidth);
		AddTableData(nItem, m_MaterialColumns[COL_MATERIAL_HEIGHT], pMaterial->m_fHeight);
		AddTableData(nItem, m_MaterialColumns[COL_MATERIAL_MEMORY], pMaterial->m_nMemory / 1024);
		AddTableData(nItem, m_MaterialColumns[COL_MATERIAL_UNCOMPRESSEDMEMORY], pMaterial->m_nUncompressedMemory / 1024);
		AddTableData(nItem, m_MaterialColumns[COL_MATERIAL_REFCOUNT], pMaterial->m_nRefCount);
		AddTableData(nItem, m_MaterialColumns[COL_MATERIAL_SHADER], pMaterial->m_sShader);
	}

	UpdateIcons();
	UpdateEnabled();
}

//handle the buttons for the kind of the list
void CLevelTexturesDlg::OnDisplayChange()
{
	bool bShowTextures = !m_MaterialsRadio.GetCheck();
	if(bShowTextures == m_bShowTextures)
		return;

	StoreColumnWidths();
	m_bShowTextures = bShowTextures;

	if(bShowTextures)
		ShowTextures();
	else
		ShowMaterials();
}

//handle the button for updating the texture list
void CLevelTexturesDlg::OnButtonUpdate()
{
	//get the active document
	CRegionDoc* pDoc = ::GetActiveRegionDoc();

	//Bail if we aren't setup with an active level
	if(pDoc == NULL)
	{
		MessageBox("Unable to update level textures since no level is open", "Error updating textures", MB_ICONEXCLAMATION | MB_OK);
		return;
	}

	StoreColumnWidths();

	//out with the old
	ClearTextureInfo();

	//now we need to run through the level and accumulate the new texture info
	BuildTextureInfoR(pDoc->GetRegion()->GetRootNode());

	FillStatsList();

	if(m_bShowTextures)
		ShowTextures();
	else
		ShowMaterials();
}

//This will add a new texture to the list loaded from the specified file
bool CLevelTexturesDlg::AddNewTexture(const char* pszFile)
{
	STexture NewTexture;

	//fill out the standard fields
	NewTexture.m_sFilename = pszFile;
	NewTexture.m_nRefCount = 1;

	//first off, we need to load up this texture to get all of its information
	CString sFilename = GetProject()->m_BaseProjectDir + "\\" + NewTexture.m_sFilename;

	//try and open up the file
	ILTInStream* pStream = OpenInFile(sFilename);
	if(!pStream)
		return false;

	CTexPixelFormat Format;
	uint32 nWidth, nHeight, nNumFaces, nMipMaps;
	ETextureType eType;
	if(!ReadDDSInfo(pStream, &nWidth, &nHeight, &nNumFaces, &nMipMaps, &Format, &eType))
	{
		pStream->Release();
		return false;
	}

	//free up the stream
	pStream->Release();

	//figure out the compression type
	switch(Format.m_eType)
	{
	case eTexPixel_DXT1:
		NewTexture.m_sFormat = "DXT1";
		m_nCompressionRefCount[COMPRESSION_DXT1]++;
		break;
	case eTexPixel_DXT3:
		NewTexture.m_sFormat = "DXT3";
		m_nCompressionRefCount[COMPRESSION_DXT3]++;
		break;
	case eTexPixel_DXT5:
		NewTexture.m_sFormat = "DXT5";
		m_nCompressionRefCount[COMPRESSION_DXT5]++;
		break;
	default:
		NewTexture.m_sFormat.Format("A%dR%dG%dB%d", Format.m_nBitCount[eTexChannel_Alpha], Format.m_nBitCount[eTexChannel_Red], Format.m_nBitCount[eTexChannel_Green], Format.m_nBitCount[eTexChannel_Blue]);
		m_nCompressionRefCount[COMPRESSION_NONE]++;
		break;
	};

	switch(eType)
	{
	case eTexture_2D:
		NewTexture.m_sTextureType = "Texture";
		break;
	case eTexture_CubeMap:
		NewTexture.m_sTextureType = "Cube Map";
		break;
	case eTexture_Volume:
		NewTexture.m_sTextureType = "Volume";
		break;
	default:
		NewTexture.m_sTextureType = "Unknown";
		break;
	}

	NewTexture.m_nMemory = 0;
	NewTexture.m_nUncompressedMemory = 0;
	NewTexture.m_nMipMaps = nMipMaps;

	CTexPixelFormat Uncompressed;
	uint32 nMipWidth = nWidth;
	uint32 nMipHeight = nHeight;
	uint32 nMipFaces = nNumFaces;
	for(uint32 nCurrMip = 0; nCurrMip < nMipMaps; nCurrMip++)
	{
		NewTexture.m_nMemory += Format.CalcImageSize(nMipWidth, nMipHeight) * nMipFaces;
		NewTexture.m_nUncompressedMemory += Uncompressed.CalcImageSize(nMipWidth, nMipHeight) * nMipFaces;

		nMipWidth = LTMAX(1, nMipWidth >> 1);
		nMipHeight = LTMAX(1, nMipHeight >> 1);
		if(eType == eTexture_Volume)
			nMipFaces = LTMAX(1, nMipFaces >> 1);
	}

	//increment our size reference counter as well
	m_nTexSizeRefCount[TextureSizeToIndex(nWidth)][TextureSizeToIndex(nHeight)]++;

	//keep our other counts up to date..
	m_nTotalMemory += NewTexture.m_nMemory;
	m_nTotalUncompressedMemory += NewTexture.m_nUncompressedMemory;

	NewTexture.m_nWidth = nWidth;
	NewTexture.m_nHeight = nHeight;

	//now add this texture
	m_Textures.Append(NewTexture);

	return true;
}

//This will add a new material, its textures must be in the list
bool CLevelTexturesDlg::AddNewMaterial(const char* pszFile, CDEditMaterialInstance* pInstance)
{
	const char* pszShader = "Invalid Material";
	uint32 nMemory = 0;
	uint32 nUncompressedMemory = 0;
	float fWidth = 0.0f;
	float fHeight = 0.0f;

	if(pInstance)
	{
		for(uint32 nPass = 0; nPass < pInstance->GetNumPasses(); nPass++)
		{
			for(uint32 nTexture = 0; nTexture < pInstance->GetNumTextures(nPass); nTexture++)
			{
				DFileIdent* pIdent = pInstance->GetTexture(nPass, nTexture);
				if(pIdent)
				{
					STexture* pTexture = FindTexture(pIdent->m_Filename);
					if(pTexture)
					{
						nMemory += pTexture->m_nMemory;
						nUncompressedMemory += pTexture->m_nUncompressedMemory;
					}
				}
			}
		}

		pszShader = pInstance->GetMaterialName();
		fWidth = pInstance->m_fDefaultWidth;
		fHeight = pInstance->m_fDefaultHeight;
	}

	SMaterial NewMaterial;
	NewMaterial.m_sFilename = pszFile;
	NewMaterial.m_nMemory = nMemory;
	NewMaterial.m_nUncompressedMemory = nUncompressedMemory;
	NewMaterial.m_nRefCount = 1;
	NewMaterial.m_sShader = pszShader;
	NewMaterial.m_fWidth = fWidth;
	NewMaterial.m_fHeight = fHeight;
	m_Materials.Append(NewMaterial);

	return true;
}

//recursively selects brushes matching the selected texture
void CLevelTexturesDlg::SelectTextureBrushesR(CEditRegion* pRegion, const CWorldNode* pNode, const CWorldNode* pSelectNode, const char* pszTex)
{
	if(!pNode)
		return;

	if(!(m_bIgnoreFrozen && pNode->IsFlagSet(NODEFLAG_FROZEN)) && !(m_bIgnoreHidden && pNode->IsFlagSet(NODEFLAG_HIDDEN)))
	{
		//see if this is a brush
		if(pNode->GetType() == Node_Brush)
		{
			CEditBrush* pBrush = (CEditBrush*)pNode;

			for(uint32 nCurrPoly = 0; nCurrPoly < pBrush->m_Polies.GetSize(); nCurrPoly++)
			{
				CDEditMaterialInstance* pInstance = CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInstance(pBrush->m_Polies[nCurrPoly]->GetMaterialFile());
				if(!pInstance)
					continue;

				bool bFound = false;
				for(uint32 nPass = 0; (nPass < pInstance->GetNumPasses()) && !bFound; nPass++)
				{
					for(uint32 nTexture = 0; nTexture < pInstance->GetNumTextures(nPass); nTexture++)
					{
						DFileIdent* pIdent = pInstance->GetTexture(nPass, nTexture);
						if(pIdent && LTStrIEquals(pIdent->m_Filename, pszTex))
						{
							//we have a match
							pRegion->SelectNode(const_cast<CWorldNode*>(pSelectNode ? pSelectNode : pNode));
							bFound = true;
							break;
						}
					}
				}

				if(bFound)
					break;
			}
		}
		else if(pNode->GetType() == Node_PrefabRef)
		{
			//this is a prefab, recurse into its tree
			if(((CPrefabRef*)pNode)->GetPrefabTree())
				SelectTextureBrushesR(pRegion, ((CPrefabRef*)pNode)->GetPrefabTree(), pSelectNode ? pSelectNode : pNode, pszTex);
		}
	}

	//now we need to recurse into the children of this node
	GPOS Pos;
	for( Pos = const_cast<CWorldNode*>(pNode)->m_Children; Pos; )
	{
		CWorldNode* pChild = pNode->m_Children.GetNext(Pos);
		SelectTextureBrushesR(pRegion, pChild, pSelectNode, pszTex);
	}
}

//recursively selects brushes matching the selected material
void CLevelTexturesDlg::SelectMaterialBrushesR(CEditRegion* pRegion, const CWorldNode* pNode, const CWorldNode* pSelectNode, const char* pszMaterial)
{
	if(!pNode)
		return;

	if(!(m_bIgnoreFrozen && pNode->IsFlagSet(NODEFLAG_FROZEN)) && !(m_bIgnoreHidden && pNode->IsFlagSet(NODEFLAG_HIDDEN)))
	{
		//see if this is a brush
		if(pNode->GetType() == Node_Brush)
		{
			CEditBrush* pBrush = (CEditBrush*)pNode;

			for(uint32 nCurrPoly = 0; nCurrPoly < pBrush->m_Polies.GetSize(); nCurrPoly++)
			{
				if(LTStrIEquals(pBrush->m_Polies[nCurrPoly]->GetMaterial(), pszMaterial))
				{
					//we have a match
					pRegion->SelectNode(const_cast<CWorldNode*>(pSelectNode ? pSelectNode : pNode));
					break;
				}
			}
		}
		else if(pNode->GetType() == Node_PrefabRef)
		{
			//this is a prefab, recurse into its tree
			if(((CPrefabRef*)pNode)->GetPrefabTree())
				SelectMaterialBrushesR(pRegion, ((CPrefabRef*)pNode)->GetPrefabTree(), pSelectNode ? pSelectNode : pNode, pszMaterial);
		}
	}

	//now we need to recurse into the children of this node
	GPOS Pos;
	for( Pos = const_cast<CWorldNode*>(pNode)->m_Children; Pos; )
	{
		CWorldNode* pChild = pNode->m_Children.GetNext(Pos);
		SelectMaterialBrushesR(pRegion, pChild, pSelectNode, pszMaterial);
	}
}

//handle the button for selecting the brushes
void CLevelTexturesDlg::OnButtonSelectBrushes()
{
	//get the active document
	CRegionDoc* pDoc = ::GetActiveRegionDoc();

	if(!pDoc)
	{
		MessageBox("Unable to select brushes since no level is open", "Error updating textures", MB_ICONEXCLAMATION | MB_OK);
		return;
	}

	//get the current selection
	int nSel = m_TextureList.GetSelectionMark();

	if(nSel == -1)
		return;

	//remove any old selections
	pDoc->GetRegion()->ClearSelections();

	//now select the selected texture
	if(m_bShowTextures)
	{
		STexture* pTex = (STexture*)m_TextureList.GetItemData(nSel);
		SelectTextureBrushesR(pDoc->GetRegion(), pDoc->GetRegion()->GetRootNode(), NULL, pTex->m_sFilename);
	}
	else
	{
		SMaterial* pMaterial = (SMaterial*)m_TextureList.GetItemData(nSel);
		SelectMaterialBrushesR(pDoc->GetRegion(), pDoc->GetRegion()->GetRootNode(), NULL, pMaterial->m_sFilename);
	}

	//make the change show up
	pDoc->UpdateSelectionBox();
}

//given a texture size it will convert it into an index into the count array
uint32 CLevelTexturesDlg::TextureSizeToIndex(uint32 nTexSize)
{
	if(nTexSize == 0)
		return 0;

	//find out the highest bit of the texture
	uint32 nCount	= 1;

	while((1<<nCount) < nTexSize)
	{
		nCount++;
	}

	if(nCount < MIN_TEXTURE_SIZE_BITS)
		return 0;

	if(nCount > MAX_TEXTURE_SIZE_BITS)
		return NUM_TEXTURE_SIZES - 1;

	return nCount - MIN_TEXTURE_SIZE_BITS;
}

void CLevelTexturesDlg::UpdateIcons()
{
	CClientDC	dcScreen(this);
	CDC			dcMem;
	CTexture	*pTexture;
	CBitmap		*pOldBitmap;

	CWaitCursor WaitCursor;

	m_IconList.SetImageCount(0);  // Empty list out

	dcMem.CreateCompatibleDC(&dcScreen);
	SetStretchBltMode( dcMem.m_hDC, COLORONCOLOR );

	CDC dcPicture;
	dcPicture.CreateCompatibleDC(&dcMem);
	SetStretchBltMode( dcPicture.m_hDC, COLORONCOLOR );

	//clear out the old bitmap
	delete m_pIconBitmap;
	m_pIconBitmap = new CBitmap;

	if(m_pIconBitmap == NULL)
		return;

	//get the number of items in the list
	uint32 nNumItems = m_TextureList.GetItemCount();

	//create the bitmap we will be using
	if (!m_pIconBitmap->CreateCompatibleBitmap(&dcScreen, IMAGE_SIZE * nNumItems, IMAGE_SIZE))  
		return;

	pOldBitmap = dcMem.SelectObject(m_pIconBitmap);

	//run through and add our images to it
	uint32 nCurrTex;
	for (nCurrTex = 0; nCurrTex < nNumItems; nCurrTex++)
	{
		//we have a texture, add it to the image list
		DFileIdent* pIdent = NULL;
		if(m_bShowTextures)
		{
			STexture* pInfo = (STexture*)m_TextureList.GetItemData(nCurrTex);
			dfm_GetFileIdentifier(GetFileMgr(), pInfo->m_sFilename, &pIdent);
		}
		else
		{
			SMaterial* pInfo = (SMaterial*)m_TextureList.GetItemData(nCurrTex);
			CDEditMaterialInstance* pInstance = CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInstance(pInfo->m_sFilename);
			if(!pInstance)
				continue;

			pIdent = pInstance->GetPreviewTexture();
		}
		
		pTexture = dib_GetDibTexture(pIdent);

		if (pTexture != NULL)  
			pTexture->m_pDib->Blt(dcMem.m_hDC, 0 + IMAGE_SIZE * nCurrTex, 0, IMAGE_SIZE, IMAGE_SIZE);
	}


	dcMem.SelectObject(pOldBitmap);

	m_IconList.Add(m_pIconBitmap, RGB(0,0,0));

	for (nCurrTex = 0; nCurrTex < nNumItems; nCurrTex++)
		m_TextureList.SetItem( nCurrTex, 0, LVIF_IMAGE, NULL, nCurrTex, 0, 0, 0 );
}

//handle the button for editing the options
void CLevelTexturesDlg::OnButtonOptions()
{
	StoreColumnWidths();

	CLevelTexturesColumn* pColumns;
	uint32 nNumColumns;
	if(m_bShowTextures)
	{
		pColumns = m_TextureColumns;
		nNumColumns = NUM_TEXTURE_COLS;
	}
	else
	{
		pColumns = m_MaterialColumns;
		nNumColumns = NUM_MATERIAL_COLS;
	}

	CLevelTexturesOptionsDlg Dlg(pColumns, nNumColumns, m_bIgnoreFrozen, m_bIgnoreHidden);
	if(Dlg.DoModal() == IDOK)
	{
		// Note: this displays the textures even if the list of materials was active
		ShowTextures();

		m_bIgnoreFrozen = Dlg.m_bIgnoreFrozen;
		m_bIgnoreHidden = Dlg.m_bIgnoreHidden;
	}
}

void CLevelTexturesDlg::AddTableData(uint32 nItem, const CLevelTexturesColumn& Column, const char* pszData)
{
	//see if the column is even enabled
	if(!Column.m_bEnabled)
		return;

	//alright it is, add it
	m_TextureList.SetItemText(nItem, Column.m_nColID, pszData);
}

void CLevelTexturesDlg::AddTableData(uint32 nItem, const CLevelTexturesColumn& Column, uint32 nData)
{
	CString sFormat;
	sFormat.Format("%d", nData);
	AddTableData(nItem, Column, sFormat);
}

void CLevelTexturesDlg::AddTableData(uint32 nItem, const CLevelTexturesColumn& Column, float fData)
{
	CString sFormat;
	sFormat.Format("%.2f", fData);
	AddTableData(nItem, Column, sFormat);
}

//fills out the stats list
void CLevelTexturesDlg::FillStatsList()
{
	//clear out any old data
	ClearStatsList();

	//add in our stats
	AddStat("Num Materials", m_Materials.GetSize());
	AddStat("Num Textures", m_Textures.GetSize());
	AddStat("Total Memory (k)", m_nTotalMemory / 1024);
	AddStat("Total Uncompressed Memory (k)", m_nTotalUncompressedMemory / 1024);
	AddStat("Uncompressed Textures", m_nCompressionRefCount[COMPRESSION_NONE]);
	AddStat("DXT1 Compressed Textures", m_nCompressionRefCount[COMPRESSION_DXT1]);
	AddStat("DXT3 Compressed Textures", m_nCompressionRefCount[COMPRESSION_DXT3]);
	AddStat("DXT5 Compressed Textures", m_nCompressionRefCount[COMPRESSION_DXT5]);
	
	CString sFormat;
	for(uint32 x = 0; x < NUM_TEXTURE_SIZES; x++)
	{
		for(uint32 y = 0; y < NUM_TEXTURE_SIZES; y++)
		{
			if(m_nTexSizeRefCount[x][y])
			{
				sFormat.Format("%dx%d Textures", (1<<(x + MIN_TEXTURE_SIZE_BITS)), (1<<(y + MIN_TEXTURE_SIZE_BITS)));
				AddStat(sFormat, m_nTexSizeRefCount[x][y]);
			}
		}
	}
}

void CLevelTexturesDlg::AddStat(const char* pszName, uint32 nVal)
{
	CString sFormat;
	sFormat.Format("%d", nVal);

	int nItem = m_StatsList.InsertItem(m_StatsList.GetItemCount(), pszName);
	m_StatsList.SetItemText(nItem, 1, sFormat);
}

int CALLBACK CLevelTexturesDlg::SortTextureList(LPARAM lParam1, LPARAM lParam2, LPARAM nCol)
{
	STexture* pTex1 = (STexture*)lParam1;
	STexture* pTex2 = (STexture*)lParam2;

	//see what we are sorting upon
	switch(nCol)
	{
	case COL_WIDTH:					return pTex2->m_nWidth - pTex1->m_nWidth;	
	case COL_HEIGHT:				return pTex2->m_nHeight - pTex1->m_nHeight;	
	case COL_REFCOUNT:				return pTex2->m_nRefCount - pTex1->m_nRefCount;	
	case COL_MEMORY:				return pTex2->m_nMemory - pTex1->m_nMemory;	
	case COL_UNCOMPRESSEDMEMORY:	return pTex2->m_nUncompressedMemory - pTex1->m_nUncompressedMemory;
	case COL_MIPMAPS:				return pTex2->m_nMipMaps - pTex1->m_nMipMaps;	
	case COL_FORMAT:				return LTStrCmp(pTex1->m_sFormat, pTex2->m_sFormat);
	case COL_TEXTURETYPE:			return LTStrCmp(pTex1->m_sTextureType, pTex2->m_sTextureType);
	default:						return LTStrCmp(pTex1->m_sFilename, pTex2->m_sFilename);
	}

	return 0;
}

int CALLBACK CLevelTexturesDlg::SortMaterialList(LPARAM lParam1, LPARAM lParam2, LPARAM nCol)
{
	SMaterial* pMaterial1 = (SMaterial*)lParam1;
	SMaterial* pMaterial2 = (SMaterial*)lParam2;

	//see what we are sorting upon
	switch(nCol)
	{
	case COL_MATERIAL_WIDTH:				return (int)(pMaterial2->m_fWidth - pMaterial1->m_fWidth);
	case COL_MATERIAL_HEIGHT:				return (int)(pMaterial2->m_fHeight - pMaterial1->m_fHeight);
	case COL_MATERIAL_REFCOUNT:				return pMaterial2->m_nRefCount - pMaterial1->m_nRefCount;
	case COL_MATERIAL_MEMORY:				return pMaterial2->m_nMemory - pMaterial1->m_nMemory;
	case COL_MATERIAL_UNCOMPRESSEDMEMORY:	return pMaterial2->m_nUncompressedMemory - pMaterial1->m_nUncompressedMemory;
	case COL_MATERIAL_SHADER:				return LTStrCmp(pMaterial1->m_sShader, pMaterial2->m_sShader);
	default:								return LTStrCmp(pMaterial1->m_sFilename, pMaterial2->m_sFilename);
	}

	return 0;
}

//handle a column click on the texture list
void CLevelTexturesDlg::OnSortItems(NMHDR * pNotifyStruct, LRESULT * pResult)
{
	LPNMLISTVIEW pnmv = (LPNMLISTVIEW)pNotifyStruct; 

	//figure out which column was clicked
	DWORD nCol = pnmv->iSubItem;

	//map that column to one of ours, and sort the list based upon that column
	if(m_bShowTextures)
	{
		uint32 nOurCol = NUM_TEXTURE_COLS;		//default to an invalid one (invalid means filename)
		for(uint32 nCurrCol = 0; nCurrCol < NUM_TEXTURE_COLS; nCurrCol++)
		{
			if(m_TextureColumns[nCurrCol].m_nColID == nCol)
			{
				nOurCol = nCurrCol;
				break;
			}
		}

		m_TextureList.SortItems(SortTextureList, nOurCol);
	}
	else
	{
		uint32 nOurCol = NUM_MATERIAL_COLS;
		for(uint32 nCurrCol = 0; nCurrCol < NUM_MATERIAL_COLS; nCurrCol++)
		{
			if(m_MaterialColumns[nCurrCol].m_nColID == nCol)
			{
				nOurCol = nCurrCol;
				break;
			}
		}

		m_TextureList.SortItems(SortMaterialList, nOurCol);
	}
}

//handle a double click on a texture
void CLevelTexturesDlg::OnActivateItem(NMHDR * pNotifyStruct, LRESULT * pResult)
{
	CListCtrl* pList = &m_TextureList;
	CMoArray<DFileIdent*> Selections;

	//find the last item of the first two
	int nIndex = pList->GetNextItem(-1, LVNI_SELECTED);
	pList->GetNextItem(nIndex, LVNI_SELECTED);

	//get the name of the file and open it
	if(m_bShowTextures)
		GetProjectBar()->EditFile(((STexture*)pList->GetItemData(nIndex))->m_sFilename);
	else
		GetProjectBar()->EditFile(((SMaterial*)pList->GetItemData(nIndex))->m_sFilename);
}
