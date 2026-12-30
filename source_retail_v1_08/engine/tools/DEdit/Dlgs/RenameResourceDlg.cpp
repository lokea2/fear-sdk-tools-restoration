#include "bdefs.h"
#include "renameresourcedlg.h"
#include "resource.h"
#include "edithelpers.h"
#include "editprojectmgr.h"
#include "dirdialog.h"
#include "filepalette.h"
#include "texture.h"
#include "ltamgr.h"
#include "regiondoc.h"
#include "worldnode.h"
#include "FileUtils.h"
#include "ProjectBar.h"
#include "deditmaterialinstancemgr.h"
#include "materialinfomgr.h"
#include "materialinstanceparam.h"
#include "resourceextensions.h"
#include "filefilter.h"
#include "sourcecontrolmgr.h"
#include "prefabref.h"
#include <fstream>

extern ILTOutStream* OpenOutFile(const char* pszFilename);

#define IMAGE_SIZE			32

#define COL_SOURCEFILE		0
#define COL_ACTION			1
#define COL_DESTNAME		2
#define COL_DESTDIR			3


//---------------------------------------------------------------------------------------
// File utilities
//
// Functions for handling proper formatting and managing of files
//
//---------------------------------------------------------------------------------------


//given a full file name it will return the file name without the path
static CString ExtractFileName(const CString& sFile)
{
	int nPos = sFile.ReverseFind('\\');
	
	//no path
	if(nPos == -1)
		return sFile;

	return sFile.Mid(nPos + 1);
}

//given a full filename it will return the path portion
static CString ExtractFilePath(const CString& sFile)
{
	int nPos = sFile.ReverseFind('\\');
	
	//no path
	if(nPos == -1)
		return sFile;

	return sFile.Left(nPos + 1);
}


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

//given a directory and a name it will build up the final file name
static CString BuildFinalFile(const CString& sDir, const CString& sFile)
{
	CString sFinalDir = sDir;
	CFileUtils::EnsureValidFileName(sFinalDir);

	//trim off any beginning or ending slashes
	sFinalDir.TrimLeft();
	sFinalDir.TrimRight();
	sFinalDir.TrimLeft("\\");
	sFinalDir.TrimRight("\\");

	//add on the project path if necessary
	if(sFinalDir.Find(':') == -1)
	{
		sFinalDir = GetProject()->m_BaseProjectDir + '\\' + sFinalDir;
	}

	//now clean up the filename as well
	CString sCleanFile = sFile;
	CFileUtils::EnsureValidFileName(sCleanFile);
	sCleanFile.TrimLeft();
	sCleanFile.TrimRight();
	sCleanFile.TrimLeft("\\");
	sCleanFile.TrimRight("\\");

	sFinalDir += '\\' + sCleanFile;

	return sFinalDir;
}

//given a directory and a name it will build up the final file name that is relative
//to the project directory
static CString BuildFinalFileRel(const CString& sDir, const CString& sFile)
{
	CString sFinalDir = sDir;
	CFileUtils::EnsureValidFileName(sFinalDir);

	//trim off any beginning or ending slashes
	sFinalDir.TrimLeft("\\");
	sFinalDir.TrimRight("\\");

	//now add on the file name
	if((sFinalDir.GetLength() > 0) && (sFinalDir[sFinalDir.GetLength() - 1] != '\\'))
		sFinalDir += '\\';

	sFinalDir += sFile;

	return sFinalDir;
}

//given a source file it will create the full filename
static CString BuildFullSourceFile(const char* pszFile)
{
	CString sRV = GetProject()->m_BaseProjectDir + '\\';
	sRV += pszFile;

	return sRV;
}


//given a prefab name (absolute) it will return the bitmap filename
static CString GetPrefabBitmapName(const char* pszPrefab)
{
	CString sBitmap(pszPrefab);

	//remove the extension
	CString sExt = CFileUtils::GetExtension(sBitmap);
	sBitmap = sBitmap.Left(sBitmap.GetLength() - sExt.GetLength());
	if(sBitmap.GetLength() && (sBitmap[sBitmap.GetLength() - 1] != '.'))
		sBitmap += '.';

	//add our extension
	sBitmap += "bmp";

	return sBitmap;
}

//given a prefab name (absolute) it will return the filename of its description
static CString GetPrefabTextName(const char* pszPrefab)
{
	CString sText(pszPrefab);

	//remove the extension
	CString sExt = CFileUtils::GetExtension(sText);
	sText = sText.Left(sText.GetLength() - sText.GetLength());
	if(sText.GetLength() && (sText[sText.GetLength() - 1] != '.'))
		sText += '.';

	//add our extension
	sText += "txt";

	return sText;
}

//the filter for the files that can be renamed
static std::string GetResourceFileFilter()
{
	std::string sFilter;
	BuildFileFilter(sFilter, 5, eFileFilter_TextureSource, eFileFilter_Material, eFileFilter_World, eFileFilter_ShaderAll, eFileFilter_All);
	return sFilter;
}

//----------------------------------------------------------------------------
// CResourceInfo

class CResourceInfo
{
public:

	CString			m_sSourceFile;
	CString			m_sDestName;
	CString			m_sDestDir;
	EResourceAction	m_eAction;
	EResourceType	m_eType;
};

//given a resource action, this will give a human readable string version
static const char* ActionToString(EResourceAction eAction)
{
	if(eAction == eResAction_Move)
		return "Move To";
	if(eAction == eResAction_Copy)
		return "Copy To";
	if(eAction == eResAction_Replace)
		return "Replace With";

	return "Unknown";
}

//given a resource action, this will give a human readable string version
static DWORD ActionToControl(EResourceAction eAction)
{
	if(eAction == eResAction_Move)
		return IDC_RADIO_ACTIONMOVE;
	if(eAction == eResAction_Copy)
		return IDC_RADIO_ACTIONCOPY;

	return IDC_RADIO_ACTIONREPLACE;
}


//----------------------------------------------------------------------------
// CRenameResourceDlg


