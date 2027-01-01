//------------------------------------------------------------------
//
//   MODULE  : FXPROPDLG.CPP
//
//   PURPOSE : Edits the properties of a key or of a prefab
//
//------------------------------------------------------------------

// Includes....

#include "stdafx.h"
#include "FxPropDlg.h"

// Defines....

// The height of one row, and the first id of the check boxes and of the controls (names ours)

#define PROP_ROW_HEIGHT			22
#define PROP_INHERIT_WIDTH		20
#define PROP_FIRST_INHERIT_ID	7000
#define PROP_FIRST_CTRL_ID		5000

BEGIN_MESSAGE_MAP(CFxPropDlg, CDialog)
	ON_WM_VSCROLL()
	ON_WM_MOUSEWHEEL()
	ON_BN_CLICKED(IDC_OPENPARENT, OnOpenParent)
	ON_BN_CLICKED(IDC_DISCONNECT, OnDisconnect)
END_MESSAGE_MAP()

CFxPropDlg::CFxPropDlg(const CEffectPropertySet *pPropertySet, CWnd* pParent) :
	CDialog(CFxPropDlg::IDD, pParent),
	m_PropertySet(*pPropertySet),
	m_nScrollPos(0),
	m_bScroll(false)
{
}

BOOL CFxPropDlg::OnInitDialog()
{
	m_ToolTip.Create(this);

	CDialog::OnInitDialog();

	// The buttons of the parent are only there if there is a parent

	bool bHasBase = m_PropertySet.GetBase() != NULL;
	GetDlgItem(IDC_OPENPARENT)->ShowWindow(bHasBase ? SW_SHOW : SW_HIDE);
	GetDlgItem(IDC_DISCONNECT)->ShowWindow(bHasBase ? SW_SHOW : SW_HIDE);

	return TRUE;
}

CRect CFxPropDlg::GetPropsRect()
{
	CRect rc;
	GetDlgItem(IDC_PROPERTIESRECT)->GetClientRect(&rc);
	GetDlgItem(IDC_PROPERTIESRECT)->ClientToScreen(&rc);
	ScreenToClient(&rc);

	return rc;
}

uint32 CFxPropDlg::GetNumVisibleRows()
{
	CRect rc = GetPropsRect();
	return rc.Height() / PROP_ROW_HEIGHT;
}

void CFxPropDlg::UpdateScrollBar()
{
	int nVisible = GetNumVisibleRows();
	int nMax = m_PropertySet.GetNumProps() - 1;

	SCROLLINFO si;
	si.cbSize = sizeof(si);
	si.fMask = SIF_ALL | SIF_DISABLENOSCROLL;
	si.nMin = 0;
	si.nMax = nMax;
	si.nPage = nVisible;
	si.nPos = m_nScrollPos;
	si.nTrackPos = m_nScrollPos;

	CScrollBar* pScroll = (CScrollBar*)GetDlgItem(IDC_PROPSCROLL);
	pScroll->EnableWindow(TRUE);
	pScroll->SetScrollInfo(&si);
	pScroll->EnableScrollBar(ESB_ENABLE_BOTH);

	bool bTop = m_nScrollPos <= 0;
	bool bBottom = m_nScrollPos > nMax - nVisible;

	if (bTop && bBottom)
		pScroll->EnableScrollBar(ESB_DISABLE_BOTH);
	else if (bTop)
		pScroll->EnableScrollBar(ESB_DISABLE_UP);
	else if (bBottom)
		pScroll->EnableScrollBar(ESB_DISABLE_DOWN);
}

bool CFxPropDlg::IsRowVisible(uint32 nRow)
{
	if ((int)nRow < m_nScrollPos)
		return false;
	if (nRow >= m_nScrollPos + GetNumVisibleRows())
		return false;
	return true;
}

BOOL CFxPropDlg::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	::SendMessage(m_hWnd, WM_VSCROLL, (zDelta <= 0) ? SB_LINEDOWN : SB_LINEUP, (LPARAM)GetDlgItem(IDC_PROPSCROLL)->GetSafeHwnd());

	return CDialog::OnMouseWheel(nFlags, zDelta, pt);
}

void CFxPropDlg::SaveValues()
{
	for (uint32 nRow = 0; nRow < m_PropertySet.GetNumProps(); nRow++)
	{
		CEffectProperty* pProp = m_PropertySet.GetPropertyDirect(nRow);
		CEffectPropertyCtrls* pCtrls = m_lstRows[nRow].m_pCtrls;

		if (pProp && pCtrls)
		{
			if (!pProp->GetDesc()->m_bFunctionCurve)
				pCtrls->GetValue(pProp, 0);

			ValidateProperty(pProp);
		}
	}
}

