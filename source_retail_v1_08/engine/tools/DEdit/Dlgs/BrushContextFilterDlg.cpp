#include "bdefs.h"
#include "dedit.h"
#include "resource.h"
#include "brushcontextfilterdlg.h"
#include "brushcontextmgr.h"
#include "edithelpers.h"
#include "editprojectmgr.h"
#include "stringdlg.h"
#include "mainfrm.h"

//--------------------------------------------------------------------
// Preset parsing utilities

#define CURRENT_PRESET_VERSION		1
#define PRESET_LIST_KEY				"BrushContexListV1"

static CString NextPresetString(CString& str)
{
	//find the first comma
	int nComma = str.Find(',');

	CString sRV;

	if(nComma == -1)
	{
		sRV = str;
		str.Empty();
	}
	else
	{
		sRV = str.Left(nComma);
		str = str.Mid(nComma + 1);

		str.TrimLeft();
	}

	sRV.TrimLeft();
	sRV.TrimRight();

	return sRV;
}

static int32 NextPresetInt(CString& str)
{
	CString sVal = NextPresetString(str);
	return atoi(sVal);
}

static void AddPresetString(CString& sPreset, const char* pszVal)
{
	sPreset += pszVal;
	sPreset += ',';
}

static void AddPresetInt(CString& sPreset, int32 nVal)
{
	CString sFormat;
	sFormat.Format("%d", nVal);
	AddPresetString(sPreset, sFormat);
}

//--------------------------------------------------------------------
// CBrushContextFilterDlg

BEGIN_MESSAGE_MAP(CBrushContextFilterDlg, CDialog)

	ON_BN_CLICKED(IDC_BUTTON_SELALL, OnReset)
	ON_BN_CLICKED(IDC_BUTTON_SELNONE, OnClear)
	ON_BN_CLICKED(IDC_BUTTON_SELINVERT, OnInvert)
	ON_BN_CLICKED(IDC_BUTTON_ADDPRESET, OnAddPreset)
	ON_BN_CLICKED(IDC_BUTTON_REMOVEPRESET, OnRemovePreset)
	ON_CBN_SELCHANGE(IDC_COMBO_PRESETS, OnPresetChanged)

	ON_NOTIFY(LVN_ITEMCHANGING, IDC_LIST_CLASSES, OnItemStateChanged)

END_MESSAGE_MAP()


CBrushContextFilterDlg::CBrushContextFilterDlg() :
	CDialog(IDD_BRUSHCONTEXTFILTER)
{
	m_bIgnoreCheckChanges	= false;
}

CBrushContextFilterDlg::~CBrushContextFilterDlg()
{
}

BOOL CBrushContextFilterDlg::OnInitDialog()
{
	//get the list
	CListCtrl*	pList = GetContextList();

	RECT rList;
	pList->GetWindowRect(&rList);

	pList->InsertColumn(0, "Col0");

	//setup some list styles
	pList->SetExtendedStyle(	pList->GetExtendedStyle() |
								LVS_EX_CHECKBOXES |
								LVS_EX_FULLROWSELECT);

	FillPresetList();

	UpdateContextListing();

	//disable the remove preset button by default
	GetRemovePresetButton()->EnableWindow(FALSE);

	UpdateToolbar(true);

	return TRUE;
}

void CBrushContextFilterDlg::OnOK()
{
	ShowWindow(SW_HIDE);
}

void CBrushContextFilterDlg::OnCancel()
{
	ShowWindow(SW_HIDE);
}

void CBrushContextFilterDlg::UpdateToolbar(bool bRefill)
{
	GetMainFrame()->GetBrushContextToolbar().UpdateFilterList(GetPresetCombo(), bRefill);
}

bool CBrushContextFilterDlg::InsertContext(const char* pszContextName, bool bActive, uint32& nMaxExtent)
{
	int nItem = GetContextList()->InsertItem(0, pszContextName);

	//update our max extent
	if(nItem == -1)
	{
		return false;
	}

	GetContextList()->SetCheck(nItem, bActive);

	//to make things even more wonderful, you can't get the width of the checkbox
	//since it is different than the standard dims and is not the same as the icon
	//size, so we have a hardcoded value
	static const uint32 knIconWidth = 25;
	uint32 nItemExtents = knIconWidth + GetContextList()->GetStringWidth(pszContextName);

	nMaxExtent = LTMAX(nItemExtents, nMaxExtent);

	return true;
}

//updates the list of the contexts
bool CBrushContextFilterDlg::UpdateContextListing()
{
	if(!GetProject())
		return false;

	uint32 nNumContexts = CBrushContextMgr::GetSingleton().GetNumContexts();

	//our maximum extent
	uint32 nMaxExtent = 0;

	for(uint32 nCurrContext = 0; nCurrContext < nNumContexts; nCurrContext++)
	{
		const char*	pszName	= CBrushContextMgr::GetSingleton().GetContextName(nCurrContext);
		bool		bActive	= CBrushContextMgr::GetSingleton().IsContextActive(nCurrContext);

		InsertContext(pszName, bActive, nMaxExtent);
	}

	//update the column width to our extents
	GetContextList()->SetColumnWidth(0, nMaxExtent);

	return true;
}