BEGIN_MESSAGE_MAP (CRenameResourceDlg, CDialog)
	ON_BN_CLICKED(IDC_BUTTON_RES_RENAME_ADD, OnAddResources)	
	ON_BN_CLICKED(IDC_BUTTON_RES_RENAME_REMOVE, OnRemoveResources)	
	ON_BN_CLICKED(IDC_BUTTON_RES_RENAME_CLEAR, OnClear)

	ON_BN_CLICKED(IDC_BUTTON_RES_RENAME_OUTDIR_BROWSE, OnBrowseDestDir)
	ON_BN_CLICKED(IDC_BUTTON_RES_RENAME_OUTNAME_BROWSE, OnBrowseDestName)

	ON_BN_CLICKED(IDC_BUTTON_RES_RENAME_SAVE, OnSave)
	ON_BN_CLICKED(IDC_BUTTON_RES_RENAME_LOAD, OnLoad)

	ON_BN_CLICKED(IDC_RADIO_ACTIONMOVE, OnRadioActionMove)
	ON_BN_CLICKED(IDC_RADIO_ACTIONCOPY, OnRadioActionCopy)
	ON_BN_CLICKED(IDC_RADIO_ACTIONREPLACE, OnRadioActionReplace)

	ON_BN_CLICKED(IDC_RADIO_RES_RENAME_UPDATE_ALL, UpdateEnabled)
	ON_BN_CLICKED(IDC_RADIO_RES_RENAME_UPDATE_ONLY_OPEN, UpdateEnabled)

	ON_BN_CLICKED(IDC_BUTTON_BROWSE_LEVEL_DIR, OnBrowseLevelDir)
	ON_BN_CLICKED(IDC_BUTTON_BROWSE_MATERIAL_DIR, OnBrowseMaterialDir)

	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_RES_RENAME, OnSelectionChange)
	ON_NOTIFY(LVN_ITEMACTIVATE, IDC_LIST_RES_RENAME, OnItemActivate)

	ON_EN_CHANGE(IDC_EDIT_RES_RENAME_OUTNAME, OnResEditChange)
	ON_EN_CHANGE(IDC_EDIT_RES_RENAME_OUTDIR, OnResEditChange)

END_MESSAGE_MAP()

CRenameResourceDlg::CRenameResourceDlg(CWnd* pParentWnd) :	
	CDialog(IDD_RENAMERESOURCE, pParentWnd),
	m_bIgnoreEditChanges(false),
	m_pIconBitmap(NULL)
{
}

CRenameResourceDlg::~CRenameResourceDlg()
{
	//free up the bitmap
	delete m_pIconBitmap;
}

void CRenameResourceDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_LIST_RES_RENAME, m_ResList);
}






















































//saves the list to a text file
void CRenameResourceDlg::OnSave()
{
	CFileDialog Dlg(FALSE, "txt", NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, "Text Files(*.txt)|*.txt|All Files(*.*)|*.*||", this);
	if(Dlg.DoModal() != IDOK)
		return;

	std::ofstream File(Dlg.GetPathName());
	if(!File.good())
	{
		MessageBox("Unable to open the specified file for writing", "Error", MB_OK | MB_ICONEXCLAMATION);
		return;
	}

	for(uint32 nCurrRes = 0; nCurrRes < GetResList()->GetItemCount(); nCurrRes++)
	{
		CResourceInfo* pInfo = (CResourceInfo*)GetResList()->GetItemData(nCurrRes);

		File << (const char*)pInfo->m_sSourceFile;

		switch(pInfo->m_eAction)
		{
		case eResAction_Move:
			File << " | MOVE | ";
			break;
		case eResAction_Copy:
			File << " | COPY | ";
			break;
		case eResAction_Replace:
			File << " | REPLACE | ";
			break;
		default:
			LTERROR("Error: Unexpected resource action found");
			break;
		}

		File << (const char*)BuildFinalFile(pInfo->m_sDestDir, pInfo->m_sDestName);
		File << std::endl;
	}

	File.close();
}


//---------------------------------------------------------------------------------------
// User Interface
//
// Functions for handling the user interface of the dialog
//
//---------------------------------------------------------------------------------------


//standard button handlers
void CRenameResourceDlg::OnOK()
{
	BeginWaitCursor();

	//determine what levels need to be updated
	bool bUpdateClosed		= ShouldUpdateAllLevels();

	//build up the directory we want to start on
	CString sLevelDir;
	GetDlgItem(IDC_EDIT_LEVEL_DIR)->GetWindowText(sLevelDir);
	sLevelDir = BuildFinalFile(sLevelDir, "");

	//the directory with the materials that can use the textures and shaders
	CString sMaterialDir;
	GetDlgItem(IDC_EDIT_MATERIAL_DIR)->GetWindowText(sMaterialDir);
	sMaterialDir = BuildFinalFile(sMaterialDir, "");

	//see what can be affected by the resources
	uint32 nNumRes = GetResList()->GetItemCount();
	bool bUpdateLevels		= false;
	bool bUpdateMaterials	= false;
	for(uint32 nCurrRes = 0; nCurrRes < nNumRes; nCurrRes++)
	{
		CResourceInfo* pInfo = (CResourceInfo*)GetResList()->GetItemData(nCurrRes);

		if((pInfo->m_eType == eResType_Material) || (pInfo->m_eType == eResType_World))
			bUpdateLevels = true;
		if((pInfo->m_eType == eResType_Texture) || (pInfo->m_eType == eResType_Shader))
			bUpdateMaterials = true;
	}

	//we need to update the levels with the changes
	uint32 nNumLevels = 0;
	if(bUpdateLevels)
		nNumLevels = UpdateAllLevels(sLevelDir, bUpdateClosed);

	//now we need to copy over all the resources to their new locations. The materials need the old shaders until they
	//are saved
	MoveResources(eResType_Material, true);
	MoveResources(eResType_World, true);
	MoveResources(eResType_Texture, true);
	MoveResources(eResType_Shader, false);

	uint32 nNumMaterials = 0;
	if(bUpdateMaterials)
		nNumMaterials = UpdateAllMaterials(sMaterialDir);

	MoveResources(eResType_Shader, true);

	//update the project bar
	UpdateProjectBar();

	EndWaitCursor();

	//tell them how many were modified
	CString sMsg;
	sMsg.Format("Resource renaming complete. %d levels and %d materials were updated.", nNumLevels, nNumMaterials);
	MessageBox(sMsg, "Task Complete", MB_OK);

	//don't call the base OK....
}

void CRenameResourceDlg::OnCancel()
{
	//don't call the base cancel, but hide ourselves...
	ShowWindow(SW_HIDE);
}

