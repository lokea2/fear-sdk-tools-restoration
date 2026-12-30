// ComboBoxToolbar.cpp : implementation of the CComboBoxToolbar class
//

#include "stdafx.h"
#include "ComboBoxToolbar.h"

IMPLEMENT_DYNAMIC(CComboBoxToolbar, CMPToolbar)

CComboBoxToolbar::CComboBoxToolbar()
{
}

CComboBoxToolbar::~CComboBoxToolbar()
{
}

BEGIN_MESSAGE_MAP(CComboBoxToolbar, CMPToolbar)
END_MESSAGE_MAP()

bool CComboBoxToolbar::CreateComboBox(CComboBox* pComboBox, UINT nComboID, UINT nSeparatorID,
	UINT nInsertAfterID, int nWidth)
{
	int nIndex = CommandToIndex(nInsertAfterID);

	TBBUTTON button;
	memset(&button, 0, sizeof(button));
	button.iBitmap = nWidth;
	button.idCommand = nSeparatorID;
	button.fsState = TBSTATE_INDETERMINATE;
	button.fsStyle = TBSTYLE_SEP;
	button.dwData = 0;
	button.iString = -1;
	if (!GetToolBarCtrl().InsertButton(nIndex + 1, &button))
		return false;

	nIndex = CommandToIndex(nSeparatorID);
	if (nIndex == -1)
		return false;

	CRect rcItem;
	GetItemRect(nIndex, &rcItem);
	rcItem.left += 2;
	rcItem.right -= 2;
	if (rcItem.left >= rcItem.right)
		return false;

	CRect rcCombo = rcItem;
	rcCombo.bottom += 100;
	pComboBox->Create(WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST, rcCombo, this, nComboID);
	pComboBox->EnableWindow(FALSE);
	pComboBox->SetFont(GetFont());

	CRect rcClient;
	pComboBox->GetClientRect(&rcClient);
	int nOffset = (rcItem.Height() - rcClient.Height()) / 2;
	CRect rcMove = rcItem;
	rcMove.top += nOffset;
	rcMove.bottom -= nOffset;
	pComboBox->MoveWindow(&rcMove);
	return true;
}
