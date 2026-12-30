//------------------------------------------------------------------
//
//   FILE	  : NotifyCtrls.cpp
//
//   PURPOSE  : Edit and combo boxes that tell their owner about a new value
//
//------------------------------------------------------------------

// Includes....

#include "stdafx.h"
#include "NotifyCtrls.h"

/////////////////////////////////////////////////////////////////////////////
// CNotifyComboBox

BEGIN_MESSAGE_MAP(CNotifyComboBox, CComboBox)
	ON_CONTROL_REFLECT(CBN_SELCHANGE, OnSelChange)
END_MESSAGE_MAP()

CNotifyComboBox::CNotifyComboBox()
{
}

CNotifyComboBox::~CNotifyComboBox()
{
}

void CNotifyComboBox::OnSelChange()
{
	m_Callback.Call();
}

/////////////////////////////////////////////////////////////////////////////
// CNotifyEdit

BEGIN_MESSAGE_MAP(CNotifyEdit, CEdit)
	ON_CONTROL_REFLECT(EN_CHANGE, OnChange)
END_MESSAGE_MAP()

CNotifyEdit::CNotifyEdit()
{
}

CNotifyEdit::~CNotifyEdit()
{
}

void CNotifyEdit::OnChange()
{
	m_Callback.Call();
}