//handle initialization and loading of icons
BOOL CRenameResourceDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	//the pictures of the buttons
	HICON hSaveIcon = LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDI_SAVE));
	HICON hLoadIcon = LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDI_OPEN));

	CButton* pSaveButton = (CButton*)GetDlgItem(IDC_BUTTON_RES_RENAME_SAVE);
	if(pSaveButton)
		pSaveButton->SetIcon(hSaveIcon);
	CButton* pLoadButton = (CButton*)GetDlgItem(IDC_BUTTON_RES_RENAME_LOAD);
	if(pLoadButton)
		pLoadButton->SetIcon(hLoadIcon);

	//setup the column headers
	GetResList()->InsertColumn( COL_SOURCEFILE, "Source", LVCFMT_LEFT );
	GetResList()->InsertColumn( COL_ACTION, "Action", LVCFMT_LEFT );
	GetResList()->InsertColumn( COL_DESTNAME, "Name", LVCFMT_LEFT );
	GetResList()->InsertColumn( COL_DESTDIR, "Directory", LVCFMT_LEFT );

	//setup the widths of the columns to auto fit
	GetResList()->SetColumnWidth( COL_SOURCEFILE, 250 );
	GetResList()->SetColumnWidth( COL_ACTION, 80 );
	GetResList()->SetColumnWidth( COL_DESTNAME, 125 );
	GetResList()->SetColumnWidth( COL_DESTDIR, 220 );

	//make it so the user can select any part of that row. Makes it much easier to use
	GetResList()->SetExtendedStyle(	LVS_EX_FULLROWSELECT );

	//update the enabled status
	UpdateEnabled();

	//initialize the update value
	((CButton*)GetDlgItem(IDC_RADIO_RES_RENAME_UPDATE_ONLY_OPEN))->SetCheck(1);

	//setup the icon list
	m_IconList.Create(IMAGE_SIZE,IMAGE_SIZE,ILC_COLOR24,1,1);
	m_IconList.SetBkColor(RGB(0,128,128));
	m_IconList.Add(AfxGetApp()->LoadIcon(IDI_TEXTURE_TAB_ICON));
	m_ResList.SetImageList(&m_IconList, LVSIL_SMALL);

	return TRUE;
}

//determines if based upon the current dialog settings whether or not levels on disk should
//be modified
bool CRenameResourceDlg::ShouldUpdateAllLevels()
{
	return ((CButton*)GetDlgItem(IDC_RADIO_RES_RENAME_UPDATE_ALL))->GetCheck() ? true : false;
}

//set the radio button to a specified action (-1 clears all)
void CRenameResourceDlg::SetAction(int nSelAction)
{
	//clear out all of them
	((CButton*)GetDlgItem(IDC_RADIO_ACTIONMOVE))->SetCheck(0);
	((CButton*)GetDlgItem(IDC_RADIO_ACTIONCOPY))->SetCheck(0);
	((CButton*)GetDlgItem(IDC_RADIO_ACTIONREPLACE))->SetCheck(0);

	//set the active one
	((CButton*)GetDlgItem(nSelAction))->SetCheck(1);
}

//determines the number of items selected
uint32 CRenameResourceDlg::GetNumSelected()
{
	return (uint32)GetResList()->GetSelectedCount();
}

//handles updating the various controls
void CRenameResourceDlg::UpdateEnabled()
{
	//get the number of items selected in the list
	DWORD nNumSelected = GetNumSelected();

	//if there are 0 items selected, all our input controls are disabled
	//if there is 1 item selected, all of our controls need to be selected,
	//if there are multiple items selected, only the directory controls should be enabled
	
	//the output name
	GetDlgItem(IDC_EDIT_RES_RENAME_OUTNAME)->EnableWindow(nNumSelected == 1);
	GetDlgItem(IDC_BUTTON_RES_RENAME_OUTNAME_BROWSE)->EnableWindow(nNumSelected == 1);

	//the output directory
	GetDlgItem(IDC_EDIT_RES_RENAME_OUTDIR)->EnableWindow(nNumSelected > 0);
	GetDlgItem(IDC_BUTTON_RES_RENAME_OUTDIR_BROWSE)->EnableWindow(nNumSelected > 0);

	//now also handle the remove button which requires a selection
	GetDlgItem(IDC_BUTTON_RES_RENAME_REMOVE)->EnableWindow(nNumSelected > 0);

	//handle the action radio controls
	GetDlgItem(IDC_RADIO_ACTIONMOVE)->EnableWindow(nNumSelected > 0);
	GetDlgItem(IDC_RADIO_ACTIONCOPY)->EnableWindow(nNumSelected > 0);
	GetDlgItem(IDC_RADIO_ACTIONREPLACE)->EnableWindow(nNumSelected > 0);

	//the level directory is only applicable if we are doing an update on all levels
	bool bUpdateAllLevels = ShouldUpdateAllLevels();
	GetDlgItem(IDC_EDIT_LEVEL_DIR)->EnableWindow(bUpdateAllLevels);
	GetDlgItem(IDC_BUTTON_BROWSE_LEVEL_DIR)->EnableWindow(bUpdateAllLevels);
}


//handle the button for adding resources to the list
void CRenameResourceDlg::OnAddResources()
{
	//create a file dialog and get the list of names
	std::string sFilter = GetResourceFileFilter();

	CFileDialog FileDlg(TRUE, "Mat00", NULL, OFN_HIDEREADONLY | OFN_FILEMUSTEXIST | OFN_ALLOWMULTISELECT, sFilter.c_str());
	if(FileDlg.DoModal() == IDOK)
	{
		//we need to go through and add all these textures to our list
		POSITION Pos = FileDlg.GetStartPosition();

		while(Pos)
		{
			//get the filename and move along
			CString sFile = FileDlg.GetNextPathName(Pos);

			AddNewFile(sFile);
		}

		UpdateIcons();
	}
}

bool CRenameResourceDlg::AddNewFile(const char* pszFile)
{
	return AddNewFile(pszFile, eResAction_Replace, pszFile);
}