void CFxPropDlg::LoadValue(uint32 nRow)
{
	if (nRow < m_PropertySet.GetNumProps())
	{
		CEffectProperty* pProp = m_PropertySet.GetProperty(nRow);
		CEffectPropertyCtrls* pCtrls = m_lstRows[nRow].m_pCtrls;

		if (pProp && pCtrls && !pProp->GetDesc()->m_bFunctionCurve)
			pCtrls->SetValue(pProp, 0);
	}
}

void CFxPropDlg::LoadValues()
{
	for (uint32 nRow = 0; nRow < m_PropertySet.GetNumProps(); nRow++)
	{
		LoadValue(nRow);
	}
}

void CFxPropDlg::MoveRow(uint32 nRow, int nOffset)
{
	if (nRow < m_lstRows.size())
	{
		if (m_lstRows[nRow].m_pCtrls)
			m_lstRows[nRow].m_pCtrls->Move(0, nOffset);

		CButton* pInherit = m_lstRows[nRow].m_pInherit;
		if (pInherit)
		{
			CRect rc;
			pInherit->GetClientRect(&rc);
			pInherit->ClientToScreen(&rc);
			pInherit->GetParent()->ScreenToClient(&rc);
			pInherit->MoveWindow(rc.left, rc.top + nOffset, rc.Width(), rc.Height(), FALSE);
		}
	}
}

void CFxPropDlg::ShowRow(uint32 nRow)
{
	if (nRow < m_lstRows.size())
	{
		bool bVisible = IsRowVisible(nRow);

		if (m_lstRows[nRow].m_pCtrls)
			m_lstRows[nRow].m_pCtrls->Show(bVisible);

		CButton* pInherit = m_lstRows[nRow].m_pInherit;
		if (pInherit)
			pInherit->ShowWindow(bVisible ? SW_SHOW : SW_HIDE);
	}
}

bool CFxPropDlg::EnableRow(uint32 nRow)
{
	if (nRow >= m_PropertySet.GetNumProps())
		return false;

	CEffectProperty* pProp = m_PropertySet.GetProperty(nRow);
	if (!pProp)
		return false;

	// A property without a value of its own comes from the parent

	bool bInherited = m_PropertySet.GetPropertyDirect(nRow) == NULL;

	if (m_lstRows[nRow].m_pCtrls && !pProp->GetDesc()->m_bFunctionCurve)
		m_lstRows[nRow].m_pCtrls->Enable(!bInherited);

	if (m_lstRows[nRow].m_pInherit)
		m_lstRows[nRow].m_pInherit->SetCheck(bInherited);

	return true;
}

void CFxPropDlg::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	if (!m_bScroll)
	{
		CDialog::OnVScroll(nSBCode, nPos, pScrollBar);
		return;
	}

	int nVisible = GetNumVisibleRows();
	int nDelta;

	switch (nSBCode)
	{
		case SB_PAGEUP :
			nDelta = -nVisible;
			break;

		case SB_PAGEDOWN :
			nDelta = nVisible;
			break;

		case SB_LINEUP :
			nDelta = -1;
			break;

		case SB_LINEDOWN :
			nDelta = 1;
			break;

		case SB_THUMBTRACK :
			nDelta = nPos - m_nScrollPos;
			break;

		default :
			CDialog::OnVScroll(nSBCode, nPos, pScrollBar);
			return;
	}

	int nMax = (int)m_PropertySet.GetNumProps() - nVisible;
	nDelta = LTCLAMP(nDelta, -m_nScrollPos, nMax - m_nScrollPos);

	if (nDelta)
	{
		m_nScrollPos += nDelta;
		UpdateScrollBar();

		CRect rc = GetPropsRect();
		int nOffset = -nDelta * PROP_ROW_HEIGHT;

		for (uint32 nRow = 0; nRow < m_PropertySet.GetNumProps(); nRow++)
		{
			MoveRow(nRow, nOffset);
			ShowRow(nRow);
		}

		Invalidate();
		CDialog::OnVScroll(nSBCode, nPos, pScrollBar);
	}
}

void CFxPropDlg::OnDisconnect()
{
	if (!m_PropertySet.GetBase())
		return;

	m_PropertySet.Disconnect();

	for (uint32 nRow = 0; nRow < m_PropertySet.GetNumProps(); nRow++)
	{
		delete m_lstRows[nRow].m_pInherit;
		m_lstRows[nRow].m_pInherit = NULL;

		EnableRow(nRow);
	}

	bool bHasBase = m_PropertySet.GetBase() != NULL;
	GetDlgItem(IDC_OPENPARENT)->ShowWindow(bHasBase ? SW_SHOW : SW_HIDE);
	GetDlgItem(IDC_DISCONNECT)->ShowWindow(bHasBase ? SW_SHOW : SW_HIDE);
}

