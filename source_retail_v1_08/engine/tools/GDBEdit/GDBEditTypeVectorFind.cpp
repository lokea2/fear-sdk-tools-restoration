// Find and replace of the value type Vector
#include "stdafx.h"
#include "GDBEditTypeVector.h"
#include "GDBEditTypeVectorFindDlg.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// The find wrapper name and member names are reconstructed.
class CGDBEditTypeVectorFind : public IGDBEditFind
{
public:
	CGDBEditTypeVectorFind();
	virtual ~CGDBEditTypeVectorFind();
	virtual CWnd* CreateView(CWnd* pParent);
	virtual void DestroyView();
	virtual CWnd* GetView() { return m_pDlg; }
	virtual const GUID& GetGUID() { return CGDBEditTypeVector::s_TypeID; }
	virtual bool Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser);
	virtual bool Replace(CGDBEditAttrib* pAttrib, int nValue);
	virtual const wchar_t* GetName() { return TYPENAME_VECTOR; }
	virtual bool ReadFindValue();
	virtual void EnableFindValue();
	virtual bool ReadReplaceValue();
	virtual void EnableReplaceValue();

private:
	CGDBEditTypeVectorFindDlg* m_pDlg;
	LTVector4 m_vFind;
	LTVector4 m_vReplace;
	bool m_bFind2;
	bool m_bFind3;
	bool m_bFind4;
};

static TGDBEditFindRegister<CGDBEditTypeVectorFind> s_RegisterFind;

CGDBEditTypeVectorFind::CGDBEditTypeVectorFind()
{
	m_pDlg = NULL;
}

CGDBEditTypeVectorFind::~CGDBEditTypeVectorFind()
{
	DestroyView();
}

CWnd* CGDBEditTypeVectorFind::CreateView(CWnd* pParent)
{
	if (m_pDlg)
		DestroyView();
	m_pDlg = new CGDBEditTypeVectorFindDlg(pParent);
	m_pDlg->Create(CGDBEditTypeVectorFindDlg::IDD, pParent);
	return m_pDlg;
}

void CGDBEditTypeVectorFind::DestroyView()
{
	if (m_pDlg)
	{
		m_pDlg->DestroyWindow();
		delete m_pDlg;
		m_pDlg = NULL;
	}
}

bool CGDBEditTypeVectorFind::Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser)
{
	if (pFind->GetGUID() != GetGUID())
		return false;
	if (pAttrib->GetTypeID() != GetGUID())
		return false;
	if (!m_pDlg)
		return false;

	CGDBEditTypeVector* pVector = static_cast<CGDBEditTypeVector*>(pAttrib);
	for (uint32 i = 0; i < pAttrib->GetValueArray().GetValueList().size(); ++i)
	{
		LTVector4 vValue = pVector->GetVector(i);
		switch (pVector->m_eVectorKind)
		{
		case CGDBEditTypeVector::VECTOR_2:
			if (m_bFind2 && m_vFind.x == vValue.x && m_vFind.y == vValue.y)
				pFn(pAttrib, i, pUser);
			break;
		case CGDBEditTypeVector::VECTOR_3:
			if (m_bFind3 && m_vFind.x == vValue.x && m_vFind.y == vValue.y && m_vFind.z == vValue.z)
				pFn(pAttrib, i, pUser);
			break;
		case CGDBEditTypeVector::VECTOR_4:
			if (m_bFind4 && m_vFind.x == vValue.x && m_vFind.y == vValue.y && m_vFind.z == vValue.z && m_vFind.w == vValue.w)
				pFn(pAttrib, i, pUser);
			break;
		}
	}
	return true;
}

bool CGDBEditTypeVectorFind::Replace(CGDBEditAttrib* pAttrib, int nValue)
{
	CGDBEditTypeVector* pVector = static_cast<CGDBEditTypeVector*>(pAttrib);
	switch (pVector->m_eVectorKind)
	{
	case CGDBEditTypeVector::VECTOR_2:
		pVector->SetVector(nValue, LTVector4(m_vReplace.x, m_vReplace.y, 0.0f, 0.0f));
		break;
	case CGDBEditTypeVector::VECTOR_3:
		pVector->SetVector(nValue, LTVector4(m_vReplace.x, m_vReplace.y, m_vReplace.z, 0.0f));
		break;
	case CGDBEditTypeVector::VECTOR_4:
		pVector->SetVector(nValue, m_vReplace);
		break;
	}
	return false;
}

bool CGDBEditTypeVectorFind::ReadFindValue()
{
	if (m_pDlg)
	{
		m_bFind2 = m_pDlg->FindVector2();
		m_bFind3 = m_pDlg->FindVector3();
		m_bFind4 = m_pDlg->FindVector4();
		if (!m_bFind2 && !m_bFind3 && !m_bFind4)
		{
			m_pDlg->GetParent()->MessageBox(L"At least one vector type must be selected to perform the search.",
				L"Invalid Find Data", MB_ICONWARNING);
			return false;
		}
		m_vFind = m_pDlg->GetFindValue();
		m_pDlg->EnableControls(false);
	}
	return true;
}

void CGDBEditTypeVectorFind::EnableFindValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}

bool CGDBEditTypeVectorFind::ReadReplaceValue()
{
	if (m_pDlg)
	{
		m_vReplace = m_pDlg->GetReplaceValue();
		m_pDlg->EnableControls(false);
	}
	return true;
}

void CGDBEditTypeVectorFind::EnableReplaceValue()
{
	if (m_pDlg)
		m_pDlg->EnableControls(true);
}