bool CRenameResourceDlg::AddNewFile(const char* pszSource, EResourceAction eAction, const char* pszDest)
{
	//make sure that the filename is clean
	CString sFile(pszSource);

	CFileUtils::EnsureValidFileName(sFile);

	//make sure that this file isn't already in the list
	uint32 nNumRes = GetResList()->GetItemCount();

	for(uint32 nCurrRes = 0; nCurrRes < nNumRes; nCurrRes++)
	{
		//get the associated data
		CResourceInfo* pInfo = (CResourceInfo*)GetResList()->GetItemData(nCurrRes);

		if(pInfo->m_sSourceFile.CompareNoCase(sFile) == 0)
		{
			//already in the list
			return false;
		}
	}

	//check the extension
	EResourceType eType;
	if(CResExtUtil::IsFileOfType((const char*)sFile, "Mat00"))
		eType = eResType_Material;
	else if(CResExtUtil::IsFileOfType((const char*)sFile, "World00a") || CResExtUtil::IsFileOfType((const char*)sFile, "World00c"))
		eType = eResType_World;
	else if(CResExtUtil::IsFileOfType((const char*)sFile, "dds"))
		eType = eResType_Texture;
	else if(CResExtUtil::IsFileOfType((const char*)sFile, "fx") || CResExtUtil::IsFileOfType((const char*)sFile, "fxh") || CResExtUtil::IsFileOfType((const char*)sFile, "fxi"))
		eType = eResType_Shader;
	else
		return false;

	//now we need to add it to our list
	CResourceInfo *pNewRes = new CResourceInfo;
	if(!pNewRes)
		return false;

	pNewRes->m_sSourceFile	= RemoveProjectPath(sFile);
	pNewRes->m_sDestDir		= RemoveProjectPath(ExtractFilePath(pszDest));
	pNewRes->m_eAction		= eAction;
	pNewRes->m_sDestName	= ExtractFileName(pszDest);
	pNewRes->m_eType		= eType;

	//now add an item to the list
	int nItemPos = GetResList()->InsertItem(0, sFile);

	//associate our data with the item
	GetResList()->SetItemData(nItemPos, (DWORD)pNewRes);

	//setup the item
	UpdateItem(nItemPos);

	//invalidate our view
	Invalidate();

	return true;
}

//loads the list from a text file
void CRenameResourceDlg::OnLoad()
{
	CFileDialog Dlg(TRUE, "txt", NULL, OFN_FILEMUSTEXIST, "Text Files(*.txt)|*.txt|All Files(*.*)|*.*||", this);
	if(Dlg.DoModal() != IDOK)
		return;

	std::ifstream File(Dlg.GetPathName());
	if(!File.good())
	{
		MessageBox("Unable to open the specified file for reading", "Error", MB_OK | MB_ICONEXCLAMATION);
		return;
	}

	FreeAllItems();

	while(!File.eof())
	{
		char szLine[2048];
		File.getline(szLine, LTARRAYSIZE(szLine));
		CString sLine(szLine);

		//the source, the action and the destination
		int nPos = sLine.Find('|');
		if(nPos == -1)
			continue;

		CString sSource = sLine.Left(nPos);
		sSource.Trim();
		sLine = sLine.Mid(nPos + 1);

		nPos = sLine.Find('|');
		if(nPos == -1)
			continue;

		CString sAction = sLine.Left(nPos);
		sAction.Trim();
		sLine = sLine.Mid(nPos + 1);

		CString sDest = sLine;
		sDest.Trim();

		EResourceAction eAction;
		if(LTStrIEquals((const char*)sAction, "MOVE"))
			eAction = eResAction_Move;
		else if(LTStrIEquals((const char*)sAction, "REPLACE"))
			eAction = eResAction_Replace;
		else if(LTStrIEquals((const char*)sAction, "COPY"))
			eAction = eResAction_Copy;
		else
			continue;

		AddNewFile(sSource, eAction, sDest);
	}

	File.close();
}

//handle the button that clears the entire list
void CRenameResourceDlg::OnClear()
{
	//remove all items
	FreeAllItems();
}

//handle the button for removing resources from the list
void CRenameResourceDlg::OnRemoveResources()
{
	//need to continually get the first one and remove it to prevent invalid
	//indexing into the list
	while(1)
	{
		//get all selected items and remove them
		POSITION Pos = GetResList()->GetFirstSelectedItemPosition();

		if(Pos)
		{	
			//found an item, remove it
			int nSelItem = GetResList()->GetNextSelectedItem(Pos);
			RemoveItem(nSelItem);
		}
		else
		{
			//no more items to remove
			break;
		}
	}

	UpdateIcons();
}

//given the index to an item, it will update the data in the columns
//to reflect the change
void CRenameResourceDlg::UpdateItem(int nItem)
{
	//first off, get the item data
	CResourceInfo* pInfo = (CResourceInfo*)GetResList()->GetItemData(nItem);

	if(pInfo)
	{
		//see if this file exists
		CString sFile = BuildFinalFile(pInfo->m_sDestDir, pInfo->m_sDestName);

		bool bExists = CFileUtils::DoesFileExist(sFile);

		//setup the column text
		GetResList()->SetItemText(nItem, COL_SOURCEFILE, pInfo->m_sSourceFile);
		GetResList()->SetItemText(nItem, COL_ACTION, ActionToString(pInfo->m_eAction));
		GetResList()->SetItemText(nItem, COL_DESTNAME, pInfo->m_sDestName + (bExists ? "*" : ""));
		GetResList()->SetItemText(nItem, COL_DESTDIR, pInfo->m_sDestDir);
	}
}

//given the index to an item, it will remove it from the list
void CRenameResourceDlg::RemoveItem(int nItem)
{
	//first off get the item data and clean it up
	CResourceInfo* pInfo = (CResourceInfo*)GetResList()->GetItemData(nItem);
	delete pInfo;

	//now remove the item
	GetResList()->DeleteItem(nItem);
}

//handle when the selection changes
void CRenameResourceDlg::OnSelectionChange(NMHDR* pmnh, LRESULT* pResult)
{
	//see if this is actually a change
	NMLISTVIEW* pLVHdr = (NMLISTVIEW*)pmnh;

	if(pLVHdr->uChanged & LVIF_STATE)
	{
		//supress the change from modifying our objects
		m_bIgnoreEditChanges = true;

		UpdateEnabled();
		UpdateResEdits();

		//reenable the changes
		m_bIgnoreEditChanges = false;
	}
}

//frees all the items in the list
void CRenameResourceDlg::FreeAllItems()
{
	//go through and free all items in the list
	for(uint32 nCurrItem = 0; nCurrItem < GetResList()->GetItemCount(); nCurrItem++)
	{
		//get the data and free it
		CResourceInfo* pInfo = (CResourceInfo*)GetResList()->GetItemData(nCurrItem);
		delete pInfo;
	}

	//now clear out the list
	GetResList()->DeleteAllItems();

	//clear out the directory text fields
	GetDlgItem(IDC_EDIT_RES_RENAME_OUTNAME)->SetWindowText("");
	GetDlgItem(IDC_EDIT_RES_RENAME_OUTDIR)->SetWindowText("");

	//and finally update the enabled status
	UpdateEnabled();
}








































































