// FilterDlg.cpp : implementation of the CFilterDlg class
//

#include "stdafx.h"
#include <algorithm>
#include "resource.h"
#include "AssetView.h"
#include "AssetViewDoc.h"
#include "MainFrm.h"
#include "FilterDlg.h"
#include "MPFrameMgr.h"
#include "MPActiveScriptSite.h"
#include "TokenStringUtils.h"
#include "sys/win/mpstrconv.h"

IMPLEMENT_DYNAMIC(CFilterDlg, CMPFrameDialog)

//finds a condition or a value by its name
struct SNameLess
{
	template<class T> bool operator()(const T* pItem, LPCTSTR szName) const	{ return LTStrICmp(pItem->m_sName, szName) < 0; }
};

CFilterDlg::SCategory::~SCategory()
{
	uint32 nCount = m_aValues.size();
	for(uint32 nValue = 0; nValue < nCount; nValue++)
		delete m_aValues[nValue];
}

CFilterDlg::CFilterDlg(CWnd* pParent)
	: CMPFrameDialog(IDD_FILTER, pParent),
	m_pDocument(NULL),
	m_pTabCtrl(NULL),
	m_pValue(NULL)
{
	NONCLIENTMETRICS Metrics = { 0 };
	Metrics.cbSize = sizeof(Metrics);
	SystemParametersInfo(SPI_GETNONCLIENTMETRICS, 0, &Metrics, 0);
	LTStrCpy(Metrics.lfStatusFont.lfFaceName, "Courier New", LTARRAYSIZE(Metrics.lfStatusFont.lfFaceName));
	m_Font.CreateFontIndirect(&Metrics.lfStatusFont);
}

CFilterDlg::~CFilterDlg()
{
	uint32 nCount = m_aCategories.size();
	for(uint32 nCategory = 0; nCategory < nCount; nCategory++)
		delete m_aCategories[nCategory];
}

void CFilterDlg::DoDataExchange(CDataExchange* pDX)
{
	CMPFrameDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_SCRIPT, m_ScriptEdit);
	DDX_Control(pDX, IDC_FILTER_TREE, m_Tree);
	DDX_Control(pDX, IDC_FILTER_RUN, m_FilterButton);
	DDX_Control(pDX, IDC_SCRIPT_RUN, m_RunButton);
	DDX_Control(pDX, IDC_SCRIPT_LOAD, m_LoadButton);
	DDX_Control(pDX, IDC_SCRIPT_LANGUAGE, m_LanguageCombo);
	DDX_Control(pDX, IDC_VALUE_COMBO, m_ValueCombo);
	DDX_Control(pDX, IDC_VALUE_EDIT, m_ValueEdit);
	DDX_Control(pDX, IDC_FILTER_RESET, m_ResetButton);
	DDX_Control(pDX, IDC_SCRIPT_CREATE, m_CreateButton);
	DDX_Control(pDX, IDC_SCRIPT_SAVE, m_SaveButton);
}

BEGIN_MESSAGE_MAP(CFilterDlg, CMPFrameDialog)
	ON_NOTIFY(TVN_SELCHANGED, IDC_FILTER_TREE, OnSelchangedTree)
	ON_BN_CLICKED(IDC_FILTER_RESET, OnReset)
	ON_BN_CLICKED(IDC_FILTER_RUN, OnFilter)
	ON_BN_CLICKED(IDC_SCRIPT_CREATE, OnCreateScript)
	ON_BN_CLICKED(IDC_SCRIPT_RUN, OnRunScript)
	ON_BN_CLICKED(IDC_SCRIPT_LOAD, OnLoadScript)
	ON_BN_CLICKED(IDC_SCRIPT_SAVE, OnSaveScript)
END_MESSAGE_MAP()

BOOL CFilterDlg::OnInitDialog()
{
	CMPFrameDialog::OnInitDialog();

	CreateImages();
	m_Tree.CreateStateImages();
	CreateCategories();

	m_LanguageCombo.AddString("JScript");
	m_LanguageCombo.AddString("VBScript");
	m_LanguageCombo.SetCurSel(0);

	m_ScriptEdit.SetFont(&m_Font);
	m_ScriptEdit.SetTabStops(16);

	char szScript[] = "function OnBeginFilter()\r\n{\r\n}\r\n\r\nfunction OnFilter( objResource )\r\n{\r\n\treturn true;\r\n}\r\n\r\nfunction OnEndFilter()\r\n{\r\n}\r\n";
	m_ScriptEdit.SetWindowText(szScript);
	return TRUE;
}

