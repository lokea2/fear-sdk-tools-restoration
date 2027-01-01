// A folder of the database. See GDBEditCategory.h about the names.
#include "stdafx.h"
#include "GDBEditCategory.h"
#include "GDBEditSchema.h"
#include "GDBEditSourceControl.h"
#include "GDBEditMgr.h"
#include "GDBEdit.h"
#include "BaseFrame.h"
#include "UnicodeFileParse.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

CGDBEditCategory::CGDBEditCategory()
{
	m_pSchema = NULL;
	m_pParent = NULL;
	m_dwFlags = 0;
	m_nFileTime = 0;
}

CGDBEditCategory::CGDBEditCategory(const wchar_t* szName, const wchar_t* szHelpText, const wchar_t* szComment, CGDBEditCategory* pParent, CGDBEditSchema* pSchema, bool bSystem)
{
	m_sName = szName;
	m_sComment = szComment;
	m_sHelpText = szHelpText;
	m_pParent = pParent;
	m_pSchema = pSchema;
	m_dwFlags = 0;
	m_nFileTime = 0;
	if (bSystem)
		m_dwFlags |= CATEGORY_FLAG_SYSTEM;
	if (m_pSchema)
		m_pSchema->AddRef();
}

CGDBEditCategory::~CGDBEditCategory()
{
	Term();
}

CGDBEditCategory* CGDBEditCategory::CreateFromFile(const wchar_t* szFileName, CGDBEditCategory* pParent)
{
	std::wstring sName(szFileName);
	std::wstring::size_type nPos = sName.find_last_of(L'\\');
	if (nPos == std::wstring::npos)
		nPos = sName.find_last_of(L'/');
	if (nPos != std::wstring::npos)
		sName.erase(nPos);
	nPos = sName.find_last_of(L'\\');
	if (nPos == std::wstring::npos)
		nPos = sName.find_last_of(L'/');
	if (nPos != std::wstring::npos)
		sName.erase(0, nPos + 1);

	CUnicodeFileParse_ReadOnly File;
	if (!File.Import(szFileName))
	{
		if (::GetLastError() == ERROR_INVALID_DATA)
		{
			CString sText;
			sText.Format(L"The following category file is not in Unicode format and cannot be parsed:\n\n%s", szFileName);
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Invalid Category File Format", MB_ICONERROR);
		}
		return NULL;
	}

	std::wstring sSchema;
	File.ReadString(L"Category", L"Schema", sSchema);
	std::wstring sComment;
	File.ReadString(L"Category", L"Comment", sComment);
	theApp.UnescapeText(sComment);
	std::wstring sHelp;
	File.ReadString(L"Category", L"Help", sHelp);
	theApp.UnescapeText(sHelp);
	CGDBEditSchema* pSchema = theApp.m_GDBEditMgr.FindSchemaByName(sSchema.c_str());
	if (!pSchema && sSchema[0])
	{
		CString sText;
		sText.Format(133, sName.c_str(), sSchema.c_str());
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Invalid Schema", MB_ICONERROR);
		return NULL;
	}

	CGDBEditCategory* pCategory = new CGDBEditCategory(MPW2CT(sName.c_str()), sHelp.c_str(), sComment.c_str(), pParent, pSchema, true);
	pCategory->AddRef();
	pCategory->m_sFileName = szFileName;
	pCategory->GetFileTime(&pCategory->m_nFileTime);
	return pCategory;
}

bool CGDBEditCategory::LoadFromFile()
{
	if (!m_sFileName[0])
		return false;
	CUnicodeFileParse_ReadOnly File;
	const wchar_t* szFileName = m_sFileName.c_str();
	bool bFailed = !File.Import(szFileName);
	if (bFailed)
		return false;

	std::wstring sComment;
	File.ReadString(L"Category", L"Comment", m_sComment);
	theApp.UnescapeText(m_sComment);
	std::wstring sHelp;
	File.ReadString(L"Category", L"Help", m_sHelpText);
	theApp.UnescapeText(m_sHelpText);
	bool bSystem = File.ReadBoolean(L"Category", L"System");
	if (bSystem)
		m_dwFlags |= CATEGORY_FLAG_SYSTEM;
	else
		m_dwFlags &= ~CATEGORY_FLAG_SYSTEM;
	GetFileTime(&m_nFileTime);
	return true;
}

