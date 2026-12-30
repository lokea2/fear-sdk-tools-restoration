// Find and replace of the value type Color
#include "stdafx.h"
#include "GDBEditTypeColor.h"
#include "GDBEditTypeColorFindDlg.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"
#include "ltvector.h"


class CGDBEditTypeColorFind : public IGDBEditFind
{
public:
	CGDBEditTypeColorFind();
	virtual ~CGDBEditTypeColorFind();
	virtual CWnd* CreateView(CWnd* pParent);
	virtual void DestroyView();
	virtual CWnd* GetView() { return m_pDlg; }
	virtual const GUID& GetGUID() { return CGDBEditTypeColor::s_TypeID; }
	virtual bool Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser);
	virtual bool Replace(CGDBEditAttrib* pAttrib, int nValue);
	virtual const wchar_t* GetName() { return L"Color"; }
	virtual bool ReadFindValue();
	virtual void EnableFindValue();
	virtual bool ReadReplaceValue();
	virtual void EnableReplaceValue();

private:
	CGDBEditTypeColorFindDlg* m_pDlg;
	CMPColor m_Find;
	CMPColor m_Replace;
	bool m_bIgnoreAlpha;
};

static TGDBEditFindRegister<CGDBEditTypeColorFind> s_RegisterFind;

CGDBEditTypeColorFind::CGDBEditTypeColorFind()
{
	m_pDlg = NULL;		// m_bIgnoreAlpha is not set here
}

CGDBEditTypeColorFind::~CGDBEditTypeColorFind()
{
	DestroyView();
}

CWnd* CGDBEditTypeColorFind::CreateView(CWnd* pParent)
{
	if (m_pDlg)
		DestroyView();
	m_pDlg = new CGDBEditTypeColorFindDlg(pParent);
	m_pDlg->Create(CGDBEditTypeColorFindDlg::IDD, pParent);
	return m_pDlg;
}

void CGDBEditTypeColorFind::DestroyView()
{
	if (m_pDlg)
	{
		m_pDlg->DestroyWindow();
		delete m_pDlg;
		m_pDlg = NULL;
	}
}

bool CGDBEditTypeColorFind::Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser)
{
	if (pFind->GetGUID() != GetGUID())
		return false;
	if (pAttrib->GetTypeID() != GetGUID())
		return false;
	if (!m_pDlg)
		return false;
	CGDBEditTypeColor* pColor = static_cast<CGDBEditTypeColor*>(pAttrib);
	for (uint32 i = 0; i < pColor->GetValueArray().GetValueList().size(); ++i)
	{
		CMPColor Color = pColor->GetColor(i);
		if ((m_bIgnoreAlpha && Color.GetR() == m_Find.GetR() && Color.GetG() == m_Find.GetG() && Color.GetB() == m_Find.GetB()) ||
			(!m_bIgnoreAlpha && Color.GetA() == m_Find.GetA() && Color.GetR() == m_Find.GetR() &&
			Color.GetG() == m_Find.GetG() && Color.GetB() == m_Find.GetB()))
			pFn(pAttrib, i, pUser);
	}
	return true;
}

bool CGDBEditTypeColorFind::Replace(CGDBEditAttrib* pAttrib, int nValue)
{
	static_cast<CGDBEditTypeColor*>(pAttrib)->SetColor(nValue, m_Replace);
	return true;
}

bool CGDBEditTypeColorFind::ReadFindValue()
{
	if (m_pDlg)
	{
		m_pDlg->EnableValue(false);
		m_Find = m_pDlg->GetFindColor();
		m_bIgnoreAlpha = m_pDlg->IgnoresAlpha();
	}
	return true;
}

bool CGDBEditTypeColorFind::ReadReplaceValue()
{
	if (m_pDlg)
	{
		m_pDlg->EnableValue(false);
		m_Replace = m_pDlg->GetReplaceColor();
	}
	return true;
}

void CGDBEditTypeColorFind::EnableFindValue()
{
	if (m_pDlg)
		m_pDlg->EnableValue(true);
}

void CGDBEditTypeColorFind::EnableReplaceValue()
{
	if (m_pDlg)
		m_pDlg->EnableValue(true);
}