bool CFilterDlg::CreateLayout()
{
	CRect rcClient;
	GetClientRect(&rcClient);

	CMPFrameContainer* pRoot = NULL;
	if(!CMPFrameMgr::GetSingleton().CreateContainer(NULL, this, rcClient, CMPFrameLayout::eLayout_Border, &pRoot))
		return false;

	m_pContainer = pRoot;
	m_pContainer->SetMargins(11, 11, 11, 11);

	CMPFrameTabContainer* pTabContainer = NULL;
	if(!CMPFrameMgr::GetSingleton().CreateTabContainer(m_pContainer, pRoot, rcClient, 0, 256, &pTabContainer))
		return false;

	m_pTabCtrl = pTabContainer->GetTabCtrl();

	//the tree, the control for the value is below it and the buttons are at the right
	CMPFrameContainer* pContainer = NULL;
	if(!CMPFrameMgr::GetSingleton().CreateTabItemContainer(m_pContainer, pTabContainer, "Basic", 0, CMPFrameLayout::eLayout_Border, &pContainer))
		return false;

	CMPFrameContainer* pTab = pContainer;
	if(!CMPFrameMgr::GetSingleton().CreateContainer(m_pContainer, pTab, rcClient, CMPFrameLayout::eLayout_Border, &pContainer))
		return false;
	pContainer->AddControl(new CMPFrameControlWnd(m_Tree.GetSafeHwnd()));

	CMPFrameContainer* pLeft = pContainer;
	if(!CMPFrameMgr::GetSingleton().CreateContainer(m_pContainer, pLeft, rcClient, CMPFrameLayout::eLayout_Border, &pContainer))
		return false;
	pContainer->SetMargins(0, 4, 0, 0);
	pContainer->AddControl(new CMPFrameControlWnd(m_ValueEdit.GetSafeHwnd()));
	pContainer->AddControl(new CMPFrameControlWnd(m_ValueCombo.GetSafeHwnd()));
	pLeft->AddControl(pContainer);
	pContainer = pLeft;
	((CMPFrameLayoutBorder*)pContainer->GetLayout())->SetPosition(pContainer->GetNumControls() - 1, CMPFrameLayoutBorder::ePosition_Bottom);

	pTab->AddControl(pContainer);
	pContainer = pTab;
	if(!CMPFrameMgr::GetSingleton().CreateContainer(m_pContainer, pContainer, rcClient, CMPFrameLayout::eLayout_Absolute, &pContainer))
		return false;
	pContainer->AddControl(new CMPFrameControlWnd(m_FilterButton.GetSafeHwnd()));
	pContainer->AddControl(new CMPFrameControlWnd(m_ResetButton.GetSafeHwnd()));
	pContainer->AddControl(new CMPFrameControlWnd(m_CreateButton.GetSafeHwnd()));
	pTab->AddControl(pContainer);
	pContainer = pTab;
	((CMPFrameLayoutBorder*)pContainer->GetLayout())->SetPosition(pContainer->GetNumControls() - 1, CMPFrameLayoutBorder::ePosition_Right);

	//the script, the language is below it
	pContainer = NULL;
	if(!CMPFrameMgr::GetSingleton().CreateTabItemContainer(m_pContainer, pTabContainer, "Advanced", 0, CMPFrameLayout::eLayout_Border, &pContainer))
		return false;

	pTab = pContainer;
	if(!CMPFrameMgr::GetSingleton().CreateContainer(m_pContainer, pTab, rcClient, CMPFrameLayout::eLayout_Border, &pContainer))
		return false;
	pContainer->AddControl(new CMPFrameControlWnd(m_ScriptEdit.GetSafeHwnd()));

	pLeft = pContainer;
	if(!CMPFrameMgr::GetSingleton().CreateContainer(m_pContainer, pLeft, rcClient, CMPFrameLayout::eLayout_Border, &pContainer))
		return false;
	pContainer->SetMargins(0, 0, 0, 4);
	pContainer->AddControl(new CMPFrameControlWnd(m_LanguageCombo.GetSafeHwnd()));
	((CMPFrameLayoutBorder*)pContainer->GetLayout())->SetPosition(pContainer->GetNumControls() - 1, CMPFrameLayoutBorder::ePosition_Top);
	pLeft->AddControl(pContainer);
	pContainer = pLeft;
	((CMPFrameLayoutBorder*)pContainer->GetLayout())->SetPosition(pContainer->GetNumControls() - 1, CMPFrameLayoutBorder::ePosition_Top);

	pTab->AddControl(pContainer);
	pContainer = pTab;
	if(!CMPFrameMgr::GetSingleton().CreateContainer(m_pContainer, pContainer, rcClient, CMPFrameLayout::eLayout_Absolute, &pContainer))
		return false;
	pContainer->AddControl(new CMPFrameControlWnd(m_RunButton.GetSafeHwnd()));
	pContainer->AddControl(new CMPFrameControlWnd(m_LoadButton.GetSafeHwnd()));
	pContainer->AddControl(new CMPFrameControlWnd(m_SaveButton.GetSafeHwnd()));
	pTab->AddControl(pContainer);
	pContainer = pTab;
	((CMPFrameLayoutBorder*)pContainer->GetLayout())->SetPosition(pContainer->GetNumControls() - 1, CMPFrameLayoutBorder::ePosition_Right);

	pRoot->AddControl(pTabContainer);

	//the grip is in the lower right corner
	m_SizeGrip.Create(WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | SBS_SIZEGRIP | SBS_SIZEBOXBOTTOMRIGHTALIGN, CRect(0, 0, GetSystemMetrics(SM_CXHTHUMB), GetSystemMetrics(SM_CYVTHUMB)), m_pContainer, 100);

	int nWidth = rcClient.Width();
	int nHeight = rcClient.Height();

	if(::IsWindow(m_SizeGrip.GetSafeHwnd()))
	{
		RECT rcGrip;
		m_SizeGrip.GetWindowRect(&rcGrip);
		m_SizeGrip.SetWindowPos(NULL, nWidth - (rcGrip.right - rcGrip.left), nHeight - (rcGrip.bottom - rcGrip.top), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
		m_SizeGrip.ShowWindow(IsZoomed() ? SW_HIDE : SW_SHOW);
	}

	if(m_pContainer)
		m_pContainer->SetRect(CRect(0, 0, nWidth, nHeight));

	CMPFrameMgr::GetSingleton().Load(m_pContainer, this, "CFilterDlg");
	return true;
}

void CFilterDlg::SaveLayout()
{
	CMPFrameMgr::GetSingleton().Save(m_pContainer, this, "CFilterDlg");
}

//the pictures for the conditions and for the values
bool CFilterDlg::CreateImages()
{
	m_ImageList.Create(16, 16, ILC_COLOR32 | ILC_MASK, 2, 0);
	m_ImageList.SetBkColor(GetSysColor(COLOR_WINDOW));

	HICON hIcon = (HICON)LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_FILTER_CATEGORY), IMAGE_ICON, 16, 16, 0);
	if(hIcon)
	{
		m_ImageList.Add(hIcon);
		DestroyIcon(hIcon);
	}

	hIcon = (HICON)LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_FILTER_VALUE), IMAGE_ICON, 16, 16, 0);
	if(hIcon)
	{
		m_ImageList.Add(hIcon);
		DestroyIcon(hIcon);
	}

	m_Tree.SetImageList(&m_ImageList, TVSIL_NORMAL);
	return true;
}

