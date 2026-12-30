// Find and replace of the value type Boolean
#include "stdafx.h"
#include "GDBEditTypeBoolean.h"
#include "GDBEditTypeBooleanFindDlg.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

bool IGDBEditFind::FindAll(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser)
{
	if (pFind->GetGUID() != GetGUID())
		return false;
	if (pAttrib->GetTypeID() != GetGUID())
		return false;

	for (uint32 i = 0; i < pAttrib->GetValueArray().GetValueList().size(); ++i)
		pFn(pAttrib, i, pUser);
	return true;
}

// The find wrapper name and member names are reconstructed.
class CGDBEditTypeBooleanFind : public IGDBEditFind
{
public:
	CGDBEditTypeBooleanFind();
	virtual ~CGDBEditTypeBooleanFind();
	virtual CWnd* CreateView(CWnd* pParent);
	virtual void DestroyView();
	virtual CWnd* GetView() { return m_pDlg; }
	virtual const GUID& GetGUID() { return CGDBEditTypeBoolean::s_TypeID; }
	virtual bool Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser);
	virtual bool Replace(CGDBEditAttrib* pAttrib, int nValue);
	virtual const wchar_t* GetName() { return TYPENAME_BOOLEAN; }
	virtual bool ReadFindValue();
	virtual void EnableFindValue();
	virtual bool ReadReplaceValue();
	virtual void EnableReplaceValue();

private:
	CGDBEditTypeBooleanFindDlg* m_pDlg;
	bool m_bFind;
	bool m_bReplace;
};

static TGDBEditFindRegister<CGDBEditTypeBooleanFind> s_RegisterFind;

CGDBEditTypeBooleanFind::CGDBEditTypeBooleanFind()
{
	m_pDlg = NULL;
}

CGDBEditTypeBooleanFind::~CGDBEditTypeBooleanFind()
{
	DestroyView();
}

CWnd* CGDBEditTypeBooleanFind::CreateView(CWnd* pParent)
{
	if (m_pDlg)
		DestroyView();
	m_pDlg = new CGDBEditTypeBooleanFindDlg(pParent);
	m_pDlg->Create(CGDBEditTypeBooleanFindDlg::IDD, pParent);
	return m_pDlg;
}

void CGDBEditTypeBooleanFind::DestroyView()
{
	if (m_pDlg)
	{
		m_pDlg->DestroyWindow();
		delete m_pDlg;
		m_pDlg = NULL;
	}
}

bool CGDBEditTypeBooleanFind::Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser)
{
	if (pFind->GetGUID() != GetGUID())
		return false;
	if (pAttrib->GetTypeID() != GetGUID())
		return false;
	if (!m_pDlg)
		return false;

	for (uint32 i = 0; i < pAttrib->GetValueArray().GetValueList().size(); ++i)
	{
		if (m_bFind == static_cast<CGDBEditTypeBoolean*>(pAttrib)->GetBool(i))
			pFn(pAttrib, i, pUser);
	}
	return true;
}

bool CGDBEditTypeBooleanFind::Replace(CGDBEditAttrib* pAttrib, int nValue)
{
	bool bValue = m_bReplace;
	if ((int)pAttrib->m_Values.GetNumValues() > nValue)
		static_cast<CGDBEditTypeBoolean*>(pAttrib)->CGDBEditType::SetValue(nValue, bValue ? L"True" : L"False");
	return true;
}

bool CGDBEditTypeBooleanFind::ReadFindValue()
{
	if (m_pDlg)
	{
		m_pDlg->EnableControls(false);
		m_bFind = m_pDlg->GetFindValue();
	}
	return true;
}

void CGDBEditTypeBooleanFind::EnableFindValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}

bool CGDBEditTypeBooleanFind::ReadReplaceValue()
{
	if (m_pDlg)
	{
		m_pDlg->EnableControls(false);
		m_bReplace = m_pDlg->GetReplaceValue();
	}
	return true;
}

void CGDBEditTypeBooleanFind::EnableReplaceValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}
