// Find and replace of the value type Range
#include "stdafx.h"
#include "GDBEditTypeRange.h"
#include "ValidationCore.h"
#include <float.h>
#include "GDBEditTypeRangeFindDlg.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// The find wrapper name and member names are reconstructed.
class CGDBEditTypeRangeFind : public IGDBEditFind
{
public:
	CGDBEditTypeRangeFind();
	virtual ~CGDBEditTypeRangeFind();
	virtual CWnd* CreateView(CWnd* pParent);
	virtual void DestroyView();
	virtual CWnd* GetView() { return m_pDlg; }
	virtual const GUID& GetGUID() { return CGDBEditTypeRange::s_TypeID; }
	virtual bool Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser);
	virtual bool Replace(CGDBEditAttrib* pAttrib, int nValue);
	virtual const wchar_t* GetName() { return TYPENAME_RANGE; }
	virtual bool ReadFindValue();
	virtual void EnableFindValue();
	virtual bool ReadReplaceValue();
	virtual void EnableReplaceValue();

private:
	CGDBEditTypeRangeFindDlg* m_pDlg;
	LTVector2 m_vFind;
	LTVector2 m_vReplace;
	bool m_bFindLow;
	bool m_bFindHigh;
};

static TGDBEditFindRegister<CGDBEditTypeRangeFind> s_RegisterFind;

CGDBEditTypeRangeFind::CGDBEditTypeRangeFind()
{
	m_pDlg = NULL;
}

CGDBEditTypeRangeFind::~CGDBEditTypeRangeFind()
{
	DestroyView();
}

CWnd* CGDBEditTypeRangeFind::CreateView(CWnd* pParent)
{
	if (m_pDlg)
		DestroyView();
	m_pDlg = new CGDBEditTypeRangeFindDlg(pParent);
	m_pDlg->Create(CGDBEditTypeRangeFindDlg::IDD, pParent);
	return m_pDlg;
}

void CGDBEditTypeRangeFind::DestroyView()
{
	if (m_pDlg)
	{
		m_pDlg->DestroyWindow();
		delete m_pDlg;
		m_pDlg = NULL;
	}
}

bool CGDBEditTypeRangeFind::Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser)
{
	if (pFind->GetGUID() != GetGUID())
		return false;
	if (!m_pDlg)
		return false;

	for (uint32 i = 0; i < pAttrib->GetValueArray().GetValueList().size(); ++i)
	{
		LTVector2 vRange = static_cast<CGDBEditTypeRange*>(pAttrib)->GetRange(i);
		if ((!m_bFindLow && m_vFind.y == vRange.y) ||
			(!m_bFindHigh && m_vFind.x == vRange.x) ||
			(m_vFind.x == vRange.x && m_vFind.y == vRange.y))
			pFn(pAttrib, i, pUser);
	}
	return true;
}

bool CGDBEditTypeRangeFind::Replace(CGDBEditAttrib* pAttrib, int nValue)
{
	static_cast<CGDBEditTypeRange*>(pAttrib)->SetRange(nValue, m_vReplace);
	return true;
}

bool CGDBEditTypeRangeFind::ReadFindValue()
{
	if (m_pDlg)
	{
		m_vFind = m_pDlg->GetFindValue();
		m_bFindLow = m_pDlg->HasFindLow();
		m_bFindHigh = m_pDlg->HasFindHigh();
		if (!m_bFindLow && !m_bFindHigh)
		{
			m_pDlg->GetParent()->MessageBox(L"At least one find value must be specified.", L"Invalid Find Data", MB_ICONWARNING);
			m_pDlg->FocusFindLow();
			return false;
		}
		m_pDlg->EnableControls(false);
	}
	return true;
}

void CGDBEditTypeRangeFind::EnableFindValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}

bool CGDBEditTypeRangeFind::ReadReplaceValue()
{
	if (m_pDlg)
	{
		m_pDlg->EnableControls(false);
		m_vReplace = m_pDlg->GetReplaceValue();
	}
	return true;
}

void CGDBEditTypeRangeFind::EnableReplaceValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}
