// Find and replace of the value type Integer
#include "stdafx.h"
#include "GDBEditTypeInteger.h"
#include "ValidationCore.h"
#include <limits.h>
#include "GDBEditTypeIntegerFindDlg.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// The find wrapper name and member names are reconstructed.
class CGDBEditTypeIntegerFind : public IGDBEditFind
{
public:
	CGDBEditTypeIntegerFind();
	virtual ~CGDBEditTypeIntegerFind();
	virtual CWnd* CreateView(CWnd* pParent);
	virtual void DestroyView();
	virtual CWnd* GetView() { return m_pDlg; }
	virtual const GUID& GetGUID() { return CGDBEditTypeInteger::s_TypeID; }
	virtual bool Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser);
	virtual bool Replace(CGDBEditAttrib* pAttrib, int nValue);
	virtual const wchar_t* GetName() { return TYPENAME_INTEGER; }
	virtual bool ReadFindValue();
	virtual void EnableFindValue();
	virtual bool ReadReplaceValue();
	virtual void EnableReplaceValue();

private:
	CGDBEditTypeIntegerFindDlg* m_pDlg;
	int32 m_nFind;
	int32 m_nReplace;
};

static TGDBEditFindRegister<CGDBEditTypeIntegerFind> s_RegisterFind;

CGDBEditTypeIntegerFind::CGDBEditTypeIntegerFind()
{
	m_pDlg = NULL;
}

CGDBEditTypeIntegerFind::~CGDBEditTypeIntegerFind()
{
	DestroyView();
}

CWnd* CGDBEditTypeIntegerFind::CreateView(CWnd* pParent)
{
	if (m_pDlg)
		DestroyView();
	m_pDlg = new CGDBEditTypeIntegerFindDlg(pParent);
	m_pDlg->Create(CGDBEditTypeIntegerFindDlg::IDD, pParent);
	return m_pDlg;
}

void CGDBEditTypeIntegerFind::DestroyView()
{
	if (m_pDlg)
	{
		m_pDlg->DestroyWindow();
		delete m_pDlg;
		m_pDlg = NULL;
	}
}

bool CGDBEditTypeIntegerFind::Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser)
{
	if (pFind->GetGUID() != GetGUID())
		return false;
	if (pAttrib->GetTypeID() != GetGUID())
		return false;
	if (!m_pDlg)
		return false;

	for (uint32 i = 0; i < pAttrib->GetValueArray().GetValueList().size(); ++i)
	{
		if (m_nFind == static_cast<CGDBEditTypeInteger*>(pAttrib)->GetInt(i))
			pFn(pAttrib, i, pUser);
	}
	return true;
}

bool CGDBEditTypeIntegerFind::Replace(CGDBEditAttrib* pAttrib, int nValue)
{
	static_cast<CGDBEditTypeInteger*>(pAttrib)->SetInt(nValue, m_nReplace);
	return true;
}

bool CGDBEditTypeIntegerFind::ReadFindValue()
{
	if (m_pDlg)
	{
		m_pDlg->EnableControls(false);
		m_nFind = m_pDlg->GetFindValue();
	}
	return true;
}

void CGDBEditTypeIntegerFind::EnableFindValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}

bool CGDBEditTypeIntegerFind::ReadReplaceValue()
{
	if (m_pDlg)
	{
		m_pDlg->EnableControls(false);
		m_nReplace = m_pDlg->GetReplaceValue();
	}
	return true;
}

void CGDBEditTypeIntegerFind::EnableReplaceValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}
