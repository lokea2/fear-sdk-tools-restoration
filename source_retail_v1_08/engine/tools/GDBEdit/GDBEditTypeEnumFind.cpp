// Find and replace of the value type Enum
#include "stdafx.h"
#include "GDBEdit.h"
#include "GDBEditTypeEnum.h"
#include "GDBEditCategory.h"
#include "UnicodeFileParse.h"
#include "GDBEditTypeEnumFindDlg.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "GDBEditMgr.h"
#include "ValidationCore.h"
#include "resourceextensions.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// The find wrapper name and member names are reconstructed.
class CGDBEditTypeEnumFind : public IGDBEditFind
{
public:
	CGDBEditTypeEnumFind();
	virtual ~CGDBEditTypeEnumFind();
	virtual CWnd* CreateView(CWnd* pParent);
	virtual void DestroyView();
	virtual CWnd* GetView() { return m_pDlg; }
	virtual const GUID& GetGUID() { return CGDBEditTypeEnum::s_TypeID; }
	virtual bool Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser);
	virtual bool Replace(CGDBEditAttrib* pAttrib, int nValue);
	virtual const wchar_t* GetName() { return TYPENAME_ENUM; }
	virtual bool ReadFindValue();
	virtual void EnableFindValue();
	virtual bool ReadReplaceValue();
	virtual void EnableReplaceValue();

private:
	CGDBEditTypeEnumFindDlg* m_pDlg;
	std::wstring m_sFind;
	std::wstring m_sReplace;
};

static TGDBEditFindRegister<CGDBEditTypeEnumFind> s_RegisterFind;

CGDBEditTypeEnumFind::CGDBEditTypeEnumFind()
{
	m_pDlg = NULL;
}

CGDBEditTypeEnumFind::~CGDBEditTypeEnumFind()
{
	DestroyView();
}

CWnd* CGDBEditTypeEnumFind::CreateView(CWnd* pParent)
{
	if (m_pDlg)
		DestroyView();
	m_pDlg = new CGDBEditTypeEnumFindDlg(pParent);
	m_pDlg->Create(CGDBEditTypeEnumFindDlg::IDD, pParent);
	return m_pDlg;
}

void CGDBEditTypeEnumFind::DestroyView()
{
	if (m_pDlg)
	{
		m_pDlg->DestroyWindow();
		delete m_pDlg;
		m_pDlg = NULL;
	}
}

bool CGDBEditTypeEnumFind::Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser)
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

bool CGDBEditTypeEnumFind::Replace(CGDBEditAttrib* pAttrib, int nValue)
{
	if (!m_pDlg)
		return false;
	if (!pAttrib->ValidateValue(m_sReplace.c_str()))
	{
		CString sError;
		const wchar_t* szSchema = pAttrib->m_pParentRecord->m_pParent->GetSchema()->GetName();
		const wchar_t* szName = pAttrib->GetName();
		const wchar_t* szValue = m_sReplace.c_str();
		sError.Format(L"The enum value '%s' is invalid for attribute '%s' of schema '%s'.  The value has not been replaced.",
			szValue, szName, szSchema);
		m_pDlg->GetParent()->MessageBox(sError, L"Replace Failed", MB_ICONERROR);
		return false;
	}
	static_cast<CGDBEditTypeEnum*>(pAttrib)->SetEnum(nValue, m_sReplace.c_str());
	return true;
}

bool CGDBEditTypeEnumFind::ReadFindValue()
{
	if (m_pDlg)
	{
		m_pDlg->GetFindValue(m_sFind);
		if (m_sFind.empty())
		{
			m_pDlg->GetParent()->MessageBox(L"The find value is empty.  Please enter a correct value.", L"Invalid Find Data", MB_ICONWARNING);
			m_pDlg->FocusFind();
			return false;
		}
		m_pDlg->EnableControls(false);
	}
	return true;
}

void CGDBEditTypeEnumFind::EnableFindValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}

bool CGDBEditTypeEnumFind::ReadReplaceValue()
{
	if (m_pDlg)
	{
		m_pDlg->EnableControls(false);
		m_pDlg->GetReplaceValue(m_sReplace);
	}
	return true;
}

void CGDBEditTypeEnumFind::EnableReplaceValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}
