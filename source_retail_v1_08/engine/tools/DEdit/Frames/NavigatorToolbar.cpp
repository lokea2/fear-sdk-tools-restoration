// The toolbar with the list of the stored navigator positions.

#include "bdefs.h"
#include "dedit.h"
#include "navigatortoolbar.h"
#include "navigator.h"

IMPLEMENT_DYNAMIC(CNavToolbar, CDEditToolbar)

BEGIN_MESSAGE_MAP(CNavToolbar, CDEditToolbar)
END_MESSAGE_MAP()

CNavToolbar::CNavToolbar() :
	m_pPositions(NULL)
{
}

CNavToolbar::~CNavToolbar()
{
}

bool CNavToolbar::CreateList(CComboBox* pList, UINT nListID, UINT nSpaceID, UINT nAfterID, int nWidth)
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

	rcItem.left += 2;
	rcItem.right -= 4;
	if(rcItem.left >= rcItem.right)
		return false;

	CRect rcList = rcItem;
	rcList.bottom += 100;
	pList->Create(WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST, rcList, this, nListID);
	pList->EnableWindow(FALSE);
	pList->SetFont(GetFont());

	// Center the list on the bar
	CRect rcClient;
	pList->GetClientRect(&rcClient);
	int nOffset = (rcItem.Height() - rcClient.Height()) / 2;
	CRect rcCentered(rcItem);
	rcCentered.top += nOffset;
	rcCentered.bottom -= nOffset;
	pList->MoveWindow(&rcCentered);

	return true;
}

bool CNavToolbar::Init()
{
	SendMessage(TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);

	if(!CreateList(&m_PositionList, IDC_NAVIGATOR_COMBO, 1001, ID_NAVIGATOR_COMBO_AFTER, 150))
		return false;

	return true;
}

void CNavToolbar::SetCurSel(int nIndex)
{
	if(nIndex < m_PositionList.GetCount())
		m_PositionList.SetCurSel(nIndex);
}

// Shows the names of the positions
void CNavToolbar::UpdateList(CNavigatorPosArray* pPositions)
{
	if(!pPositions)
		return;

	// Keep the selection if the positions belong to the same world
	int nCurSel = 0;
	if(m_pPositions == pPositions)
		nCurSel = m_PositionList.GetCurSel();

	m_PositionList.ResetContent();
	for(uint32 nCurrPos = 0; nCurrPos < pPositions->GetSize(); nCurrPos++)
		m_PositionList.AddString((*pPositions)[nCurrPos]->GetDescription());

	if(m_PositionList.GetCount())
	{
		m_PositionList.SetCurSel(nCurSel);
		m_PositionList.EnableWindow(TRUE);
	}
	else
	{
		m_PositionList.EnableWindow(FALSE);
	}

	m_pPositions = pPositions;
}
