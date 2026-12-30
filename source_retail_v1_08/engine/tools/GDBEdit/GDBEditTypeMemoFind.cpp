// Find and replace of the value type Memo
#include "stdafx.h"
#include "GDBEditTypeMemo.h"
#include "GDBEditTypeMemoFindDlg.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "GDBEditMgr.h"
#include "GDBEdit.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// The find wrapper name and member names are reconstructed.
class CGDBEditTypeMemoFind : public IGDBEditFind
{
public:
	CGDBEditTypeMemoFind();
	virtual ~CGDBEditTypeMemoFind();
	virtual CWnd* CreateView(CWnd* pParent);
	virtual void DestroyView();
	virtual CWnd* GetView() { return m_pDlg; }
	virtual const GUID& GetGUID() { return CGDBEditTypeMemo::s_TypeID; }
	virtual bool Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser);
	virtual bool Replace(CGDBEditAttrib* pAttrib, int nValue);
	virtual const wchar_t* GetName() { return TYPENAME_MEMO; }
	virtual bool ReadFindValue();
	virtual void EnableFindValue();
	virtual bool ReadReplaceValue();
	virtual void EnableReplaceValue();

private:
	CGDBEditTypeMemoFindDlg* m_pDlg;
	std::wstring m_sFind;
	std::wstring m_sReplace;
	bool m_bMatchCase;
	bool m_bWholeWord;
};

static TGDBEditFindRegister<CGDBEditTypeMemoFind> s_RegisterFind;

CGDBEditTypeMemoFind::CGDBEditTypeMemoFind()
{
	m_pDlg = NULL;
}

CGDBEditTypeMemoFind::~CGDBEditTypeMemoFind()
{
	DestroyView();
}

CWnd* CGDBEditTypeMemoFind::CreateView(CWnd* pParent)
{
	if (m_pDlg)
		DestroyView();
	m_pDlg = new CGDBEditTypeMemoFindDlg(pParent);
	m_pDlg->Create(CGDBEditTypeMemoFindDlg::IDD, pParent);
	return m_pDlg;
}

void CGDBEditTypeMemoFind::DestroyView()
{
	if (m_pDlg)
	{
		m_pDlg->DestroyWindow();
		delete m_pDlg;
		m_pDlg = NULL;
	}
}

bool CGDBEditTypeMemoFind::Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser)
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

bool CGDBEditTypeMemoFind::Replace(CGDBEditAttrib* pAttrib, int nValue)
{
	pAttrib->SetValue(nValue, m_sReplace.c_str());
	return true;
}

bool CGDBEditTypeMemoFind::ReadFindValue()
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

void CGDBEditTypeMemoFind::EnableFindValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}

bool CGDBEditTypeMemoFind::ReadReplaceValue()
{
	if (m_pDlg)
	{
		m_pDlg->GetReplaceValue(m_sReplace);
		m_pDlg->EnableControls(false);
	}
	return true;
}

void CGDBEditTypeMemoFind::EnableReplaceValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}