bool CFilterDlg::CreateCategories()
{
	AddValue("Name", "Value", "");
	AddValue("Name", "Whole Word", "True|False", 1);
	AddValue("Name", "Case-Sensitive", "True|False", 1);
	AddValue("Type", "Value", "");
	AddValue("Type", "Whole Word", "True|False", 1);
	AddValue("Type", "Case-Sensitive", "True|False", 1);
	AddValue("Size This", "Value", "0");
	AddValue("Size This", "Operator", "Less Than (<)|Less Than And Equal To (<=)|Equal To (==)|Greater Than And Equal To (>=)|Greater Than (>)|Not Equal (!=)", 2);
	AddValue("Size All", "Value", "0");
	AddValue("Size All", "Operator", "Less Than (<)|Less Than And Equal To (<=)|Equal To (==)|Greater Than And Equal To (>=)|Greater Than (>)|Not Equal (!=)", 2);
	AddValue("Depends On", "Value", "");
	AddValue("Depends On", "Whole Word", "True|False", 1);
	AddValue("Depends On", "Case-Sensitive", "True|False", 1);
	AddValue("Depends On", "Recursive", "True|False", 1);
	AddValue("Depends On Count", "Value", "0");
	AddValue("Depends On Count", "Operator", "Less Than (<)|Less Than And Equal To (<=)|Equal To (==)|Greater Than And Equal To (>=)|Greater Than (>)|Not Equal (!=)", 2);
	AddValue("Used By", "Value", "");
	AddValue("Used By", "Whole Word", "True|False", 1);
	AddValue("Used By", "Case-Sensitive", "True|False", 1);
	AddValue("Used By", "Recursive", "True|False", 1);
	AddValue("Used By Count", "Value", "0");
	AddValue("Used By Count", "Operator", "Less Than (<)|Less Than And Equal To (<=)|Equal To (==)|Greater Than And Equal To (>=)|Greater Than (>)|Not Equal (!=)", 2);
	AddValue("Exists as Resource", "Value", "True|False", 0);
	return true;
}