//handles updating the edit controls to reflect a change in selection
void CRenameResourceDlg::UpdateResEdits()
{
	//get the number of items selected in the list
	DWORD nNumSelected = GetNumSelected();

	//if there are 0 items selected, all fields are blank
	//if there is 1 item selected, all of our controls are filled in
	//if there are multiple items selected, only the directory controls should be filled in
	//    with the first item's directory
	
	CString sDestName, sDestDir;

	//keep track of the action as well
	DWORD	nAction = ActionToControl(eResAction_Replace);

	if(nNumSelected > 0)
	{
		//get the first selected item
		POSITION Pos = GetResList()->GetFirstSelectedItemPosition();
		ASSERT(Pos);

		//get the index
		int nSelItem = GetResList()->GetNextSelectedItem(Pos);
	
		//get the item data
		CResourceInfo* pInfo = (CResourceInfo*)GetResList()->GetItemData(nSelItem);

		//now setup the names appropriately
		if(nNumSelected == 1)
		{
			sDestName = pInfo->m_sDestName;
		}

		sDestDir = pInfo->m_sDestDir;
		nAction = ActionToControl(pInfo->m_eAction);
	}

	//setup the text in the controls
	GetDlgItem(IDC_EDIT_RES_RENAME_OUTNAME)->SetWindowText(sDestName);
	GetDlgItem(IDC_EDIT_RES_RENAME_OUTDIR)->SetWindowText(sDestDir);

	//and update the radio control
	SetAction(nAction);
}

//handle when one of the resource edit fields is changed
void CRenameResourceDlg::OnResEditChange()
{
	//see if we should ignore this
	if(m_bIgnoreEditChanges)
		return;

	//copy the values into the structures of the selected items
	POSITION Pos = GetResList()->GetFirstSelectedItemPosition();

	while(Pos)
	{
		//found an item, update it
		int nSelItem = GetResList()->GetNextSelectedItem(Pos);

		//get the item data
		CResourceInfo* pInfo = (CResourceInfo*)GetResList()->GetItemData(nSelItem);

		if(GetNumSelected() == 1)
		{
			GetDlgItem(IDC_EDIT_RES_RENAME_OUTNAME)->GetWindowText(pInfo->m_sDestName);
		}

		GetDlgItem(IDC_EDIT_RES_RENAME_OUTDIR)->GetWindowText(pInfo->m_sDestDir);

		//now update the item
		UpdateItem(nSelItem);
	}
}


//handle browsing for the starting directory
void CRenameResourceDlg::OnBrowseLevelDir()
{
	CDirDialog Dlg;

	Dlg.m_hwndOwner		= GetSafeHwnd();
	Dlg.m_strTitle		= "Select the directory to update levels under.";
	Dlg.m_strInitDir	= GetProject()->m_BaseProjectDir;

	if(Dlg.DoBrowse())
	{
		//change the edit text
		GetDlgItem(IDC_EDIT_LEVEL_DIR)->SetWindowText(RemoveProjectPath(Dlg.m_strPath));
	}
}

//handle browsing for the directory with the materials
void CRenameResourceDlg::OnBrowseMaterialDir()
{
	CDirDialog Dlg;

	Dlg.m_hwndOwner		= GetSafeHwnd();
	Dlg.m_strTitle		= "Select the directory to update materials under.";
	Dlg.m_strInitDir	= GetProject()->m_BaseProjectDir;

	if(Dlg.DoBrowse())
	{
		//change the edit text
		GetDlgItem(IDC_EDIT_MATERIAL_DIR)->SetWindowText(RemoveProjectPath(Dlg.m_strPath));
	}
}

//edits the selected file
void CRenameResourceDlg::OnItemActivate(NMHDR* pmnh, LRESULT* pResult)
{
	POSITION Pos = GetResList()->GetFirstSelectedItemPosition();
	if(Pos)
	{
		int nSelItem = GetResList()->GetNextSelectedItem(Pos);
		CResourceInfo* pInfo = (CResourceInfo*)GetResList()->GetItemData(nSelItem);
		GetProjectBar()->EditFile(pInfo->m_sSourceFile);
	}
}

//handle browsing for an output directory
void CRenameResourceDlg::OnBrowseDestDir()
{
	CDirDialog Dlg;

	Dlg.m_hwndOwner		= GetSafeHwnd();
	Dlg.m_strTitle		= "Select the output directory for this resource.";
	Dlg.m_strInitDir	= GetProject()->m_BaseProjectDir;

	if(Dlg.DoBrowse())
	{
		//change the edit text
		GetDlgItem(IDC_EDIT_RES_RENAME_OUTDIR)->SetWindowText(RemoveProjectPath(Dlg.m_strPath));
	}
}

//handle browsing for an output name
void CRenameResourceDlg::OnBrowseDestName()
{
	//get the name currently in the field as well as the current output directory
	CString sCurrName;
	GetDlgItem(IDC_EDIT_RES_RENAME_OUTNAME)->GetWindowText(sCurrName);
	CString sCurrDir;
	GetDlgItem(IDC_EDIT_RES_RENAME_OUTDIR)->GetWindowText(sCurrDir);

	//splice them together into one final filename
	CString sCurrFile = BuildFinalFile(sCurrDir, sCurrName);

	//extract the default extension
	int nDotPos = sCurrFile.ReverseFind('.');
	CString sDefExt = (nDotPos == -1) ? "" : "*." + sCurrFile.Mid(nDotPos);

	//load in the filter
	std::string sFilter = GetResourceFileFilter();

	LPCTSTR pszCurrFile = sCurrFile.IsEmpty() ? NULL :(LPCTSTR) sCurrFile;

	CFileDialog	Dlg(	FALSE, 
						pszCurrFile,
						sCurrFile,
						OFN_PATHMUSTEXIST,
						sFilter.c_str());

	//now we let the user do their thing...
	if(Dlg.DoModal() == IDOK)
	{
		//they hit OK, lets now update the name and output directory field
		CString sFullFile = Dlg.GetPathName();

		//and now split that into the directory and file parts
		CString sFileName = ::ExtractFileName(sFullFile);

		//remove the file name from the full file to get the directory
		CString sFileDir = sFullFile.Left(sFullFile.GetLength() - sFileName.GetLength());

		//now remove the project path
		sFileDir = ::RemoveProjectPath(sFileDir);

		//now update the edit boxes appropriately
		GetDlgItem(IDC_EDIT_RES_RENAME_OUTDIR)->SetWindowText(sFileDir);
		GetDlgItem(IDC_EDIT_RES_RENAME_OUTNAME)->SetWindowText(sFileName);

	}
}



