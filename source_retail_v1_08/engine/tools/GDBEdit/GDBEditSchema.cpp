// A schema. See GDBEditSchema.h about the names.
#include "stdafx.h"
#include "GDBEditSchema.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSourceControl.h"
#include "GDBEditMgr.h"
#include "GDBEdit.h"
#include "BaseFrame.h"
#include "UnicodeFileParse.h"
#include "ltstrutils.h"

// (our name)
struct SReleaseRef
{
	void operator()(CGDBEditRef* pRef) const { if (pRef) pRef->Release(); }
};

// "Attrib.<name>.<build>": the names of the sections of a schema file (the functions are our names)
bool HasAttributeBuild(const wchar_t* szSection)
{
	wchar_t szPrefix[] = L"Attrib.";
	if (!LTSubStrIEquals(szSection, szPrefix, LTARRAYSIZE(szPrefix) - 1))
		return false;
	std::wstring sName(szSection + LTARRAYSIZE(szPrefix) - 1);
	if (sName.find_last_of(L'.') == std::wstring::npos)
		return false;
	return true;
}

int GetAttributeBuild(const wchar_t* szSection)
{
	wchar_t szPrefix[] = L"Attrib.";
	if (!LTSubStrIEquals(szSection, szPrefix, LTARRAYSIZE(szPrefix) - 1))
		return 0;
	std::wstring sName(szSection + LTARRAYSIZE(szPrefix) - 1);
	std::wstring::size_type nPos = sName.find_last_of(L'.');
	if (nPos == std::wstring::npos)
		return 0;
	sName.erase(0, nPos + 1);
	return _wtoi(sName.c_str());
}

bool GetAttributeName(const wchar_t* szSection, std::wstring& sName)
{
	wchar_t szPrefix[] = L"Attrib.";
	if (!LTSubStrIEquals(szSection, szPrefix, LTARRAYSIZE(szPrefix) - 1))
		return false;
	sName = szSection + LTARRAYSIZE(szPrefix) - 1;
	std::wstring::size_type nPos = sName.find_last_of(L'.');
	if (nPos != std::wstring::npos)
		sName.erase(nPos);
	return true;
}

CGDBEditSchema::CGDBEditSchema(const wchar_t* szName, const wchar_t* szHelpText, const wchar_t* szParent)
	: m_dwFlags(0), m_pParent(NULL)
{
	m_sName = szName;
	m_sHelpText = szHelpText;
	m_sParent = szParent;
	m_nFileTime = 0;
	m_pTemplateRecord = new CGDBEditRecord;
	m_pTemplateRecord->AddRef();
}

CGDBEditSchema::~CGDBEditSchema()
{
	Term();
	m_sName.resize(0);
	m_sHelpText.resize(0);
	m_sParent.resize(0);
	if (m_pTemplateRecord)
	{
		m_pTemplateRecord->Release();
		m_pTemplateRecord = NULL;
	}
}

bool CGDBEditSchema::AddAttribute(const wchar_t* szName, const wchar_t* szType, const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData)
{
#line 81
	LTASSERT(m_pTemplateRecord, "CGDBEditSchema::AddAttribute");
	if (!m_pTemplateRecord)
		return false;
	if (!m_pTemplateRecord->AddAttribute(szName, szType, szDefault, pSchemaData))
		return false;
	return true;
}

bool CGDBEditSchema::ResolveParent()
{
	if (!m_sParent.empty())
	{
		m_pParent = theApp.m_GDBEditMgr.FindSchemaByName(m_sParent.c_str());
		if (!m_pParent)
			return false;
		if (m_pTemplateRecord)
			m_pTemplateRecord->InheritAttributes(m_pParent->m_pTemplateRecord);
	}
	return true;
}

void CGDBEditSchema::Term()
{
	std::for_each(m_aAttribData.begin(), m_aAttribData.end(), SReleaseRef());
	m_aAttribData.resize(0);
	m_aAttribData.resize(0);
	if (m_pTemplateRecord)
		m_pTemplateRecord->Term();
	m_pParent = NULL;
	m_nFileTime = 0;
}

