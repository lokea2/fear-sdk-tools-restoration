// Find and replace of the value type Flags
#include "stdafx.h"
#include "GDBEditTypeFlags.h"
#include "GDBEditTypeFlagsFindDlg.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "GDBEditCategory.h"
#include "GDBEditRecord.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// Finds and replaces flags of one attribute of a schema. (Our names.)
class CGDBEditTypeFlagsFind : public IGDBEditFind
{
public:
	CGDBEditTypeFlagsFind();
	virtual ~CGDBEditTypeFlagsFind();
	virtual CWnd* CreateView(CWnd* pParent);
	virtual void DestroyView();
	virtual CWnd* GetView() { return m_pDlg; }
	virtual const GUID& GetGUID() { return CGDBEditTypeFlags::s_TypeID; }
	virtual bool Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser);
	virtual bool Replace(CGDBEditAttrib* pAttrib, int nValue);
	virtual const wchar_t* GetName() { return TYPENAME_FLAGS; }
	virtual bool ReadFindValue();
	virtual void EnableFindValue();
	virtual bool ReadReplaceValue();
	virtual void EnableReplaceValue();

private:
	CGDBEditTypeFlagsFindDlg*		m_pDlg;
	uint32							m_nFind;
	bool							m_bAnyValue;
	CGDBEditSchemaAttribDataFlags*	m_pAttribData;
	uint32							m_nReplace;
};

static TGDBEditFindRegister<CGDBEditTypeFlagsFind> s_RegisterFind;

CGDBEditTypeFlagsFind::CGDBEditTypeFlagsFind()
{
	m_pDlg = NULL;
}

CGDBEditTypeFlagsFind::~CGDBEditTypeFlagsFind()
{
	DestroyView();
}

CWnd* CGDBEditTypeFlagsFind::CreateView(CWnd* pParent)
{
	if (m_pDlg)
		DestroyView();
	m_pDlg = new CGDBEditTypeFlagsFindDlg(pParent);
	m_pDlg->Create(CGDBEditTypeFlagsFindDlg::IDD, pParent);
	return m_pDlg;
}

void CGDBEditTypeFlagsFind::DestroyView()
{
	if (m_pDlg)
	{
		m_pDlg->DestroyWindow();
		delete m_pDlg;
		m_pDlg = NULL;
	}
}

bool CGDBEditTypeFlagsFind::Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser)
{
	if (pFind->GetGUID() != GetGUID())
		return false;
	if (pAttrib->GetTypeID() != GetGUID())
		return false;
	if (!m_pDlg)
		return false;

	for (uint32 i = 0; i < pAttrib->GetValueArray().GetValueList().size(); ++i)
	{
		if (pAttrib->m_pParentRecord && pAttrib->m_pParentRecord->m_pParent && pAttrib->m_pParentRecord->m_pParent->GetSchema())
		{
			if (pAttrib->m_pParentRecord->m_pParent->GetSchema() == m_pAttribData->m_pSchema && LTStrIEquals(pAttrib->GetName(), m_pAttribData->GetName()))
			{
				if (m_bAnyValue == true)
					pFn(pAttrib, i, pUser);
				if (m_nFind == static_cast<CGDBEditTypeFlags*>(pAttrib)->GetFlags(i))
					pFn(pAttrib, i, pUser);
			}
		}
	}
	return true;
}

bool CGDBEditTypeFlagsFind::Replace(CGDBEditAttrib* pAttrib, int nValue)
{
	static_cast<CGDBEditTypeFlags*>(pAttrib)->SetFlags(nValue, m_nReplace);
	return true;
}

bool CGDBEditTypeFlagsFind::ReadFindValue()
{
	if (!m_pDlg)
		return true;
	m_pDlg->EnableControls(false);
	m_nFind = m_pDlg->GetFindValue();
	m_bAnyValue = m_pDlg->IsAnyValue();
	m_pAttribData = m_pDlg->GetAttribData();
	if (m_pAttribData)
		return true;
	return false;
}

void CGDBEditTypeFlagsFind::EnableFindValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}

bool CGDBEditTypeFlagsFind::ReadReplaceValue()
{
	if (m_pDlg)
	{
		m_pDlg->EnableControls(false);
		m_nReplace = m_pDlg->GetReplaceValue();
	}
	return true;
}

void CGDBEditTypeFlagsFind::EnableReplaceValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}