void CRenameResourceDlg::UpdateIcons()
{
	CClientDC	dcScreen(this);
	CDC			dcMem;
	CTexture	*pTexture;
	CBitmap		*pOldBitmap;

	BeginWaitCursor( ); // Put the wait cursor on the screen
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
	uint32 nNumItems = GetResList()->GetItemCount();

	//create the bitmap we will be using
	if (!m_pIconBitmap->CreateCompatibleBitmap(&dcScreen, IMAGE_SIZE * nNumItems, IMAGE_SIZE))  
		return;

	pOldBitmap = dcMem.SelectObject(m_pIconBitmap);


	//run through and add our images to it
	uint32 nCurrTex;
	for (nCurrTex = 0; nCurrTex < nNumItems; nCurrTex++)
	{
		//get the associated data
		CResourceInfo* pInfo = (CResourceInfo*)GetResList()->GetItemData(nCurrTex);

		if(pInfo->m_eType == eResType_Material)
		{
			//we have a material, add its texture to the image list
			DFileIdent* pIdent;
			dfm_GetFileIdentifier(GetFileMgr(), pInfo->m_sSourceFile, &pIdent);

			CDEditMaterialInstance* pMaterial = CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInstance(pIdent);
			if(pMaterial)
			{
				pTexture = dib_GetDibTexture(pMaterial->GetPreviewTexture());
				if (pTexture != NULL)
					pTexture->m_pDib->Blt(dcMem.m_hDC, 0 + IMAGE_SIZE * nCurrTex, 0, IMAGE_SIZE, IMAGE_SIZE);
			}
		}
		else if((pInfo->m_eType == eResType_World) || (pInfo->m_eType == eResType_Shader))
		{
			//load in the bitmap filename
			CString sFile = GetPrefabBitmapName(BuildFullSourceFile(pInfo->m_sSourceFile));

			HBITMAP hPicture = (HBITMAP)LoadImage(0, sFile, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE | LR_CREATEDIBSECTION | LR_DEFAULTSIZE);
			if (!hPicture)
				continue;

			CBitmap *pNewPicture = CBitmap::FromHandle(hPicture);
			if (!pNewPicture)
			{
				continue;
			}

			// Copy the picture into the image list
			CBitmap *pTempBMP = dcPicture.SelectObject(pNewPicture);
			dcMem.SetStretchBltMode(HALFTONE);
			::BitBlt(dcMem.m_hDC, IMAGE_SIZE * nCurrTex, 0, IMAGE_SIZE, IMAGE_SIZE, dcPicture.m_hDC, 0,0, SRCCOPY);
			dcPicture.SelectObject(pTempBMP);
		}
		else if(pInfo->m_eType & eResType_Texture)
		{
			//we have a texture, add it to the image list
			DFileIdent* pIdent;
			dfm_GetFileIdentifier(GetFileMgr(), pInfo->m_sSourceFile, &pIdent);
			
			pTexture = dib_GetDibTexture(pIdent);

			if (pTexture != NULL)  
				pTexture->m_pDib->Blt(dcMem.m_hDC, 0 + IMAGE_SIZE * nCurrTex, 0, IMAGE_SIZE, IMAGE_SIZE);
		}
	}


	dcMem.SelectObject(pOldBitmap);

	m_IconList.Add(m_pIconBitmap, RGB(0,0,0));

	for (nCurrTex = 0; nCurrTex < nNumItems; nCurrTex++)
		GetResList()->SetItem( nCurrTex, 0, LVIF_IMAGE, NULL, nCurrTex, 0, 0, 0 );

	EndWaitCursor( ); // End the wait cursor
}

//handles actually changing the action on the selection
void CRenameResourceDlg::OnActionChanged(EResourceAction eAction)
{
	//run through the selection, change it, and update
	POSITION Pos = GetResList()->GetFirstSelectedItemPosition();

	while(Pos)
	{
		//found an item, update it
		int nSelItem = GetResList()->GetNextSelectedItem(Pos);

		//get the item data
		CResourceInfo* pInfo = (CResourceInfo*)GetResList()->GetItemData(nSelItem);
		pInfo->m_eAction = eAction;

		//now update the item
		UpdateItem(nSelItem);
	}
}

//handles the action radio buttons
afx_msg void CRenameResourceDlg::OnRadioActionMove()
{
	OnActionChanged(eResAction_Move);
}

afx_msg void CRenameResourceDlg::OnRadioActionCopy()
{
	OnActionChanged(eResAction_Copy);
}

afx_msg void CRenameResourceDlg::OnRadioActionReplace()
{
	OnActionChanged(eResAction_Replace);
}






//---------------------------------------------------------------------------------------
// Updating the level
//
// Functions for after OK has been pressed and the levels need to be updated
//
//---------------------------------------------------------------------------------------

//updates the project bar to reflect changes. 
bool CRenameResourceDlg::UpdateProjectBar()
{
	//clear out the selected material if it was renamed
	if(GetProjectBar()->m_pCurMaterialSel)
	{
		uint32 nNumRes = GetResList()->GetItemCount();

		for(uint32 nCurrRes = 0; nCurrRes < nNumRes; nCurrRes++)
		{
			//get the associated data
			CResourceInfo* pInfo = (CResourceInfo*)GetResList()->GetItemData(nCurrRes);

			if(stricmp(GetProjectBar()->m_pCurMaterialSel->m_Filename, RemoveProjectPath(pInfo->m_sSourceFile)) == 0)
			{
				//we have a match...clear out the selected material
				GetProjectBar()->SetCurMaterialSel(NULL);

				//don't bother looking any more...
				break;
			}
		}
	}

	//update the property pages so they will reflect the new names
	GetProjectBar()->UpdateAll();

	//success
	return true;
}