bool CFilterDlg::AddCategory(LPCTSTR szName, SCategory** ppCategory)
{
	TCategoryList::iterator itCategory = std::lower_bound(m_aCategories.begin(), m_aCategories.end(), szName, SNameLess());
	if((itCategory != m_aCategories.end()) && LTStrIEquals((*itCategory)->m_sName, szName))
	{
		*ppCategory = *itCategory;
		return true;
	}

	*ppCategory = new SCategory(szName);
	m_aCategories.insert(itCategory, *ppCategory);

	(*ppCategory)->m_hItem = m_Tree.InsertItem(szName, 0, 0, TVI_ROOT, TVI_LAST);
	m_Tree.SetItemState((*ppCategory)->m_hItem, INDEXTOSTATEIMAGEMASK(1), TVIS_STATEIMAGEMASK);
	return true;
}

bool CFilterDlg::AddValue(LPCTSTR szCategory, LPCTSTR szName, LPCTSTR szValue)
{
	SCategory* pCategory = NULL;
	if(!AddCategory(szCategory, &pCategory))
		return false;

	TValueList::iterator itValue = std::lower_bound(pCategory->m_aValues.begin(), pCategory->m_aValues.end(), szName, SNameLess());
	if((itValue != pCategory->m_aValues.end()) && LTStrIEquals((*itValue)->m_sName, szName))
		return false;

	SValue* pValue = new SValue(szName, szValue);
	pCategory->m_aValues.insert(itValue, pValue);

	HTREEITEM hItem = m_Tree.InsertItem(szName, 1, 1, pCategory->m_hItem, TVI_LAST);
	m_Tree.SetItemData(hItem, (DWORD_PTR)pValue);
	return true;
}

bool CFilterDlg::AddValue(LPCTSTR szCategory, LPCTSTR szName, LPCTSTR szChoices, int nDefault)
{
	SCategory* pCategory = NULL;
	if(!AddCategory(szCategory, &pCategory))
		return false;

	TValueList::iterator itValue = std::lower_bound(pCategory->m_aValues.begin(), pCategory->m_aValues.end(), szName, SNameLess());
	if((itValue != pCategory->m_aValues.end()) && LTStrIEquals((*itValue)->m_sName, szName))
		return false;

	std::vector<CString> aChoices;
	TokenizeString(szChoices, aChoices, "|");
	nDefault = LTMAX(0, LTMIN((int)aChoices.size() - 1, nDefault));

	SValue* pValue = new SValue(szName, aChoices.empty() ? "" : (LPCTSTR)aChoices[nDefault]);
	pValue->m_aChoices.insert(pValue->m_aChoices.end(), aChoices.begin(), aChoices.end());
	pCategory->m_aValues.insert(itValue, pValue);

	HTREEITEM hItem = m_Tree.InsertItem(szName, 1, 1, pCategory->m_hItem, TVI_LAST);
	m_Tree.SetItemData(hItem, (DWORD_PTR)pValue);
	return true;
}

