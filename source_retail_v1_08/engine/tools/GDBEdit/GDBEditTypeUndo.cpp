// The undo step of a changed value. (Our names.)
#include "stdafx.h"
#include "GDBEditTypeUndo.h"
#include "GDBEditType.h"

CGDBEditUndoValue::CGDBEditUndoValue(CGDBEditType* pType, const wchar_t* szValue, uint32 nValue)
{
	if (!szValue)
		m_bAdded = true;
	else
	{
		m_bAdded = false;
		m_sValue = szValue;
	}
	m_pType = pType;
	m_nValue = nValue;
	m_pType->AddRef();
}

CGDBEditUndoValue::~CGDBEditUndoValue()
{
	if (m_pType)
		m_pType->Release();
}

bool CGDBEditUndoValue::Redo()
{
	if (m_bAdded)
		m_pType->AddValue(m_sValue.c_str());
	else
	{
		std::wstring sValue(m_pType->GetValue(m_nValue));
		m_pType->SetValue(m_nValue, m_sValue.c_str());
		m_sValue = sValue;
	}
	m_pType->NotifyViews(NULL, 4, NULL);
	return true;
}

bool CGDBEditUndoValue::Restore(bool bKeepValue)
{
	if (m_pType->GetValueArray().GetValueList().size() <= m_nValue)
		return false;
	std::wstring sValue;
	if (bKeepValue)
		sValue = m_pType->GetValue(m_nValue);
	if (!m_bAdded)
		m_pType->SetValue(m_nValue, m_sValue.c_str());
	else
		m_pType->DeleteValue(m_nValue);
	if (bKeepValue)
		m_sValue = sValue;
	m_pType->NotifyViews(NULL, 4, NULL);
	return true;
}