bool CGDBEditCategory::SaveToFile(const wchar_t* szPath)
{
	if (!(m_dwFlags & CATEGORY_FLAG_SYSTEM))
		return true;
#line 244
	LTASSERT((szPath[_tcsclen(szPath)-1] == '/') || (szPath[_tcsclen(szPath)-1] == '\\'), "CGDBEditCategory::SaveToFile");
	std::wstring sPath(szPath);
	sPath += m_sName.c_str();
	BOOL bCreated = ::CreateDirectory(sPath.c_str(), NULL);
	if (!bCreated)
	{
		if (::GetLastError() != ERROR_ALREADY_EXISTS)
			return false;
	}
	std::wstring sSlash;
	if (wcsrchr(sPath.c_str(), L'\\'))
		sSlash = L"\\";
	else
		sSlash = L"/";
	std::wstring sFile = sPath + sSlash + L"gdb.category";

	CUnicodeFileParse_ReadWrite File;
	File.WriteString(L"Category", L"Schema", m_pSchema ? m_pSchema->GetName() : L"");
	std::wstring sComment(m_sComment.c_str());
	theApp.EscapeText(sComment);
	File.WriteString(L"Category", L"Comment", sComment.c_str());
	std::wstring sHelp(m_sHelpText.c_str());
	theApp.EscapeText(sHelp);
	File.WriteString(L"Category", L"Help", sHelp.c_str());
	File.WriteBoolean(L"Category", L"System", (m_dwFlags & CATEGORY_FLAG_SYSTEM) == CATEGORY_FLAG_SYSTEM);
	File.Export(sFile.c_str(), 1);
	m_sFileName = sFile.c_str();
	GetFileTime(&m_nFileTime);
	return true;
}

HCATEGORYCREATOR CGDBEditCategory::SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HDATABASECREATOR hDatabase)
{
	std::wstring sPath;
	theApp.m_GDBEditMgr.GetCategoryPath(this, sPath);
	std::string sSchema;
	if (m_pSchema)
		sSchema = MPW2A(m_pSchema->GetName());
	return pDatabaseMgr->CreateCategory(hDatabase, MPW2A(sPath.c_str()), sSchema.c_str());
}

CGDBEditCategory* CGDBEditCategory::Clone()
{
	CGDBEditCategory* pCategory = new CGDBEditCategory;
	if (!pCategory)
		return NULL;
	pCategory->AddRef();
	*pCategory = *this;
	return pCategory;
}

CGDBEditCategory& CGDBEditCategory::operator=(const CGDBEditCategory& Other)
{
	Term();
	m_sName = Other.m_sName;
	m_sComment = Other.m_sComment;
	m_dwFlags = Other.m_dwFlags;
	m_pSchema = Other.m_pSchema;
	m_pParent = Other.m_pParent;
	m_pParent = Other.m_pParent;
	return *this;
}

void CGDBEditCategory::Term()
{
	for (int i = (int)m_aRecords.size() - 1; i >= 0; --i)
		theApp.m_GDBEditMgr.DeleteRecord(m_aRecords[0], true);
	for (int i = (int)m_aCategories.size() - 1; i >= 0; --i)
		theApp.m_GDBEditMgr.DeleteCategory(m_aCategories[0], true);
	if (m_pSchema)
	{
		m_pSchema->Release();
		m_pSchema = NULL;
	}
	m_pParent = NULL;
	m_nFileTime = 0;
}

bool CGDBEditCategory::Validate(CValidationCore* pCore)
{
	bool bResult = true;
	for (uint32 i = 0; i < m_aRecords.size(); ++i)
	{
		if (!m_aRecords[i]->Validate(pCore))
			bResult = false;
	}
	for (uint32 i = 0; i < m_aCategories.size(); ++i)
	{
		if (!m_aCategories[i]->Validate(pCore))
			bResult = false;
	}
	return bResult;
}

bool CGDBEditCategory::CheckOut()
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
		return true;
	if (!m_sFileName.c_str()[0])
		return true;
	ISourceControlProviderPtr pProvider = theApp.m_GDBEditMgr.GetSourceControl().GetProvider();
	if (pProvider)
	{
		try
		{
			VARIANT_BOOL bCheckedOut;
			pProvider->FileCheckedOutByThisUser(m_sFileName.c_str(), &bCheckedOut);
			if (!bCheckedOut)
			{
				if (!theApp.m_GDBEditMgr.GetSourceControl().CheckOutForEdit(this))
					return false;
				return true;
			}
			return true;
		}
		catch (_com_error& Error)
		{
			if (Error.Error() == E_SC_NOTMANAGED)
				return true;
			return false;
		}
	}
	return true;
}

void CGDBEditCategory::SetHelpText(const wchar_t* szHelpText)
{
	if (theApp.m_dwFlags & OPTION_SOURCE_CONTROL)
	{
		if (!LTStrEquals(szHelpText, m_sHelpText.c_str()) && !CheckOut())
			return;
	}
	m_sHelpText = szHelpText;
}

void CGDBEditCategory::SetComment(const wchar_t* szComment)
{
	if (theApp.m_dwFlags & OPTION_SOURCE_CONTROL)
	{
		if (!LTStrEquals(szComment, m_sComment.c_str()) && !CheckOut())
			return;
	}
	m_sComment = szComment;
}