bool CFilterDlg::FindValue(SCategory* pCategory, LPCTSTR szName, SValue** ppValue)
{
	*ppValue = NULL;
	if(!pCategory)
	{
#line 456
		LTASSERT(pCategory, "Invalid category pointer");
		return false;
	}

	TValueList::iterator itValue = std::lower_bound(pCategory->m_aValues.begin(), pCategory->m_aValues.end(), szName, SNameLess());
	if((itValue == pCategory->m_aValues.end()) || !LTStrIEquals((*itValue)->m_sName, szName))
		return false;

	*ppValue = *itValue;
	return true;
}

//the operator is between the brackets, "Less Than (<)"
void CFilterDlg::GetOperator(LPCTSTR szText, CString& sOperator)
{
	sOperator = szText;

	int nBegin = sOperator.Find('(');
	if(nBegin == -1)
		return;
	int nEnd = sOperator.Find(')');
	if(nEnd == -1)
		return;
	sOperator = sOperator.Mid(nBegin + 1, nEnd - nBegin - 1);
}

//a regular expression of JScript
void CFilterDlg::GetSearchExpression(LPCTSTR szText, bool bWholeWord, bool bCaseSensitive, CString& sExpression)
{
	sExpression = szText;
	if(bWholeWord)
	{
		sExpression = "\\b" + sExpression;
		sExpression += "\\b";
	}

	sExpression = "/" + sExpression;
	sExpression += "/";
	if(!bCaseSensitive)
		sExpression += "i";
}

