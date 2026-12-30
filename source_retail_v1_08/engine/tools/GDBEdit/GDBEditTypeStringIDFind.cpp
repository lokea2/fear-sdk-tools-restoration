// Find and replace of the value type StringID
#include "stdafx.h"
#include "GDBEditTypeStringID.h"
#include "StringEditRuntime.h"
#include "GDBEditTypeStringIDFindDlg.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEdit.h"
#include "BaseFrame.h"
#include "ValidationCore.h"
#include "AssetLibrarySource.h"
#include "streamsim_fear.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// The find wrapper name and member names are reconstructed.
class CGDBEditTypeStringIDFind : public IGDBEditFind
{
public:
	CGDBEditTypeStringIDFind();
	virtual ~CGDBEditTypeStringIDFind();
	virtual CWnd* CreateView(CWnd* pParent);
	virtual void DestroyView();
	virtual CWnd* GetView() { return m_pDlg; }
	virtual const GUID& GetGUID() { return CGDBEditTypeStringID::s_TypeID; }
	virtual bool Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser);
	virtual bool Replace(CGDBEditAttrib* pAttrib, int nValue);
	virtual const wchar_t* GetName() { return L"StringID"; }
	virtual bool ReadFindValue();
	virtual void EnableFindValue();
	virtual bool ReadReplaceValue();
	virtual void EnableReplaceValue();

private:
	CGDBEditTypeStringIDFindDlg* m_pDlg;
	std::wstring m_sFind;
	std::wstring m_sReplace;
	bool m_bMatchCase;
	bool m_bWholeWord;
};

static TGDBEditFindRegister<CGDBEditTypeStringIDFind> s_RegisterFind;

CGDBEditTypeStringIDFind::CGDBEditTypeStringIDFind()
{
	m_pDlg = NULL;
}

CGDBEditTypeStringIDFind::~CGDBEditTypeStringIDFind()
{
	DestroyView();
}

CWnd* CGDBEditTypeStringIDFind::CreateView(CWnd* pParent)
{
	if (m_pDlg)
		DestroyView();
	m_pDlg = new CGDBEditTypeStringIDFindDlg(pParent);
	m_pDlg->Create(CGDBEditTypeStringIDFindDlg::IDD, pParent);
	return m_pDlg;
}

void CGDBEditTypeStringIDFind::DestroyView()
{
	if (m_pDlg)
	{
		m_pDlg->DestroyWindow();
		delete m_pDlg;
		m_pDlg = NULL;
	}
}

bool CGDBEditTypeStringIDFind::Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser)
{
	if (pFind->GetGUID() != GetGUID())
		return false;
	if (pAttrib->GetTypeID() != GetGUID())
		return false;
	if (!m_pDlg)
		return false;

	for (uint32 i = 0; i < pAttrib->GetValueArray().GetValueList().size(); ++i)
	{
		CString sValue(pAttrib->GetValue(i));
		CString sFind(m_sFind.c_str());
		if (m_bMatchCase)
		{
			int nPos = sValue.Find(sFind);
			if (nPos == -1)
				continue;
			if (m_bWholeWord)
			{
				if (nPos && sValue[nPos - 1] != L' ')
					continue;
				int nEnd = nPos + sFind.GetLength();
				if (nEnd < sValue.GetLength() && sValue[nEnd] != L' ')
					continue;
			}
		}
		else
		{
			sValue.MakeLower();
			sFind.MakeLower();
			int nPos = sValue.Find(sFind);
			if (nPos == -1)
				continue;
			if (m_bWholeWord)
			{
				if (nPos && sValue[nPos - 1] != L' ')
					continue;
				int nEnd = nPos + sFind.GetLength();
				if (nEnd < sValue.GetLength() && sValue[nEnd] != L' ')
					continue;
			}
		}
		pFn(pAttrib, i, pUser);
	}
	return true;
}

bool CGDBEditTypeStringIDFind::Replace(CGDBEditAttrib* pAttrib, int nValue)
{
	if (!m_pDlg)
		return false;
	pAttrib->SetValue(nValue, m_sReplace.c_str());
	return true;
}

bool CGDBEditTypeStringIDFind::ReadFindValue()
{
	if (m_pDlg)
	{
		m_pDlg->GetFindValue(m_sFind);
		m_bMatchCase = m_pDlg->MatchCase();
		m_bWholeWord = m_pDlg->WholeWord();
		m_pDlg->EnableControls(false);
	}
	return true;
}

void CGDBEditTypeStringIDFind::EnableFindValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}

bool CGDBEditTypeStringIDFind::ReadReplaceValue()
{
	if (m_pDlg)
	{
		m_pDlg->GetReplaceValue(m_sReplace);
		m_pDlg->EnableControls(false);
	}
	return true;
}

void CGDBEditTypeStringIDFind::EnableReplaceValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}
