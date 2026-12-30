#include "stdafx.h"
#include "ClearButton.h"

CClearButton::CClearButton(CWnd* pBuddy, const char* pszText)
{
	m_pBuddy = pBuddy;
	m_sText = pszText;
}

CClearButton::~CClearButton()
{
}

BEGIN_MESSAGE_MAP(CClearButton, CButton)
	ON_CONTROL_REFLECT(BN_CLICKED, OnClicked)
END_MESSAGE_MAP()

void CClearButton::OnClicked()
{
	if (m_pBuddy)
	{
		m_pBuddy->SetWindowText(m_sText);
		m_Callback.Call();
	}
}
