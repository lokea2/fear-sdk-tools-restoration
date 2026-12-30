// Find and replace of the value type Effect
#include "stdafx.h"
#include "GDBEdit.h"
#include "GDBEditTypeEffect.h"
#include "GDBEditTypeEffectFindDlg.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "ValidationCore.h"
#include "BaseFrame.h"
#include "AssetLibrarySource.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

#define EFFECT_NONE	L"<none>"

// Finds and replaces effects. (Our names.)
class CGDBEditTypeEffectFind : public IGDBEditFind
{
public:
	CGDBEditTypeEffectFind();
	virtual ~CGDBEditTypeEffectFind();
	virtual CWnd* CreateView(CWnd* pParent);
	virtual void DestroyView();
	virtual CWnd* GetView() { return m_pDlg; }
	virtual const GUID& GetGUID() { return CGDBEditTypeEffect::s_TypeID; }
	virtual bool Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser);
	virtual bool Replace(CGDBEditAttrib* pAttrib, int nValue);
	virtual const wchar_t* GetName() { return TYPENAME_EFFECT; }
	virtual bool ReadFindValue();
	virtual void EnableFindValue();
	virtual bool ReadReplaceValue();
	virtual void EnableReplaceValue();

private:
	CGDBEditTypeEffectFindDlg*		m_pDlg;
	std::wstring					m_sFind;
	std::wstring					m_sReplace;
};

static TGDBEditFindRegister<CGDBEditTypeEffectFind> s_RegisterFind;

CGDBEditTypeEffectFind::CGDBEditTypeEffectFind()
{
	m_pDlg = NULL;
}

CGDBEditTypeEffectFind::~CGDBEditTypeEffectFind()
{
	DestroyView();
}

CWnd* CGDBEditTypeEffectFind::CreateView(CWnd* pParent)
{
	if (m_pDlg)
		DestroyView();
	m_pDlg = new CGDBEditTypeEffectFindDlg(pParent);
	m_pDlg->Create(CGDBEditTypeEffectFindDlg::IDD, pParent);
	return m_pDlg;
}

void CGDBEditTypeEffectFind::DestroyView()
{
	if (m_pDlg)
	{
		m_pDlg->DestroyWindow();
		delete m_pDlg;
		m_pDlg = NULL;
	}
}

bool CGDBEditTypeEffectFind::Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser)
{
	if (pFind->GetGUID() != GetGUID())
		return false;
	if (pAttrib->GetTypeID() != GetGUID())
		return false;
	if (!m_pDlg)
		return false;

	for (uint32 i = 0; i < pAttrib->GetValueArray().GetValueList().size(); ++i)
	{
		const wchar_t* szFind = m_sFind.c_str();
		if (LTStrIEquals(pAttrib->GetValue(i), szFind))
			pFn(pAttrib, i, pUser);
	}
	return true;
}

bool CGDBEditTypeEffectFind::Replace(CGDBEditAttrib* pAttrib, int nValue)
{
	pAttrib->SetValue(nValue, m_sReplace.c_str());
	return true;
}

bool CGDBEditTypeEffectFind::ReadFindValue()
{
	if (m_pDlg)
	{
		m_pDlg->EnableControls(false);
		m_pDlg->GetFindValue(m_sFind);
	}
	return true;
}

void CGDBEditTypeEffectFind::EnableFindValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}

bool CGDBEditTypeEffectFind::ReadReplaceValue()
{
	if (m_pDlg)
	{
		m_pDlg->EnableControls(false);
		m_pDlg->GetReplaceValue(m_sReplace);
	}
	return true;
}

void CGDBEditTypeEffectFind::EnableReplaceValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}