BOOL CFxPropDlg::OnCommand(WPARAM wParam, LPARAM lParam)
{
	if (m_PropertySet.GetBase() && (HIWORD(wParam) == BN_CLICKED))
	{
		if ((LOWORD(wParam) >= PROP_FIRST_INHERIT_ID) && (LOWORD(wParam) < PROP_FIRST_INHERIT_ID + m_PropertySet.GetNumProps()))
		{
			uint32 nRow = LOWORD(wParam) - PROP_FIRST_INHERIT_ID;

			if (m_lstRows[nRow].m_pInherit)
			{
				if (m_lstRows[nRow].m_pInherit->GetCheck())
				{
					m_PropertySet.ResetProperty(nRow);
					LoadValue(nRow);
				}
				else
				{
					m_PropertySet.OverrideProperty(nRow);
				}

				EnableRow(nRow);
			}
		}
	}

	return CDialog::OnCommand(wParam, lParam);
}

void CFxPropDlg::DoDataExchange(CDataExchange* pDX)
{
	if (!pDX->m_bSaveAndValidate)
	{
		SetWindowText(m_PropertySet.GetDisplayName());

		CRect rcProps = GetPropsRect();
		CFont* pFont = GetDlgItem(IDC_PROPERTIESRECT)->GetFont();

		int nMiddle = rcProps.left + rcProps.Width() / 3;
		int nTop = rcProps.top;
		int nBottom = nTop + PROP_ROW_HEIGHT;
		uint32 nCtrlID = PROP_FIRST_CTRL_ID;

		for (uint32 nRow = 0; nRow < m_PropertySet.GetNumProps(); nRow++)
		{
			CEffectProperty* pProp = m_PropertySet.GetProperty(nRow);

			SRow Row;
			Row.m_pCtrls = NULL;
			Row.m_pInherit = NULL;

			if (!pProp)
			{
				m_lstRows.push_back(Row);
				nTop += PROP_ROW_HEIGHT;
				nBottom += PROP_ROW_HEIGHT;
				continue;
			}

			if (m_PropertySet.GetBase())
			{
				Row.m_pInherit = new CButton;

				if (Row.m_pInherit)
				{
					CRect rcInherit(rcProps.left, nTop, rcProps.right, nBottom - 5);
					rcInherit.right = rcInherit.left + PROP_INHERIT_WIDTH;
					Row.m_pInherit->Create("", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, rcInherit, this, PROP_FIRST_INHERIT_ID + nRow);
					m_ToolTip.AddTool(Row.m_pInherit, "Check box that indicates whether or not the property gets its value from this key or the parent prefab.");
				}
			}

			Row.m_pCtrls = new CEffectPropertyCtrls;

			if (Row.m_pCtrls)
			{
				CRect rcName, rcValue;
				rcName = CRect(rcProps.left + PROP_INHERIT_WIDTH, nTop, nMiddle, nBottom - 5);
				rcValue = CRect(nMiddle + 10, nTop, rcProps.right, nBottom - 5);
				uint32 nNumCtrls = 0;

				if (pProp->GetDesc()->m_bFunctionCurve)
					Row.m_pCtrls->CreateFunctionCurve(&m_PropertySet, nRow, rcName, rcValue, this, nCtrlID, pFont, &nNumCtrls, &m_ToolTip);
				else
					Row.m_pCtrls->Create(pProp->GetDesc(), rcName, rcValue, this, nCtrlID, pFont, &nNumCtrls, NULL, NULL, &m_ToolTip);

				nCtrlID += nNumCtrls;
			}

			m_lstRows.push_back(Row);

			EnableRow(nRow);
			ShowRow(nRow);
			nTop += PROP_ROW_HEIGHT;
			nBottom += PROP_ROW_HEIGHT;
		}

		m_bScroll = m_PropertySet.GetNumProps() >= GetNumVisibleRows();

		LoadValues();
		UpdateScrollBar();
		Invalidate();
	}
	else
	{
		SaveValues();
	}
}

BOOL CFxPropDlg::DestroyWindow()
{
	for (std::vector<SRow>::iterator it = m_lstRows.begin(); it != m_lstRows.end(); ++it)
	{
		delete it->m_pCtrls;
		delete it->m_pInherit;
	}
	m_lstRows.clear();

	return CDialog::DestroyWindow();
}

void CFxPropDlg::OnOpenParent()
{
	if (!m_PropertySet.GetBase())
		return;

	SaveValues();

	CFxPropDlg dlg(m_PropertySet.GetBase(), this);

	if (dlg.DoModal() == IDOK)
	{
		*m_PropertySet.GetBase() = dlg.GetPropertySet();
		LoadValues();
	}
}