//removes all the contexts from the list
bool CBrushContextFilterDlg::ClearContextListing()
{
	GetContextList()->DeleteAllItems();
	return true;
}

//activates the contexts that are checked in the list
void CBrushContextFilterDlg::UpdateContexts()
{
	for(uint32 nCurrItem = 0; nCurrItem < GetContextList()->GetItemCount(); nCurrItem++)
	{
		CString sName = GetContextList()->GetItemText(nCurrItem, 0);
		uint32 nContext = CBrushContextMgr::GetSingleton().FindContext(sName);

		if(nContext != CBrushContextMgr::INVALID_CONTEXT)
		{
			CBrushContextMgr::GetSingleton().ActivateContext(nContext, GetContextList()->GetCheck(nCurrItem) != FALSE);
		}
	}

	RedrawAllDocuments();
}

void CBrushContextFilterDlg::OnClear()
{
	//run through and uncheck all items
	uint32 nNumItems = GetContextList()->GetItemCount();

	m_bIgnoreCheckChanges = true;

	for(uint32 nCurrItem = 0; nCurrItem < nNumItems; nCurrItem++)
	{
		GetContextList()->SetCheck(nCurrItem, FALSE);
	}

	m_bIgnoreCheckChanges = false;

	UpdateContexts();
}

void CBrushContextFilterDlg::OnReset()
{
	//run through and check all items
	uint32 nNumItems = GetContextList()->GetItemCount();

	m_bIgnoreCheckChanges = true;

	for(uint32 nCurrItem = 0; nCurrItem < nNumItems; nCurrItem++)
	{
		GetContextList()->SetCheck(nCurrItem, TRUE);
	}

	m_bIgnoreCheckChanges = false;

	UpdateContexts();
}

void CBrushContextFilterDlg::OnInvert()
{
	//run through and check all items
	uint32 nNumItems = GetContextList()->GetItemCount();

	m_bIgnoreCheckChanges = true;

	for(uint32 nCurrItem = 0; nCurrItem < nNumItems; nCurrItem++)
	{
		GetContextList()->SetCheck(nCurrItem, !GetContextList()->GetCheck(nCurrItem));
	}

	m_bIgnoreCheckChanges = false;

	UpdateContexts();
}

void CBrushContextFilterDlg::OnItemStateChanged(NMHDR * pNotifyStruct, LRESULT * pResult)
{
	//since windows controls can do absolutely nothing right, we need to handle the checkbox
	//changing so it will apply it to all selected nodes to make UI much better
	NMLISTVIEW* pChange = (NMLISTVIEW*)pNotifyStruct;

	if(m_bIgnoreCheckChanges)
		return;

	m_bIgnoreCheckChanges = true;

	//we need to determine if the changed value is the image state
	if((pChange->uNewState & LVIS_STATEIMAGEMASK) != (pChange->uOldState & LVIS_STATEIMAGEMASK) && (pChange->iItem != -1))
	{
		//see if this item is even selected
		if(GetContextList()->GetItemState(pChange->iItem, LVIS_SELECTED) == 0)
		{
			//we weren't selected, so we need to clear any current selection and select this one
			POSITION Pos = GetContextList()->GetFirstSelectedItemPosition();

			while(Pos)
			{
				int nItem = GetContextList()->GetNextSelectedItem(Pos);
				GetContextList()->SetItemState(nItem, 0, LVIS_SELECTED);
			}

			//and select us
			GetContextList()->SetItemState(pChange->iItem, LVIS_SELECTED, LVIS_SELECTED);
			GetContextList()->SetSelectionMark(pChange->iItem);
		}

		//this is a change to the check, we need to apply this change to ALL selections
		BOOL bCheck = !GetContextList()->GetCheck(pChange->iItem);

		//don't bother setting it on the current item since the control will handle this already
		//but run through all the selections
		POSITION Pos = GetContextList()->GetFirstSelectedItemPosition();

		while(Pos)
		{
			int nItem = GetContextList()->GetNextSelectedItem(Pos);
			GetContextList()->SetCheck(nItem, bCheck);
		}
	}

	UpdateContexts();

	m_bIgnoreCheckChanges = false;
}

bool CBrushContextFilterDlg::FillPresetList()
{
	//clear out any old data
	GetPresetCombo()->ResetContent();

	//get the preset string list
	CString sPresetList = ::GetApp()->GetOptions().GetStringValue(PRESET_LIST_KEY);

	while(!sPresetList.IsEmpty())
	{
		CString sPreset = NextPresetString(sPresetList);
		sPreset.TrimLeft();
		sPreset.TrimRight();

		if(!sPreset.IsEmpty())
		{
			GetPresetCombo()->AddString(sPreset);
		}
	}

	return true;
}

