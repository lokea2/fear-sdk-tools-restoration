// Find and replace of the value type RecordLink
#include "stdafx.h"
#include "GDBEditTypeRecordLink.h"
#include "GDBEditTypeRecordLinkFindDlg.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEdit.h"
#include "GDBEditCategory.h"
#include "BaseFrame.h"
#include "ValidationCore.h"
#include "AssetLibrarySource.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"


class CGDBEditTypeRecordLinkFind : public IGDBEditFind
{
public:
	CGDBEditTypeRecordLinkFind();
	virtual ~CGDBEditTypeRecordLinkFind();
	virtual CWnd* CreateView(CWnd* pParent);
	virtual void DestroyView();
	virtual CWnd* GetView() { return m_pDlg; }
	virtual const GUID& GetGUID() { return CGDBEditTypeRecordLink::s_TypeID; }
	virtual const wchar_t* GetName() { return L"RecordLink"; }
	virtual bool Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser);
	virtual bool Replace(CGDBEditAttrib* pAttrib, int nValue);
	virtual bool ReadFindValue();
	virtual void EnableFindValue();
	virtual bool ReadReplaceValue();
	virtual void EnableReplaceValue();
private:
	CGDBEditTypeRecordLinkFindDlg* m_pDlg;
	std::wstring m_sFind;
	std::wstring m_sReplace;
};

static TGDBEditFindRegister<CGDBEditTypeRecordLinkFind> s_RegisterFind;

CGDBEditTypeRecordLinkFind::CGDBEditTypeRecordLinkFind()
{
	m_pDlg = NULL;
}

CGDBEditTypeRecordLinkFind::~CGDBEditTypeRecordLinkFind()
{
	DestroyView();
}

CWnd* CGDBEditTypeRecordLinkFind::CreateView(CWnd* pParent)
{
	if (m_pDlg)
		DestroyView();
	m_pDlg = new CGDBEditTypeRecordLinkFindDlg(pParent);
	m_pDlg->Create(CGDBEditTypeRecordLinkFindDlg::IDD, pParent);
	return m_pDlg;
}

void CGDBEditTypeRecordLinkFind::DestroyView()
{
	if (m_pDlg)
	{
		m_pDlg->DestroyWindow();
		delete m_pDlg;
		m_pDlg = NULL;
	}
}

bool CGDBEditTypeRecordLinkFind::Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser)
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

bool CGDBEditTypeRecordLinkFind::Replace(CGDBEditAttrib* pAttrib, int nValue)
{
	pAttrib->SetValue(nValue, m_sReplace.c_str());
	return false;
}

bool CGDBEditTypeRecordLinkFind::ReadFindValue()
{
	if (m_pDlg)
	{
		m_pDlg->EnableValue(false);
		m_pDlg->GetFindText(m_sFind);
	}
	return true;
}

bool CGDBEditTypeRecordLinkFind::ReadReplaceValue()
{
	if (m_pDlg)
	{
		m_pDlg->EnableValue(false);
		m_pDlg->GetReplaceText(m_sReplace);
	}
	return true;
}

void CGDBEditTypeRecordLinkFind::EnableFindValue()
{
	if (m_pDlg)
		m_pDlg->EnableValue(true);
}

void CGDBEditTypeRecordLinkFind::EnableReplaceValue()
{
	if (m_pDlg)
		m_pDlg->EnableValue(true);
}
