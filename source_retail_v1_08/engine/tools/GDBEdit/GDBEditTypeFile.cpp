#include "stdafx.h"
#include "GDBEditTypeFile.h"
#include "GDBEditTypeFileView.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "GDBEdit.h"
#include "BaseFrame.h"
#include "ValidationCore.h"
#include "AssetLibrarySource.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

const GUID CGDBEditTypeFile::s_TypeID = { 0x832cdcce, 0xb974, 0x4800, { 0x87, 0x17, 0xb6, 0x7c, 0x68, 0x70, 0xe0, 0x10 } };
static SGDBEditTypeRegister s_RegisterFile(L"File", CGDBEditTypeFile::Create);

void CGDBEditTypeFile::MakeRelative(std::wstring& sPath)
{
	std::wstring sBase((const wchar_t*)theApp.m_sRuntimeDirSlash);
	if (LTSubStrIEquals(sPath.c_str(), sBase.c_str(), sBase.length()))
		sPath.erase(0, sBase.length());
}

void CGDBEditTypeFile::MakeAbsolute(std::wstring& sPath)
{
	if (!wcschr(sPath.c_str(), L':') && (sPath[0] != L'\\' || sPath[1] != L'\\'))
	{
		const wchar_t* szDirectory = theApp.m_sRuntimeDirSlash;
		sPath = szDirectory + sPath;
	}
}

void CGDBEditTypeFile::Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pData)
{
	if (*szDefault)
	{
		std::wstring sFile(szDefault);
		MakeAbsolute(sFile);
		DWORD dwAttributes = ::GetFileAttributes(sFile.c_str());
		bool bMissing = dwAttributes == INVALID_FILE_ATTRIBUTES;
		if (bMissing)
		{
			CString sMessage;
			const wchar_t* szSchema = pData->m_pSchema->GetName();
			sMessage.Format(L"The attribute '%s' of schema '%s' contains an invalid default filename of '%s'.",
				pData->GetName(), szSchema, szDefault);
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sMessage, L"Invalid Schema Default Value", MB_ICONERROR);
		}
	}
	CGDBEditType::Init(szDefault, pData);
}

bool CGDBEditTypeFile::Execute(const wchar_t* szFile)
{
	return (UINT_PTR)::ShellExecute(AfxGetMainWnd()->GetSafeHwnd(), NULL, szFile, NULL, NULL, SW_SHOWNORMAL) > 32;
}

bool CGDBEditTypeFile::ExecuteValue(uint32 nValue)
{
	std::wstring sValue(GetFile(nValue));
	if (!sValue.length() || !sValue[0])
		return false;
	MakeAbsolute(sValue);
	const wchar_t* szValue = sValue.c_str();
	return Execute(szValue);
}

const wchar_t* CGDBEditTypeFile::GetFile(uint32 nValue)
{
	return CGDBEditAttrib::GetValue(nValue);
}

bool CGDBEditTypeFile::SetFile(int nValue, const wchar_t* szValue)
{
	if ((int)m_Values.GetNumValues() <= nValue)
		return false;
	std::wstring sValue(szValue);
	MakeRelative(sValue);
	return CGDBEditType::SetValue(nValue, sValue.c_str());
}

bool CGDBEditTypeFile::AddValue(const wchar_t* szValue)
{
	std::wstring sValue(szValue);
	MakeRelative(sValue);
	return CGDBEditType::AddValue(sValue.c_str());
}

bool CGDBEditTypeFile::SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix)
{
#line 253
	LTASSERT(pDatabaseMgr, "CGDBEditTypeFile::SaveToOverride");
	LTASSERT(hDatabase, "CGDBEditTypeFile::SaveToOverride");
	if (!pDatabaseMgr || !hDatabase)
		return false;
	if (!IsOverride())
		return false;
#line 261
	LTASSERT(GetFileAttribData(), "CGDBEditTypeFile::SaveToOverride");
	if (!GetFileAttribData())
		return false;
	CString sName;
	GetPathName(sName, szPrefix);
	CString sPath(szParentPath);
	sPath += sName;
	HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_String, (const char*)MPW2A(L"File"),
		(const char*)MPW2A(m_pAttribData->GetData()), (const char*)MPW2A(m_pAttribData->GetHelpText()), true, GetFileAttribData()->GetNumValues());
	if (!hAttribute)
		return false;
	for (uint32 i = 0; i < GetNumValues(); ++i)
	{
		if (!pDatabaseMgr->SetString(hAttribute, MPW2A(GetFile(i))))
			return false;
	}
	return true;
}