void CBrushContextFilterDlg::OnAddPreset()
{
	//prompt the user for a name
	CStringDlg Dlg;
	Dlg.m_bAllowLetters = TRUE;
	GetPresetCombo()->GetWindowText(Dlg.m_EnteredText);
	if(Dlg.DoModal(IDS_OBJSEL_ADDPRESETTITLE, IDS_OBJSEL_ADDPRESETTEXT) != IDOK)
	{
		return;
	}

	//alright, now lets get our list and add our preset onto it, which is , delimited
	CString sPresetList = ::GetApp()->GetOptions().GetStringValue(PRESET_LIST_KEY);

	CString sPresetWithEnd = Dlg.m_EnteredText + ',';

	//see if one already exists
	CString sUpperList(sPresetList);
	CString sUpperVal(sPresetWithEnd);
	sUpperList.MakeUpper();
	sUpperVal.MakeUpper();

	if(sUpperList.Find(sUpperVal) == -1)
	{
		//it is new, add it onto our list and save it out
		sPresetList += sPresetWithEnd;
		::GetApp()->GetOptions().SetStringValue(PRESET_LIST_KEY, sPresetList);
	}

	//and now we need to save our actual string out.
	CString sPreset;
	AddPresetInt(sPreset, CURRENT_PRESET_VERSION);

	//run through and find all checked items, and add them to the list
	for(uint32 nCurrItem = 0; nCurrItem < GetContextList()->GetItemCount(); nCurrItem++)
	{
		if(GetContextList()->GetCheck(nCurrItem))
		{
			AddPresetString(sPreset, GetContextList()->GetItemText(nCurrItem, 0));
		}
	}

	//and now save our preset
	::GetApp()->GetOptions().SetStringValue(Dlg.m_EnteredText, sPreset);

	FillPresetList();

	//select that item
	int nToSel = GetPresetCombo()->FindString(-1, Dlg.m_EnteredText);
	if(nToSel != CB_ERR)
	{
		GetPresetCombo()->SetCurSel(nToSel);
	}

	UpdateToolbar(true);
}

void CBrushContextFilterDlg::OnRemovePreset()
{
	int nSel = GetPresetCombo()->GetCurSel();

	//can't do much else without a selection
	if(nSel == CB_ERR)
		return;

	CString sSelText;
	GetPresetCombo()->GetLBText(nSel, sSelText);

	//load in the list of presets
	CString sPresetList = ::GetApp()->GetOptions().GetStringValue(PRESET_LIST_KEY);

	//remove our preset from the list
	sPresetList.Replace(sSelText + ',', "");

	//save it back out
	::GetApp()->GetOptions().SetStringValue(PRESET_LIST_KEY, sPresetList);

	FillPresetList();

	UpdateToolbar(true);
}

void CBrushContextFilterDlg::OnPresetChanged() 
{
	int nSel = GetPresetCombo()->GetCurSel();

	//enable/disable the remove button accordingly
	GetRemovePresetButton()->EnableWindow((nSel == CB_ERR) ? FALSE : TRUE);

	//can't do much else without a selection
	if(nSel == CB_ERR)
		return;

	CString sSelText;
	GetPresetCombo()->GetLBText(nSel, sSelText);

	CString sPreset = ::GetApp()->GetOptions().GetStringValue(sSelText);

	int nVersion = NextPresetInt(sPreset);

	if(nVersion != CURRENT_PRESET_VERSION)
	{
		MessageBox("This preset is an incorrect version. Please remove this preset", "Invalid Version", MB_OK | MB_ICONEXCLAMATION);
		return;
	}

	//uncheck all items
	OnClear();

	//now read in the selections one at a time
	m_bIgnoreCheckChanges = true;

	while(!sPreset.IsEmpty())
	{
		CString sClass = NextPresetString(sPreset);

		LVFINDINFO FindInfo;
		FindInfo.flags	= LVFI_STRING;
		FindInfo.psz	= sClass;
		
		int nFind = GetContextList()->FindItem(&FindInfo);

		if(nFind != -1)
		{
			GetContextList()->SetCheck(nFind, TRUE);
		}
	}

	m_bIgnoreCheckChanges = false;

	UpdateContexts();

	UpdateToolbar(false);
}

//selects the preset with the given name, returns false if there is no such preset
bool CBrushContextFilterDlg::SelectPreset(const char* pszName)
{
	int nSel = GetPresetCombo()->FindString(-1, pszName);

	if(nSel == CB_ERR)
		return false;

	GetPresetCombo()->SetCurSel(nSel);
	OnPresetChanged();

	return true;
}