//this will recursively go through the specified directory and subdirectories
//looking for LTA files, and for each one it will call UpdateLTA
// If open levels are to be updated, any levels upen in the editor will be modified
// If closed files are to be updated, any LTA that is not open will be modified
//returns the number of levels that were modified
uint32 CRenameResourceDlg::UpdateAllLevels(const char* pszDir, bool bUpdateClosedLevels)
{
	//count of how many files have been modified
	uint32 nNumModified = 0;

	//see if we are updating only the open levels
	if(!bUpdateClosedLevels)
	{
		//we can just run through the document list and update
		POSITION Pos;
		for( Pos = GetApp()->m_pWorldTemplate->GetFirstDocPosition(); Pos; )
		{
			//get the document
			CRegionDoc* pDoc = (CRegionDoc*)GetApp()->m_pWorldTemplate->GetNextDoc( Pos );
			
			if(UpdateOpenLevel(pDoc))
			{
				nNumModified++;
			}
		}

		//success
		return nNumModified;
	}

	//get all the levels
	CMoArray<CString> LevelList;

	CFileUtils::GetAllWorldFiles(pszDir, LevelList);

	//now run through and update them

	for(uint32 nCurrLevel = 0; nCurrLevel < LevelList.GetSize(); nCurrLevel++)
	{
		//see if this file is a level
		CString sFile = LevelList[nCurrLevel];

		bool bUpdateLTA = bUpdateClosedLevels;

		//now look in all the open documents and see if any of them
		//are the level we are looking to update
		POSITION Pos;
		for( Pos = GetApp()->m_pWorldTemplate->GetFirstDocPosition(); Pos; )
		{
			//get the document
			CRegionDoc* pDoc = (CRegionDoc*)GetApp()->m_pWorldTemplate->GetNextDoc( Pos );
			
			//see if this is the level we are trying to modify
			if(pDoc->GetPathName().CompareNoCase(sFile) == 0)
			{
				//this file is open, so we need to update the open level
				//and not the LTA file
				if(UpdateOpenLevel(pDoc))
				{
					nNumModified++;
				}

				//we don't want to updat the actual LTA file
				bUpdateLTA = false;
			}
		}

		//this is an LTA file that needs to be converted
		if(bUpdateLTA)
		{
			if(UpdateLTA(sFile))
			{
				nNumModified++;
			}
		}
	}

	return nNumModified;
}

//given an LTA it will open it up, and if it is a world, will modify the changes
//and save it back out to the same file. Returns true if the file was modified
bool CRenameResourceDlg::UpdateLTA(const char* pszFile)
{
	//first off, we need to open up the level, but don't update properties
	CRegionDoc* pLevel = GetProjectBar()->OpenRegionDoc(pszFile, false, false);

	if(!pLevel)
		return false;

	//now we need to update the level
	bool bModified = UpdateOpenLevel(pLevel);

	//now that it has been modified, we need to save it
	if(bModified)
	{
		if(!pLevel->SaveLTA(true))
		{
			CString sMsg;
			sMsg.Format("Unable to save file %s. Please make sure that it is checked out and writable", pszFile);
			
			if(MessageBox(sMsg, "Error", MB_RETRYCANCEL | MB_ICONEXCLAMATION) == IDCANCEL)
			{
				return false;
			}
		}
	}

	//and finally, we can close it		
	GetApp()->m_pWorldTemplate->RemoveDocument( pLevel );
	pLevel->OnCloseDocument();

	return bModified;
}