//adds the test for one condition to the function OnFilter
void CFilterDlg::FilterScriptAddCategory(CString& sScript, SCategory* pCategory)
{
	if(!pCategory)
	{
#line 522
		LTASSERT(pCategory, "Invalid Category Pointer");
		return;
	}

	if(LTStrIEquals(pCategory->m_sName, "Name"))
	{
		SValue* pValue = NULL;
		FindValue(pCategory, "Value", &pValue);
		SValue* pWholeWord = NULL;
		FindValue(pCategory, "Whole Word", &pWholeWord);
		SValue* pCaseSensitive = NULL;
		FindValue(pCategory, "Case-Sensitive", &pCaseSensitive);

		CString sExpression;
		GetSearchExpression(pValue->m_sValue, LTStrIEquals(pWholeWord->m_sValue, "True"), LTStrIEquals(pCaseSensitive->m_sValue, "True"), sExpression);

		sScript += "\tif( objResource.GetName().search(";
		sScript += sExpression;
		sScript += ") == -1 )\r\n\t\treturn false;\r\n\r\n";
	}
	else if(LTStrIEquals(pCategory->m_sName, "Type"))
	{
		SValue* pValue = NULL;
		FindValue(pCategory, "Value", &pValue);
		SValue* pWholeWord = NULL;
		FindValue(pCategory, "Whole Word", &pWholeWord);
		SValue* pCaseSensitive = NULL;
		FindValue(pCategory, "Case-Sensitive", &pCaseSensitive);

		CString sExpression;
		GetSearchExpression(pValue->m_sValue, LTStrIEquals(pWholeWord->m_sValue, "True"), LTStrIEquals(pCaseSensitive->m_sValue, "True"), sExpression);

		sScript += "\tif( objResource.GetType().search(";
		sScript += sExpression;
		sScript += ") == -1 )\r\n\t\treturn false;\r\n\r\n";
	}
	else if(LTStrIEquals(pCategory->m_sName, "Size This"))
	{
		SValue* pValue = NULL;
		FindValue(pCategory, "Value", &pValue);
		SValue* pOperator = NULL;
		FindValue(pCategory, "Operator", &pOperator);

		CString sOperator;
		GetOperator(pOperator->m_sValue, sOperator);

		sScript += "\tobjThisSize = objResource.GetThisSize(ePlatformIndex_Source);\r\n";
		sScript += "\tif( !(objThisSize.GetSizeLow() ";
		sScript += sOperator;
		sScript += " ";
		sScript += pValue->m_sValue;
		sScript += ") )\r\n\t\treturn false;\r\n\r\n";
	}
	else if(LTStrIEquals(pCategory->m_sName, "Size All"))
	{
		SValue* pValue = NULL;
		FindValue(pCategory, "Value", &pValue);
		SValue* pOperator = NULL;
		FindValue(pCategory, "Operator", &pOperator);

		CString sOperator;
		GetOperator(pOperator->m_sValue, sOperator);

		sScript += "\tobjAllSize = objResource.GetAllSize(ePlatformIndex_Source);\r\n";
		sScript += "\tif( !(objAllSize.GetSizeLow() ";
		sScript += sOperator;
		sScript += " ";
		sScript += pValue->m_sValue;
		sScript += ") )\r\n\t\treturn false;\r\n\r\n";
	}
	else if(LTStrIEquals(pCategory->m_sName, "Depends On Count"))
	{
		SValue* pValue = NULL;
		FindValue(pCategory, "Value", &pValue);
		SValue* pOperator = NULL;
		FindValue(pCategory, "Operator", &pOperator);

		CString sOperator;
		GetOperator(pOperator->m_sValue, sOperator);

		sScript += "\tif( !(objResource.GetDependsOnCount() ";
		sScript += sOperator;
		sScript += " ";
		sScript += pValue->m_sValue;
		sScript += ") )\r\n\t\treturn false;\r\n\r\n";
	}
	else if(LTStrIEquals(pCategory->m_sName, "Depends On"))
	{
		SValue* pValue = NULL;
		FindValue(pCategory, "Value", &pValue);
		CString& sValue = pValue->m_sValue;
		sValue.Replace("\\", "\\\\");
		sValue.Replace("\"", "\\\"");
		SValue* pWholeWord = NULL;
		FindValue(pCategory, "Whole Word", &pWholeWord);
		SValue* pCaseSensitive = NULL;
		FindValue(pCategory, "Case-Sensitive", &pCaseSensitive);
		SValue* pRecursive = NULL;
		FindValue(pCategory, "Recursive", &pRecursive);

		sScript += "\tif( !objResource.DependsOn(\"";
		sScript += sValue;
		sScript += "\", ";
		sScript += pWholeWord->m_sValue.MakeLower();
		sScript += ", ";
		sScript += pCaseSensitive->m_sValue.MakeLower();
		sScript += ", ";
		sScript += pRecursive->m_sValue.MakeLower();
		sScript += ") )\r\n\t\treturn false;\r\n\r\n";
	}
	else if(LTStrIEquals(pCategory->m_sName, "Used By Count"))
	{
		SValue* pValue = NULL;
		FindValue(pCategory, "Value", &pValue);
		SValue* pOperator = NULL;
		FindValue(pCategory, "Operator", &pOperator);

		CString sOperator;
		GetOperator(pOperator->m_sValue, sOperator);

		sScript += "\tif( !(objResource.GetUsedByCount() ";
		sScript += sOperator;
		sScript += " ";
		sScript += pValue->m_sValue;
		sScript += ") )\r\n\t\treturn false;\r\n\r\n";
	}
	else if(LTStrIEquals(pCategory->m_sName, "Used By"))
	{
		SValue* pValue = NULL;
		FindValue(pCategory, "Value", &pValue);
		CString& sValue = pValue->m_sValue;
		sValue.Replace("\\", "\\\\");
		sValue.Replace("\"", "\\\"");
		SValue* pWholeWord = NULL;
		FindValue(pCategory, "Whole Word", &pWholeWord);
		SValue* pCaseSensitive = NULL;
		FindValue(pCategory, "Case-Sensitive", &pCaseSensitive);
		SValue* pRecursive = NULL;
		FindValue(pCategory, "Recursive", &pRecursive);

		sScript += "\tif( !objResource.UsedBy(\"";
		sScript += sValue;
		sScript += "\", ";
		sScript += pWholeWord->m_sValue.MakeLower();
		sScript += ", ";
		sScript += pCaseSensitive->m_sValue.MakeLower();
		sScript += ", ";
		sScript += pRecursive->m_sValue.MakeLower();
		sScript += ") )\r\n\t\treturn false;\r\n\r\n";
	}
	else if(LTStrIEquals(pCategory->m_sName, "Exists as Resource"))
	{
		SValue* pValue = NULL;
		FindValue(pCategory, "Value", &pValue);

		sScript += "\tif( objResource.ExistsAsResource() != ";
		sScript += pValue->m_sValue.MakeLower();
		sScript += " )\r\n\t\treturn false;\r\n\r\n";
	}
}

