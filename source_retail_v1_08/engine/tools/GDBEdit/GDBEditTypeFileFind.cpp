// Find and replace of the value type File
#include "stdafx.h"
#include "GDBEditTypeFile.h"
#include "GDBEditTypeFileFindDlg.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "GDBEdit.h"
#include "BaseFrame.h"
#include "ValidationCore.h"
#include "AssetLibrarySource.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

class CGDBEditTypeFileFind : public IGDBEditFind
{
public:
	CGDBEditTypeFileFind();
	virtual ~CGDBEditTypeFileFind();
	virtual CWnd* CreateView(CWnd* pParent);
	virtual void DestroyView();
	virtual CWnd* GetView() { return m_pDlg; }
	virtual const GUID& GetGUID() { return CGDBEditTypeFile::s_TypeID; }
	virtual bool Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser);
	virtual bool Replace(CGDBEditAttrib* pAttrib, int nValue);
	virtual const wchar_t* GetName() { return L"File"; }
	virtual bool ReadFindValue();
	virtual void EnableFindValue();
	virtual bool ReadReplaceValue();
	virtual void EnableReplaceValue();

private:
	void AddRuntimeDir(std::wstring& sPath);

	CGDBEditTypeFileFindDlg* m_pDlg;
	std::wstring m_sFind;
	std::wstring m_sReplace;
};

static TGDBEditFindRegister<CGDBEditTypeFileFind> s_RegisterFind;

CGDBEditTypeFileFind::CGDBEditTypeFileFind()
{
	m_pDlg = NULL;
}

CGDBEditTypeFileFind::~CGDBEditTypeFileFind()
{
	DestroyView();
}

CWnd* CGDBEditTypeFileFind::CreateView(CWnd* pParent)
{
	if (m_pDlg)
		DestroyView();
	m_pDlg = new CGDBEditTypeFileFindDlg(pParent);
	m_pDlg->Create(CGDBEditTypeFileFindDlg::IDD, pParent);
	return m_pDlg;
}

void CGDBEditTypeFileFind::DestroyView()
{
	if (m_pDlg)
	{
		m_pDlg->DestroyWindow();
		delete m_pDlg;
		m_pDlg = NULL;
	}
}

bool CGDBEditTypeFileFind::Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser)
{
	if (pFind->GetGUID() != GetGUID())
		return false;
	if (pAttrib->GetTypeID() != GetGUID())
		return false;
	if (!m_pDlg)
		return false;
	for (uint32 i = 0; i < pAttrib->GetValueArray().GetValueList().size(); ++i)
	{
		std::wstring sValue(pAttrib->GetValue(i));
		if (LTStrIEquals(sValue.c_str(), m_sFind.c_str()))
			pFn(pAttrib, i, pUser);
	}
	return true;
}

bool CGDBEditTypeFileFind::Replace(CGDBEditAttrib* pAttrib, int nValue)
{
	pAttrib->SetValue(nValue, m_sReplace.c_str());
	return true;
}

bool CGDBEditTypeFileFind::ReadFindValue()
{
	if (m_pDlg)
	{
		m_pDlg->GetFindText(m_sFind);
		m_pDlg->EnableValue(false);
	}
	return true;
}

void CGDBEditTypeFileFind::EnableFindValue()
{
	if (m_pDlg)
		m_pDlg->EnableValue(true);
}

// Our name. The authors' mistake is kept: the directory overwrites the relative name and is then
// added to itself, so a relative name in the replace field is never found.
void CGDBEditTypeFileFind::AddRuntimeDir(std::wstring& sPath)
{
	if (!wcschr(sPath.c_str(), L':') && (sPath[0] != L'\\' || sPath[1] != L'\\'))
	{
		sPath = (const wchar_t*)theApp.m_sRuntimeDirSlash;
		sPath += sPath;
	}
}

bool CGDBEditTypeFileFind::ReadReplaceValue()
{
	if (!m_pDlg)
		return true;
	m_pDlg->GetReplaceText(m_sReplace);
	std::wstring sPath(m_sReplace);
	AddRuntimeDir(sPath);
	bool bMissing = ::GetFileAttributes(sPath.c_str()) == INVALID_FILE_ATTRIBUTES;
	if (bMissing)
	{
		m_pDlg->GetParent()->MessageBox(L"The file specified in the replace field does not exist.", L"Invalid Replace Data", MB_ICONWARNING);
		return false;
	}
	m_pDlg->EnableValue(false);
	return true;
}

void CGDBEditTypeFileFind::EnableReplaceValue()
{
	if (m_pDlg)
		m_pDlg->EnableValue(true);
}
