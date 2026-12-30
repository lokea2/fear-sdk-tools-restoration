#include "stdafx.h"
#include "dialogsizectrl.h"
#include "ltassert.h"

DialogSizeCtrl::DialogSizeCtrl()
{
	m_pParent = NULL;
}

DialogSizeCtrl::~DialogSizeCtrl()
{
}

bool DialogSizeCtrl::Initialize(CWnd* pParent)
{
#line 36
	ASSERT(pParent);
	m_pParent = pParent;
	pParent->GetClientRect(&m_rcOriginal);
	return true;
}

bool DialogSizeCtrl::AddControl(UINT nID, signed char nLeft, signed char nTop, signed char nRight, signed char nBottom)
{
	if (!m_pParent)
		return false;

	CWnd* pControl = m_pParent->GetDlgItem(nID);
	if (!pControl)
		return false;

	unsigned int nIndex = m_Controls.size();
	SControl Control;
	m_Controls.push_back(Control);
	m_Controls[nIndex].m_nID = nID;
	m_Controls[nIndex].m_nLeft = nLeft;
	m_Controls[nIndex].m_nTop = nTop;
	m_Controls[nIndex].m_nRight = nRight;
	m_Controls[nIndex].m_nBottom = nBottom;
	pControl->GetWindowRect(&m_Controls[nIndex].m_rcOriginal);
	m_pParent->ScreenToClient(&m_Controls[nIndex].m_rcOriginal);
	return true;
}

void DialogSizeCtrl::Resize()
{
	if (!m_pParent)
		return;

	CRect rc;
	m_pParent->GetClientRect(&rc);

	CRect rcNew;
	for (unsigned int i = 0; i < m_Controls.size(); ++i)
	{
		CWnd* pControl = m_pParent->GetDlgItem(m_Controls[i].m_nID);
		if (!pControl)
			continue;

		switch (m_Controls[i].m_nLeft)
		{
			case eAnchor_Near: rcNew.left = m_Controls[i].m_rcOriginal.left - m_rcOriginal.left; break;
			case eAnchor_Far: rcNew.left = rc.right + m_Controls[i].m_rcOriginal.left - m_rcOriginal.right; break;
			case eAnchor_Center: rcNew.left = m_Controls[i].m_rcOriginal.left + (rc.right - m_rcOriginal.right + m_rcOriginal.left - rc.left) / 2; break;
		}
		switch (m_Controls[i].m_nTop)
		{
			case eAnchor_Near: rcNew.top = m_Controls[i].m_rcOriginal.top - m_rcOriginal.top; break;
			case eAnchor_Far: rcNew.top = rc.bottom + m_Controls[i].m_rcOriginal.top - m_rcOriginal.bottom; break;
			case eAnchor_Center: rcNew.top = m_Controls[i].m_rcOriginal.top + (rc.bottom - m_rcOriginal.bottom + m_rcOriginal.top - rc.top) / 2; break;
		}
		switch (m_Controls[i].m_nRight)
		{
			case eAnchor_Near: rcNew.right = rc.right + m_Controls[i].m_rcOriginal.right - m_rcOriginal.right; break;
			case eAnchor_Far: rcNew.right = m_Controls[i].m_rcOriginal.right - m_rcOriginal.left; break;
			case eAnchor_Center: rcNew.right = m_Controls[i].m_rcOriginal.right + (rc.right - m_rcOriginal.right + m_rcOriginal.left - rc.left) / 2; break;
		}
		switch (m_Controls[i].m_nBottom)
		{
			case eAnchor_Near: rcNew.bottom = rc.bottom + m_Controls[i].m_rcOriginal.bottom - m_rcOriginal.bottom; break;
			case eAnchor_Far: rcNew.bottom = m_Controls[i].m_rcOriginal.bottom - m_rcOriginal.top; break;
			case eAnchor_Center: rcNew.bottom = m_Controls[i].m_rcOriginal.bottom + (rc.bottom - m_rcOriginal.bottom + m_rcOriginal.top - rc.top) / 2; break;
		}
		pControl->MoveWindow(rcNew.left, rcNew.top, rcNew.Width(), rcNew.Height());
	}
}