void CFilterDlg::SelectValue(SValue* pValue)
{
	if(m_pValue)
	{
		if(m_pValue->m_aChoices.empty())
			m_ValueEdit.GetWindowText(m_pValue->m_sValue);
		else
			m_ValueCombo.GetWindowText(m_pValue->m_sValue);
	}

	if(!pValue)
	{
		m_ValueEdit.ShowWindow(SW_SHOW);
		m_ValueEdit.EnableWindow(FALSE);
		m_ValueEdit.SetWindowText("");
		m_ValueCombo.ShowWindow(SW_HIDE);
	}
	else if(pValue->m_aChoices.empty())
	{
		m_ValueEdit.ShowWindow(SW_SHOW);
		m_ValueEdit.EnableWindow(TRUE);
		m_ValueCombo.ShowWindow(SW_HIDE);
		m_ValueEdit.SetWindowText(pValue->m_sValue);
	}
	else
	{
		m_ValueCombo.ShowWindow(SW_SHOW);
		m_ValueCombo.EnableWindow(TRUE);
		m_ValueEdit.ShowWindow(SW_HIDE);

		m_ValueCombo.ResetContent();
		uint32 nCount = pValue->m_aChoices.size();
		for(uint32 nChoice = 0; nChoice < nCount; nChoice++)
		{
			int nIndex = m_ValueCombo.AddString(pValue->m_aChoices[nChoice]);
			if(LTStrIEquals(pValue->m_aChoices[nChoice], pValue->m_sValue))
				m_ValueCombo.SetCurSel(nIndex);
		}
	}
	m_pValue = pValue;
}

void CFilterDlg::OnSelchangedTree(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMTREEVIEW pNMTreeView = (LPNMTREEVIEW)pNMHDR;
	*pResult = 0;
	SelectValue((SValue*)m_Tree.GetItemData(pNMTreeView->itemNew.hItem));
}

void CFilterDlg::OnReset()
{
	uint32 nCount = m_aCategories.size();
	for(uint32 nCategory = 0; nCategory < nCount; nCategory++)
	{
		SCategory* pCategory = m_aCategories[nCategory];
		if(!pCategory)
			continue;

		m_Tree.SetItemState(pCategory->m_hItem, INDEXTOSTATEIMAGEMASK(1), TVIS_STATEIMAGEMASK);

		uint32 nValues = pCategory->m_aValues.size();
		for(uint32 nValue = 0; nValue < nValues; nValue++)
		{
			SValue* pValue = pCategory->m_aValues[nValue];
			if(!pValue)
				continue;

			pValue->m_sValue = pValue->m_sDefault;
		}
	}

	if(m_pValue)
	{
		if(m_pValue->m_aChoices.empty())
		{
			m_ValueEdit.SetWindowText(m_pValue->m_sValue);
		}
		else
		{
			CString sText;
			uint32 nItems = m_ValueCombo.GetCount();
			for(uint32 nItem = 0; nItem < nItems; nItem++)
			{
				m_ValueCombo.GetLBText(nItem, sText);
				if(LTStrIEquals(sText, m_pValue->m_sValue))
				{
					m_ValueCombo.SetCurSel(nItem);
					break;
				}
			}
		}
	}
}

void CFilterDlg::OnFilter()
{
	if(!m_pDocument)
		return;

	if(m_pValue)
	{
		if(m_pValue->m_aChoices.empty())
			m_ValueEdit.GetWindowText(m_pValue->m_sValue);
		else
			m_ValueCombo.GetWindowText(m_pValue->m_sValue);
	}

	CString sScript;
	sScript += "function OnBeginFilter()\r\n{\r\n}\r\n\r\n";
	sScript += "function OnFilter( objResource )\r\n{\r\n";

	uint32 nCount = m_aCategories.size();
	for(uint32 nCategory = 0; nCategory < nCount; nCategory++)
	{
		SCategory* pCategory = m_aCategories[nCategory];
		if(pCategory)
		{
			UINT nState = (m_Tree.GetItemState(pCategory->m_hItem, TVIS_STATEIMAGEMASK) >> 12) & 0xF;
			if(nState == 2)
				FilterScriptAddCategory(sScript, pCategory);
		}
	}

	sScript += "\treturn true;\r\n}\r\n\r\n";
	sScript += "function OnEndFilter()\r\n{\r\n}\r\n";

	m_pDocument->FilterByScript(MPA2W(sScript), L"JScript");
	((CMainFrame*)AfxGetMainWnd())->UpdateStatusBar();
}