// Orders the builds of each attribute one behind the other (the name is the authors')
void CGDBEditSchema::SortAttributes(CUnicodeFileParse_ReadOnly::TSectionList& Sections, const wchar_t* szFileName)
{
	wchar_t szPrefix[] = L"Attrib.";
	for (uint32 i = 0; i < Sections.size(); ++i)
	{
		while (_wcsnicmp(Sections[i].GetName(), szPrefix, LTARRAYSIZE(szPrefix) - 1) == 0)
		{
			std::wstring sName;
			GetAttributeName(Sections[i].GetName(), sName);
			bool bErased = false;
			for (uint32 j = i + 1; j < Sections.size(); ++j)
			{
				if (_wcsnicmp(Sections[j].GetName(), szPrefix, LTARRAYSIZE(szPrefix) - 1) == 0)
				{
					std::wstring sOther;
					GetAttributeName(Sections[j].GetName(), sOther);
					if (LTStrIEquals(sName.c_str(), sOther.c_str()))
					{
						uint32 nBuild = GetAttributeBuild(Sections[i].GetName());
						uint32 nOtherBuild = GetAttributeBuild(Sections[j].GetName());
						if (nBuild == nOtherBuild)
						{
							bool bHasBuild = HasAttributeBuild(Sections[i].GetName());
							bool bOtherHasBuild = HasAttributeBuild(Sections[j].GetName());
							if (bHasBuild == bOtherHasBuild)
							{
#line 188
								LTERROR("Duplicate Attributes");
								CString sText;
								sText.Format(L"The following schema contains duplicate attributes.\n\nAttribute A: %s\nAttribute B: %s\n\n%s", Sections[i].GetName(), Sections[j].GetName(), szFileName);
								((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Duplicate Attributes", MB_ICONERROR);
								Sections.erase(Sections.begin() + j);
								--j;
								continue;
							}
							else if (bHasBuild)
							{
								Sections.erase(Sections.begin() + j);
								--j;
								continue;
							}
							else if (bOtherHasBuild)
							{
								Sections.erase(Sections.begin() + i);
								--i;
								bErased = true;
								break;
							}
						}
						uint32 k;
						for (k = i; k < Sections.size(); ++k)
						{
							if (k == j)
								continue;
							std::wstring sThird;
							GetAttributeName(Sections[k].GetName(), sThird);
							if (!LTStrIEquals(sOther.c_str(), sThird.c_str()))
								break;
							if (GetAttributeBuild(Sections[k].GetName()) < nOtherBuild)
								break;
						}
						if (k != j)
						{
							Sections.insert(Sections.begin() + k, Sections[j]);
							Sections.erase(Sections.begin() + j + (k < j ? 1 : 0));
						}
					}
				}
			}
			if (!bErased)
				break;
		}
	}
}

CGDBEditSchema* CGDBEditSchema::CreateFromFile(const wchar_t* szFileName, CGDBEditSchema* pSchema)
{
	wchar_t szPrefix[] = L"Attrib.";
	CUnicodeFileParse_ReadOnly File;
	if (!File.Import(szFileName))
	{
		if (::GetLastError() == ERROR_INVALID_DATA)
		{
			CString sText;
			sText.Format(L"The following schema file is not in Unicode format and cannot be parsed:\n\n%s", szFileName);
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Invalid Schema File Format", MB_ICONERROR);
		}
		return NULL;
	}

	std::wstring sName;
	File.ReadString(L"Schema", L"Name", sName);
	std::wstring sHelp;
	File.ReadString(L"Schema", L"Help", sHelp);
	std::wstring sParent;
	File.ReadString(L"Schema", L"Parent", sParent);

	CGDBEditSchema* pOther = theApp.m_GDBEditMgr.FindSchemaByName(sName.c_str());
	if (pOther && pOther != pSchema)
	{
		CString sText;
		const wchar_t* szOther = pOther->GetFileName();
		const wchar_t* szSchema = sName.c_str();
		sText.Format(134, szSchema, szFileName, szOther);
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Schema Duplicates", MB_ICONERROR);
		return NULL;
	}

	CGDBEditSchema* pNew;
	if (pSchema)
		pNew = pSchema;
	else
	{
		pNew = new CGDBEditSchema(sName.c_str(), sHelp.c_str(), sParent.c_str());
		if (!pNew)
			return NULL;
		pNew->AddRef();
	}
	pNew->m_sFileName = szFileName;
	pNew->GetFileTime(&pNew->m_nFileTime);

	std::wstring sType;
	std::wstring sData;
	std::wstring sDefault;
	std::wstring sUnicode;
	std::wstring sDeleted;
	std::wstring sInherit;
	SortAttributes(File.GetSections(), pNew->GetFileName());
	for (uint32 i = 0; i < File.GetSections().size(); ++i)
	{
		if (_wcsnicmp(File.GetSections()[i].GetName(), szPrefix, LTARRAYSIZE(szPrefix) - 1) != 0)
			continue;
		if (!File.ReadString(File.GetSections()[i].GetName(), L"Type", sType))
			continue;
		if (!File.ReadString(File.GetSections()[i].GetName(), L"Data", sData))
			sData.resize(0);
		if (!File.ReadString(File.GetSections()[i].GetName(), L"Default", sDefault))
			sDefault.resize(0);
		if (!File.ReadString(File.GetSections()[i].GetName(), L"Deleted", sDeleted))
			sDeleted.resize(0);
		bool bDeleted = LTStrIEquals(sDeleted.c_str(), L"True");
		if (!File.ReadString(File.GetSections()[i].GetName(), L"Inherit", sInherit))
			sInherit.resize(0);
		bool bInherit = !LTStrIEquals(sInherit.c_str(), L"False");
		if (!File.ReadString(File.GetSections()[i].GetName(), L"Unicode", sUnicode))
			sUnicode.resize(0);
		bool bUnicode = LTStrIEquals(sUnicode.c_str(), L"True");
		if (!File.ReadString(File.GetSections()[i].GetName(), L"Help", sHelp))
			sHelp.resize(0);
		int nValues = File.ReadInteger(File.GetSections()[i].GetName(), L"Values");
		if (nValues == 0)
			nValues = 1;
		int nBuild = GetAttributeBuild(File.GetSections()[i].GetName());
		std::wstring sAttribute;
		GetAttributeName(File.GetSections()[i].GetName(), sAttribute);

		SGDBEditSchemaAttribParams Params(sAttribute.c_str(), sData.c_str(), sHelp.c_str(), szFileName, nValues, nBuild, bUnicode, bDeleted, bInherit, pNew);
		CGDBEditSchemaAttribData* pSchemaData = GDBEditSchemaAttribDataMgr::CreateAttribData(sType.c_str(), Params);
		if (!pSchemaData)
		{
			CString sText;
			const wchar_t* szSchema = pNew->GetName();
			const wchar_t* szType = sType.c_str();
			sText.Format(L"Failed to create attribute of type '%s' in schema '%s'.  The attribute type may be invalid.\n\n%s", szType, szSchema, pNew->GetFileName());
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Invalid Attribute", MB_ICONERROR);
			continue;
		}
		pNew->m_aAttribData.push_back(pSchemaData);
		pNew->AddAttribute(sAttribute.c_str(), sType.c_str(), sDefault.c_str(), pSchemaData);
	}
	return pNew;
}

bool CGDBEditSchema::Reload()
{
	if (!m_sFileName.c_str()[0])
		return false;
	std::wstring sFileName(m_sFileName.c_str());
	Term();
	const wchar_t* szFileName = sFileName.c_str();
	CreateFromFile(szFileName, this);
	theApp.m_GDBEditMgr.UpdateSchemaRecords(this, false);
	return true;
}

bool CGDBEditSchema::SaveToFile(const wchar_t* szPath, bool bForce)
{
#line 409
	LTASSERT(m_pTemplateRecord, "CGDBEditSchema::SaveToFile");
	if (!m_pTemplateRecord)
		return false;
	if (!bForce && !(m_dwFlags & FLAG_MODIFIED))
		return true;

	CUnicodeFileParse_ReadWrite File;
	if (m_sFileName.c_str()[0])
	{
		if (szPath)
		{
			wchar_t szDrive[_MAX_DRIVE];
			wchar_t szDir[256];
			wchar_t szName[256];
			wchar_t szFile[260];
			_wsplitpath(m_sFileName.c_str(), NULL, NULL, szName, NULL);
			_wsplitpath(szPath, szDrive, szDir, NULL, NULL);
			_wmakepath(szFile, szDrive, szDir, szName, L"schema");
			m_sFileName = szFile;
		}
	}
	else
	{
#line 443
		LTASSERT((szPath[_tcsclen(szPath)-1] == '/') || (szPath[_tcsclen(szPath)-1] == '\\'), "CGDBEditSchema::SaveToFile");
		std::wstring sFile(szPath);
		sFile += m_sName.c_str();
		sFile += L".schema";
		m_sFileName = sFile.c_str();
	}

	File.WriteString(L"Schema", L"Name", m_sName.c_str());
	File.WriteString(L"Schema", L"Help", m_sHelpText.c_str());
	if (m_pParent)
		File.WriteString(L"Schema", L"Parent", m_pParent->GetName());
	else
		File.WriteString(L"Schema", L"Parent", L"");

	std::wstring sSection;
	for (uint32 i = 0; i < m_aAttribData.size(); ++i)
	{
		wchar_t szBuild[30];
		sSection = L"Attrib.";
		sSection += m_aAttribData[i]->GetName();
		LTSNPrintF(szBuild, LTARRAYSIZE(szBuild), L"%d", m_aAttribData[i]->m_nBuild);
		sSection += L".";
		sSection += szBuild;
		File.WriteString(sSection.c_str(), L"Type", m_pTemplateRecord->m_aAttributes[i]->GetClassTypeName());
		File.WriteString(sSection.c_str(), L"Data", m_aAttribData[i]->GetData());
		File.WriteString(sSection.c_str(), L"Default", m_pTemplateRecord->m_aAttributes[i]->m_pDefault->GetValue(0));
		File.WriteBoolean(sSection.c_str(), L"Unicode", m_aAttribData[i]->IsUnicode());
		File.WriteBoolean(sSection.c_str(), L"Deleted", m_aAttribData[i]->IsDeferred());
		File.WriteBoolean(sSection.c_str(), L"Inherit", m_aAttribData[i]->IsInherit());
		File.WriteInteger(sSection.c_str(), L"Values", m_aAttribData[i]->GetNumValues());
		File.WriteString(sSection.c_str(), L"Help", m_aAttribData[i]->GetHelpText());
	}

	if (!theApp.m_GDBEditMgr.GetSourceControl().CheckOutForEdit(this))
	{
		CString sText;
		sText.Format(L"Failed to check the following file out.  The file cannot be saved.\n\n%s", m_sFileName.c_str());
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Schema Check Out Failed", MB_ICONERROR);
		return false;
	}
	bool bDone = false;
	while (!bDone)
	{
		const wchar_t* szFile = m_sFileName.c_str();
		if (File.Export(szFile, 1) == true)
		{
			m_dwFlags &= ~FLAG_MODIFIED;
			GetFileTime(&m_nFileTime);
			return true;
		}
		else
		{
		CString sText;
		sText.Format(138, m_sFileName.c_str());
		switch (((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Write Error", MB_ICONERROR | MB_ABORTRETRYIGNORE))
		{
		case IDABORT:
			return false;
		case IDIGNORE:
			return true;
		}
		}
	}
	return true;
}
