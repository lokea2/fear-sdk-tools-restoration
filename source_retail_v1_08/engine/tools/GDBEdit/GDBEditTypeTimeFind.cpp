// Find and replace of the value type Time
#include "stdafx.h"
#include "GDBEditTypeTime.h"
#include "GDBEditCategory.h"
#include "GDBEditTypeTimeFindDlg.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// The find wrapper name and member names are reconstructed.
class CGDBEditTypeTimeFind : public IGDBEditFind
{
public:
	CGDBEditTypeTimeFind();
	virtual ~CGDBEditTypeTimeFind();
	virtual CWnd* CreateView(CWnd* pParent);
	virtual void DestroyView();
	virtual CWnd* GetView() { return m_pDlg; }
	virtual const GUID& GetGUID() { return CGDBEditTypeTime::s_TypeID; }
	virtual bool Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser);
	virtual bool Replace(CGDBEditAttrib* pAttrib, int nValue);
	virtual const wchar_t* GetName() { return TYPENAME_TIME; }
	virtual bool ReadFindValue();
	virtual void EnableFindValue();
	virtual bool ReadReplaceValue();
	virtual void EnableReplaceValue();

private:
	CGDBEditTypeTimeFindDlg* m_pDlg;
	int32 m_nFind;
	int32 m_nReplace;
};

static TGDBEditFindRegister<CGDBEditTypeTimeFind> s_RegisterFind;

CGDBEditTypeTimeFind::CGDBEditTypeTimeFind()
{
	m_pDlg = NULL;
}

CGDBEditTypeTimeFind::~CGDBEditTypeTimeFind()
{
	DestroyView();
}

CWnd* CGDBEditTypeTimeFind::CreateView(CWnd* pParent)
{
	if (m_pDlg)
		DestroyView();
	m_pDlg = new CGDBEditTypeTimeFindDlg(pParent);
	m_pDlg->Create(CGDBEditTypeTimeFindDlg::IDD, pParent);
	return m_pDlg;
}

void CGDBEditTypeTimeFind::DestroyView()
{
	if (m_pDlg)
	{
		m_pDlg->DestroyWindow();
		delete m_pDlg;
		m_pDlg = NULL;
	}
}

bool CGDBEditTypeTimeFind::Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser)
{
	if (pFind->GetGUID() != GetGUID())
		return false;
	if (pAttrib->GetTypeID() != GetGUID())
		return false;
	if (!m_pDlg)
		return false;

	for (uint32 i = 0; i < pAttrib->GetValueArray().GetValueList().size(); ++i)
	{
		if (m_nFind == static_cast<CGDBEditTypeTime*>(pAttrib)->GetTime(i))
			pFn(pAttrib, i, pUser);
	}
	return true;
}

bool CGDBEditTypeTimeFind::Replace(CGDBEditAttrib* pAttrib, int nValue)
{
	if (!m_pDlg)
		return false;
	CGDBEditTypeTime* pTime = static_cast<CGDBEditTypeTime*>(pAttrib);
	if (!pTime->IsValidTime(m_nReplace))
	{
		CString sError;
		const wchar_t* szSchema = pTime->m_pParentRecord->m_pParent->GetSchema()->GetName();
		const wchar_t* szName = pTime->GetName();
		sError.Format(L"The time value '%d' is invalid for attribute '%s' of schema '%s'.  The value has not been replaced.",
			m_nReplace, szName, szSchema);
		m_pDlg->GetParent()->MessageBox(sError, L"Replace Failed", MB_ICONERROR);
		return false;
	}
	pTime->SetTime(nValue, m_nReplace);
	return true;
}

bool CGDBEditTypeTimeFind::ReadFindValue()
{
	if (m_pDlg)
	{
		m_pDlg->EnableControls(false);
		m_nFind = m_pDlg->GetFindValue();
	}
	return true;
}

void CGDBEditTypeTimeFind::EnableFindValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}

bool CGDBEditTypeTimeFind::ReadReplaceValue()
{
	if (m_pDlg)
	{
		m_pDlg->EnableControls(false);
		m_nReplace = m_pDlg->GetReplaceValue();
	}
	return true;
}

void CGDBEditTypeTimeFind::EnableReplaceValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}