//shows the script of the tree on the other tab
void CFilterDlg::OnCreateScript()
{
	if(m_pValue)
	{
		if(m_pValue->m_aChoices.empty())
			m_ValueEdit.GetWindowText(m_pValue->m_sValue);
		else
			m_ValueCombo.GetWindowText(m_pValue->m_sValue);
	}

	CString sScript;
	sScript += "function OnBeginFilter()\r\n{\r\n}\r\n\r\n";
	sScript += "function OnFilter( objResource )\r\n{\r\n";

	uint32 nCount = m_aCategories.size();
	for(uint32 nCategory = 0; nCategory < nCount; nCategory++)
	{
		SCategory* pCategory = m_aCategories[nCategory];
		if(pCategory && (m_Tree.GetItemState(pCategory->m_hItem, TVIS_STATEIMAGEMASK) & TVIS_STATEIMAGEMASK) == INDEXTOSTATEIMAGEMASK(2))
			FilterScriptAddCategory(sScript, pCategory);
	}

	sScript += "\treturn true;\r\n}\r\n\r\n";
	sScript += "function OnEndFilter()\r\n{\r\n}\r\n";

	m_LanguageCombo.SetWindowText("JScript");
	m_ScriptEdit.SetWindowText(sScript);

	if(m_pTabCtrl)
	{
		NMHDR Notify;
		Notify.hwndFrom = m_pTabCtrl->GetSafeHwnd();
		Notify.idFrom = m_pTabCtrl->GetDlgCtrlID();
		Notify.code = TCN_SELCHANGE;
		m_pTabCtrl->SetCurSel(1);
		m_pTabCtrl->GetParent()->SendMessage(WM_NOTIFY, 0, (LPARAM)&Notify);
	}
}

void CFilterDlg::OnRunScript()
{
	if(!m_pDocument)
		return;

	CString sLanguage;
	m_LanguageCombo.GetWindowText(sLanguage);
	CString sScript;
	m_ScriptEdit.GetWindowText(sScript);

	m_pDocument->FilterByScript(MPA2W(sScript), MPA2W(sLanguage));
	((CMainFrame*)AfxGetMainWnd())->UpdateStatusBar();
}

void CFilterDlg::LoadScript(LPCTSTR szFile)
{
	HANDLE hFile = CreateFile(szFile, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if(hFile == INVALID_HANDLE_VALUE)
		return;

	DWORD dwSize = GetFileSize(hFile, NULL);
	char* pText = new char[dwSize + 2];
	memset(pText, 0, dwSize + 2);

	DWORD dwRead;
	if(!ReadFile(hFile, pText, dwSize, &dwRead, NULL))
	{
		delete[] pText;
		CloseHandle(hFile);
		return;
	}
	CloseHandle(hFile);

	if(dwSize > 4 && *(wchar_t*)pText == 0xFEFF)
		m_ScriptEdit.SetWindowText(MPW2A((wchar_t*)pText + 1));
	else
		m_ScriptEdit.SetWindowText(pText);
	delete[] pText;

	CMPActiveScriptSite ScriptSite;
	CString sLanguage;
	if(ScriptSite.GetLanguageFromExtension(szFile, sLanguage))
		m_LanguageCombo.SetWindowText(sLanguage);
}

void CFilterDlg::SaveScript(LPCTSTR szFile)
{
	CString sScript;
	m_ScriptEdit.GetWindowText(sScript);

	HANDLE hFile = CreateFile(szFile, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if(hFile == INVALID_HANDLE_VALUE)
		return;

	DWORD dwWritten;
	WriteFile(hFile, (LPCTSTR)sScript, sScript.GetLength(), &dwWritten, NULL);
	CloseHandle(hFile);
}

void CFilterDlg::OnLoadScript()
{
	CFileDialog FileDlg(TRUE, NULL, NULL, OFN_HIDEREADONLY | OFN_FILEMUSTEXIST | OFN_EXPLORER | OFN_ENABLESIZING, "All Files (*.*)|*.*||", this);
	switch(FileDlg.DoModal())
	{
	case IDOK:
		LoadScript(FileDlg.GetPathName());
		break;
	}
}

void CFilterDlg::OnSaveScript()
{
	CFileDialog FileDlg(FALSE, NULL, NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_EXPLORER | OFN_ENABLESIZING, "All Files (*.*)|*.*||", this);
	switch(FileDlg.DoModal())
	{
	case IDOK:
		SaveScript(FileDlg.GetPathName());
		break;
	}
}
