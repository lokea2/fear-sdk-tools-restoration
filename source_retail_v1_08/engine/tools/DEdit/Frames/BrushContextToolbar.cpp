// The toolbar with the lists of the brush contexts.

#include "bdefs.h"
#include "dedit.h"
#include "brushcontexttoolbar.h"
#include "brushcontextfilterdlg.h"
#include "objectselfilterdlg.h"
#include "edithelpers.h"

IMPLEMENT_DYNAMIC(CEditModeToolbar, CDEditToolbar)

BEGIN_MESSAGE_MAP(CEditModeToolbar, CDEditToolbar)
	ON_CBN_SELCHANGE(IDC_BRUSHFILTER_LIST, OnSelchangeFilter)
	ON_CBN_SELCHANGE(IDC_BRUSHCONTEXT_LIST, OnSelchangeContext)
END_MESSAGE_MAP()

CEditModeToolbar::CEditModeToolbar() :
	m_bUpdatingFilter(false),
	m_bUpdatingContext(false)
{
}

CEditModeToolbar::~CEditModeToolbar()
{
}

bool CEditModeToolbar::CreateList(CComboBox* pList, UINT nListID, UINT nSpaceID, UINT nAfterID, int nWidth)
{
	int nIndex = CommandToIndex(nAfterID);
	if(nIndex == -1)
		return false;

	// Make space for the list with a separator that is as wide
	TBBUTTON Button;
	memset(&Button, 0, sizeof(Button));
	Button.iBitmap = nWidth;
	Button.idCommand = nSpaceID;
	Button.fsState = TBSTATE_INDETERMINATE;
	Button.fsStyle = TBSTYLE_SEP;
	Button.dwData = 0;
	Button.iString = -1;
	if(!SendMessage(TB_INSERTBUTTON, nIndex + 1, (LPARAM)&Button))
		return false;

	nIndex = CommandToIndex(nSpaceID);
	if(nIndex == -1)
		return false;

	CRect rcItem;
	GetItemRect(nIndex, &rcItem);

	CRect rcList = rcItem;
	rcList.bottom += 100;
	pList->Create(WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST, rcList, this, nListID);
	pList->SetFont(GetFont());

	// Center the list on the bar
	CRect rcClient;
	pList->GetClientRect(&rcClient);
	int nOffset = (rcItem.Height() - rcClient.Height()) / 2;
	CRect rcCentered = rcItem;
	rcCentered.top += nOffset;
	rcCentered.bottom -= nOffset;
	pList->MoveWindow(rcCentered.left, rcCentered.top, rcCentered.Width(), rcCentered.Height());

	return true;
}

bool CEditModeToolbar::Init()
{
	SendMessage(TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);

	if(!CreateList(&m_ContextList, IDC_BRUSHCONTEXT_LIST, 4024, ID_BRUSHCONTEXT, 100))
		return false;

	if(!CreateList(&m_FilterList, IDC_BRUSHFILTER_LIST, 4023, ID_BRUSHFILTER, 100))
		return false;

	return true;
}

void CEditModeToolbar::CopyList(CComboBox* pDest, CComboBox* pSource, bool bRefill)
{
	if(!pSource)
		return;

	if(bRefill)
	{
		pDest->ResetContent();
		for(uint32 nCurrItem = 0; nCurrItem < pSource->GetCount(); nCurrItem++)
		{
			CString sItem;
			pSource->GetLBText(nCurrItem, sItem);
			pDest->AddString(sItem);
		}
	}

	pDest->SetCurSel(pSource->GetCurSel());
}

void CEditModeToolbar::UpdateFilterList(CComboBox* pSource, bool bRefill)
{
	m_bUpdatingFilter = true;
	CopyList(&m_FilterList, pSource, bRefill);
	m_bUpdatingFilter = false;
}

void CEditModeToolbar::UpdateContextList(CComboBox* pSource, bool bRefill)
{
	m_bUpdatingContext = true;
	CopyList(&m_ContextList, pSource, bRefill);
	m_bUpdatingContext = false;
}

void CEditModeToolbar::OnSelchangeFilter()
{
	if(m_bUpdatingFilter)
		return;

	int nItem = m_FilterList.GetCurSel();
	if(nItem == CB_ERR)
		return;

	CString sItem;
	m_FilterList.GetLBText(nItem, sItem);
	GetBrushContextFilterDlg()->SelectPreset(sItem);
}

void CEditModeToolbar::OnSelchangeContext()
{
	if(m_bUpdatingContext)
		return;

	int nItem = m_ContextList.GetCurSel();
	if(nItem == CB_ERR)
		return;

	CString sItem;
	m_ContextList.GetLBText(nItem, sItem);
	GetObjectSelFilterDlg()->SelectPreset(sItem);
}