//handles the actual moving of the resources. This will take all items of the type in the
//list, move them from the source to the destination
void CRenameResourceDlg::MoveResources(EResourceType eType, bool bMove)
{
	//cache the number of items
	uint32 nNumRes = GetResList()->GetItemCount();

	//determine if the user wants the output files to be writable
	bool bMakeWritable = !!((CButton*)GetDlgItem(IDC_CHECK_MAKE_TARGETS_WRITABLE))->GetCheck();

	for(uint32 nCurrRes = 0; nCurrRes < nNumRes; nCurrRes++)
	{
		//get the associated data
		CResourceInfo* pInfo = (CResourceInfo*)GetResList()->GetItemData(nCurrRes);

		//however, if we are only doing a replace, we don't need to actually move the resources
		if(pInfo->m_eAction == eResAction_Replace)
			continue;

		if(pInfo->m_eType != eType)
			continue;

		bool bMoveFile = bMove && (pInfo->m_eAction == eResAction_Move);

		CString sOutFile = BuildFinalFile(pInfo->m_sDestDir, pInfo->m_sDestName);

		if(bMoveFile)
		{
			if(!CSourceControlMgr::GetSingleton().MoveFile(BuildFullSourceFile(pInfo->m_sSourceFile), sOutFile, 0, NULL))
				MoveFileEx(BuildFullSourceFile(pInfo->m_sSourceFile), sOutFile, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
		}
		else
		{
			CopyFile(BuildFullSourceFile(pInfo->m_sSourceFile), sOutFile, TRUE);
		}

		//make it writable if applicable
		if(bMakeWritable)
		{
			//get the existing status
			CFileStatus Status;
			CFile::GetStatus(sOutFile, Status);

			//now remove read only
			Status.m_attribute &= ~CFile::readOnly;

			//set the new, writable status
			CFile::SetStatus(sOutFile, Status);			
		}

		//if this is a prefab, we should also try to move the bitmap
		if((pInfo->m_eType == eResType_World) || (pInfo->m_eType == eResType_Shader))
		{
			CString sBitmapFile = GetPrefabBitmapName(BuildFullSourceFile(pInfo->m_sSourceFile));

			//see if it has a bitmap
			if(CFileUtils::DoesFileExist(sBitmapFile))
			{
				if(bMoveFile)
				{
					if(!CSourceControlMgr::GetSingleton().MoveFile(sBitmapFile, GetPrefabBitmapName(sOutFile), 0, NULL))
						MoveFileEx(sBitmapFile, GetPrefabBitmapName(sOutFile), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
				}
				else
				{
					CopyFile(sBitmapFile, GetPrefabBitmapName(sOutFile), TRUE);
				}
			}
		}

		//and the description
		if(pInfo->m_eType == eResType_World)
		{
			CString sTextFile = GetPrefabTextName(BuildFullSourceFile(pInfo->m_sSourceFile));

			if(CFileUtils::DoesFileExist(sTextFile))
			{
				if(bMoveFile)
				{
					if(!CSourceControlMgr::GetSingleton().MoveFile(sTextFile, GetPrefabTextName(sOutFile), 0, NULL))
						MoveFileEx(sTextFile, GetPrefabTextName(sOutFile), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
				}
				else
				{
					CopyFile(sTextFile, GetPrefabTextName(sOutFile), TRUE);
				}
			}
		}
	}
}

//replaces a texture of a material. Returns true if the material uses it
bool CRenameResourceDlg::UpdateMaterialTexture(CDEditMaterialInstance* pMaterial, const char* pszSource, const char* pszDest)
{
	if(!pMaterial)
		return false;

	bool bModified = false;
	for(uint32 nCurrParam = 0; nCurrParam < pMaterial->GetNumInstanceParams(); nCurrParam++)
	{
		CMaterialInstanceParam* pParam = (CMaterialInstanceParam*)pMaterial->GetInstanceParam(nCurrParam);
		if(!pParam || (pParam->GetType() != eMatParamType_Texture))
			continue;

		CMaterialInstanceParam_Texture* pTexture = (CMaterialInstanceParam_Texture*)pParam;
		if(pTexture->GetFilename() && (stricmp(pTexture->GetFilename(), pszSource) == 0))
		{
			pTexture->SetFilename(pszDest);
			bModified = true;
		}
	}

	if(bModified)
		pMaterial->UpdateTextures();

	return bModified;
}

//replaces the shader of a material. Returns true if the material uses it
bool CRenameResourceDlg::UpdateMaterialShader(CDEditMaterialInstance* pMaterial, const char* pszSource, const char* pszDest)
{
	if(!pMaterial)
		return false;

	if(pMaterial->GetMaterialName() && (stricmp(pMaterial->GetMaterialName(), pszSource) == 0))
	{
		if(pMaterial->SetMaterial(pszDest, CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInfoMgr(), true))
		{
			pMaterial->UpdateTextures();
			return true;
		}
	}

	return false;
}

//updates all the materials in the directory. Returns the number of materials that were modified
uint32 CRenameResourceDlg::UpdateAllMaterials(const char* pszDir)
{
	uint32 nNumModified = 0;

	const char* pszExtension = "Mat00";
	CMoArray<CString> FileList;
	CFileUtils::GetAllFiles(pszDir, FileList, &pszExtension, 1);

	uint32 nNumRes = GetResList()->GetItemCount();

	for(uint32 nCurrFile = 0; nCurrFile < FileList.GetSize(); nCurrFile++)
	{
		CString sFile = CFileUtils::GetRelativePath(FileList[nCurrFile]);

		CDEditMaterialInstance* pMaterial = CDEditMaterialInstanceMgr::GetSingleton().GetMaterialInstance(sFile);
		if(pMaterial)
		{
			bool bModified = false;
			for(uint32 nCurrRes = 0; nCurrRes < nNumRes; nCurrRes++)
			{
				CResourceInfo* pInfo = (CResourceInfo*)GetResList()->GetItemData(nCurrRes);

				if(pInfo->m_eType == eResType_Texture)
				{
					if(UpdateMaterialTexture(pMaterial, pInfo->m_sSourceFile, BuildFinalFileRel(pInfo->m_sDestDir, pInfo->m_sDestName)))
						bModified = true;
				}
				else if(pInfo->m_eType == eResType_Shader)
				{
					if(UpdateMaterialShader(pMaterial, pInfo->m_sSourceFile, BuildFinalFileRel(pInfo->m_sDestDir, pInfo->m_sDestName)))
						bModified = true;
				}
			}

			if(bModified)
			{
				bool bRetry = true;
				while(bRetry)
				{
					ILTOutStream* pFile = OpenOutFile(FileList[nCurrFile]);
					if(!pFile)
					{
						CString sError;
						sError.Format("Error: Unable to open the file %s for saving. This material instance was not updated. Press OK to try again or Cancel to skip.", FileList[nCurrFile]);
						if(MessageBox(sError, "Error Saving", MB_OKCANCEL | MB_ICONEXCLAMATION) == IDCANCEL)
							bRetry = false;
					}
					else
					{
						pMaterial->Save(*pFile);
						pFile->Release();
						break;
					}
				}

				nNumModified++;
			}
		}
	}

	return nNumModified;
}

//given a root node of a level it will update the materials to reflect the changes
bool CRenameResourceDlg::UpdateOpenWorldMaterials(CRegionDoc* pDoc)
{
	uint32 nNumChanged = 0;

	//cache the number of items
	uint32 nNumRes = GetResList()->GetItemCount();

	//valid, now see if we have a match
	for(uint32 nCurrRes = 0; nCurrRes < nNumRes; nCurrRes++)
	{
		//get the associated data
		CResourceInfo* pInfo = (CResourceInfo*)GetResList()->GetItemData(nCurrRes);

		if(pInfo->m_eType == eResType_Material)
		{
			nNumChanged += pDoc->GetRegion()->RenameMaterial(pInfo->m_sSourceFile, 
															BuildFinalFileRel(pInfo->m_sDestDir, pInfo->m_sDestName));
		}
	}

	return (nNumChanged > 0);
}

//recursively changes the matching texture names of the patch textures. Returns the number
//of textures changed
static uint32 RecusivelyReplacePrefabs(CWorldNode* pNode, const char* pszInName, const char* pszOutName)
{
	//count of how many have changed
	uint32 nNumChanged = 0;

	//if this node is a patch, update it
	if(pNode->GetType() == Node_PrefabRef)
	{
		CPrefabRef* pPrefab = (CPrefabRef*)pNode;

		//see if the texture matches
		std::string sPrefab(pPrefab->GetPrefabFilename());
		CResExtUtil::StripFileExtension(sPrefab);
		if(LTStrIEquals(sPrefab.c_str(), pszInName))
		{
			nNumChanged++;

			pPrefab->SetPrefabFilename(pszOutName);
		}
	}

	//now recurse on all its children
	GPOS Pos;
	for( Pos = pNode->m_Children; Pos; )
	{
		CWorldNode* pChild = pNode->m_Children.GetNext(Pos);
		nNumChanged += RecusivelyReplacePrefabs(pChild, pszInName, pszOutName);
	}

	return nNumChanged;
}



//given a level it will update the prefabs to reflect the changes in resource names
bool CRenameResourceDlg::UpdateOpenWorldPrefabs(CRegionDoc* pDoc)
{
	uint32 nNumChanged = 0;
	
	//cache the number of items
	uint32 nNumRes = GetResList()->GetItemCount();

	//valid, now see if we have a match
	for(uint32 nCurrRes = 0; nCurrRes < nNumRes; nCurrRes++)
	{
		//get the associated data
		CResourceInfo* pInfo = (CResourceInfo*)GetResList()->GetItemData(nCurrRes);

		//the prefabs are stored without the extension
		std::string sSource(pInfo->m_sSourceFile);
		CResExtUtil::StripFileExtension(sSource);

		nNumChanged += RecusivelyReplacePrefabs(pDoc->GetRegion()->GetRootNode(), sSource.c_str(), BuildFinalFileRel(pInfo->m_sDestDir, pInfo->m_sDestName));
	}

	return (nNumChanged > 0);
}

//given the document of a currently open world, it will update it to reflect the new
//changes. Returns if it was modified or not
bool CRenameResourceDlg::UpdateOpenLevel(CRegionDoc* pDoc)
{
	bool bMaterials	= UpdateOpenWorldMaterials(pDoc);
	bool bPrefabs	= UpdateOpenWorldPrefabs(pDoc);

	if(!bMaterials && !bPrefabs)
		return false;

	//set the document's modified flag
	pDoc->SetModifiedFlag(TRUE);
	pDoc->SetTitle(TRUE);

	return true;
}
