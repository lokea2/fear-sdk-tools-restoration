// Find and replace of the value type Float
#include "stdafx.h"
#include "GDBEditTypeFloat.h"
#include "ValidationCore.h"
#include <float.h>
#include "GDBEditTypeFloatFindDlg.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// The find wrapper name and member names are reconstructed.
class CGDBEditTypeFloatFind : public IGDBEditFind
{
public:
	CGDBEditTypeFloatFind();
	virtual ~CGDBEditTypeFloatFind();
	virtual CWnd* CreateView(CWnd* pParent);
	virtual void DestroyView();
	virtual CWnd* GetView() { return m_pDlg; }
	virtual const GUID& GetGUID() { return CGDBEditTypeFloat::s_TypeID; }
	virtual bool Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser);
	virtual bool Replace(CGDBEditAttrib* pAttrib, int nValue);
	virtual const wchar_t* GetName() { return TYPENAME_FLOAT; }
	virtual bool ReadFindValue();
	virtual void EnableFindValue();
	virtual bool ReadReplaceValue();
	virtual void EnableReplaceValue();

private:
	CGDBEditTypeFloatFindDlg* m_pDlg;
	float m_fFind;
	float m_fReplace;
};

static TGDBEditFindRegister<CGDBEditTypeFloatFind> s_RegisterFind;

CGDBEditTypeFloatFind::CGDBEditTypeFloatFind()
{
	m_pDlg = NULL;
}

CGDBEditTypeFloatFind::~CGDBEditTypeFloatFind()
{
	DestroyView();
}

CWnd* CGDBEditTypeFloatFind::CreateView(CWnd* pParent)
{
	if (m_pDlg)
		DestroyView();
	m_pDlg = new CGDBEditTypeFloatFindDlg(pParent);
	m_pDlg->Create(CGDBEditTypeFloatFindDlg::IDD, pParent);
	return m_pDlg;
}

void CGDBEditTypeFloatFind::DestroyView()
{
	if (m_pDlg)
	{
		m_pDlg->DestroyWindow();
		delete m_pDlg;
		m_pDlg = NULL;
	}
}

bool CGDBEditTypeFloatFind::Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser)
{
	if (pFind->GetGUID() != GetGUID())
		return false;
	if (pAttrib->GetTypeID() != GetGUID())
		return false;
	if (!m_pDlg)
		return false;

	for (uint32 i = 0; i < pAttrib->GetValueArray().GetValueList().size(); ++i)
	{
		if (m_fFind == static_cast<CGDBEditTypeFloat*>(pAttrib)->GetFloat(i))
			pFn(pAttrib, i, pUser);
	}
	return true;
}

bool CGDBEditTypeFloatFind::Replace(CGDBEditAttrib* pAttrib, int nValue)
{
	static_cast<CGDBEditTypeFloat*>(pAttrib)->SetFloat(nValue, m_fReplace);
	return true;
}

bool CGDBEditTypeFloatFind::ReadFindValue()
{
	if (m_pDlg)
	{
		m_pDlg->EnableControls(false);
		m_fFind = m_pDlg->GetFindValue();
	}
	return true;
}

void CGDBEditTypeFloatFind::EnableFindValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}

bool CGDBEditTypeFloatFind::ReadReplaceValue()
{
	if (m_pDlg)
	{
		m_pDlg->EnableControls(false);
		m_fReplace = m_pDlg->GetReplaceValue();
	}
	return true;
}

void CGDBEditTypeFloatFind::EnableReplaceValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}