bool CGDBEditTypeFile::SaveToDependency(CAssetLibrarySource& Library, uint32 nBuild, const wchar_t* szParentPath)
{
	CGDBEditRecord* pParent = m_pParentRecord;
#line 300
	LTASSERT(pParent, "Attribute has no parent!");
	if (!pParent)
		return false;
	std::wstring sPath;
	theApp.m_GDBEditMgr.GetVirtualRecordPath(pParent, sPath);
	for (uint32 i = 0; i < GetNumValues(); ++i)
	{
		const wchar_t* szFile = GetFile(i);
		if (szFile && *szFile)
			Library.AddDependency(MPW2A(sPath.c_str()), MPW2A(GetFile(i)), NULL, NULL, NULL, false);
	}
	return true;
}

bool CGDBEditTypeFile::Validate(CValidationCore* pCore)
{
#line 320
	LTASSERT(pCore, "CGDBEditTypeFile::Validate");
	bool bValid = true;
	for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
	{
		std::wstring sFile(GetFile(i));
		bool bInvalid = false;
		if (!sFile[0])
			continue;
		if (wcschr(sFile.c_str(), L':') || (sFile.c_str()[0] == L'\\' && sFile.c_str()[1] == L'\\'))
		{
			DWORD dwAttributes = ::GetFileAttributes(sFile.c_str());
			if (dwAttributes == INVALID_FILE_ATTRIBUTES || dwAttributes == FILE_ATTRIBUTE_DIRECTORY)
				bInvalid = true;
			wchar_t szMessage[600];
			LTSNPrintF(szMessage, LTARRAYSIZE(szMessage), L"The path '%s' is not a relative path.", GetFile(i));
			pCore->AddResult(0, L"Path Not Relative", szMessage, this, i);
		}
		else
		{
			MakeAbsolute(sFile);
			DWORD dwAttributes = ::GetFileAttributes(sFile.c_str());
			if (dwAttributes == INVALID_FILE_ATTRIBUTES || dwAttributes == FILE_ATTRIBUTE_DIRECTORY)
				bInvalid = true;
		}
		if (bInvalid)
		{
			wchar_t szMessage[600];
			LTSNPrintF(szMessage, LTARRAYSIZE(szMessage), L"The file '%s' is not a valid file.", GetFile(i));
			pCore->AddResult(1, L"Invalid Filename", szMessage, this, i);
			bValid = false;
		}
	}
	return bValid;
}

bool CGDBEditTypeFile::SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix)
{
	CString sPath;
	if (szPrefix && szPrefix[0])
		sPath.Format(L"%s.%s", szPrefix, GetName());
	else
		sPath = GetName();

	HATTRIBUTECREATOR hAttribute;
	if (m_pAttribData->m_dwFlags & SCHEMA_ATTRIB_UNICODE)
	{
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_WString, eAttributeUsage_Filename, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
			pDatabaseMgr->SetWString(hAttribute, i, GetFile(i));
	}
	else
	{
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_String, eAttributeUsage_Filename, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		std::string sValue;		// never used
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
			pDatabaseMgr->SetString(hAttribute, i, MPW2A(GetFile(i)));
	}
	if (phAttribute)
		*phAttribute = hAttribute;
	return true;
}

CGDBEditType* CGDBEditTypeFile::Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeFile* pType = new CGDBEditTypeFile;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->Init(szDefault, pSchemaData);
	return pType;
}

CGDBEditType* CGDBEditTypeFile::Clone(CGDBEditRecord* pRecord)
{
	CGDBEditTypeFile* pType = new CGDBEditTypeFile;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->CGDBEditType::operator=((const CGDBEditAttrib&)*this);
	pType->SetParentRecord(pRecord);
	return pType;
}

IGDBEditTypeView* CGDBEditTypeFile::CreateView(CGDBEditListViewList* pList)
{
	CGDBEditTypeFileView* pView = new CGDBEditTypeFileView(this, pList);
	if (!pView)
		return NULL;
	pView->AddRef();
	m_aViews.push_back(pView);
	return pView;
}

const GUID& CGDBEditTypeFile::GetTypeID() const { return s_TypeID; }
const wchar_t* CGDBEditTypeFile::GetDisplayTypeName() const { return L"File"; }
const wchar_t* CGDBEditTypeFile::GetClassTypeName() const { return L"File"; }
