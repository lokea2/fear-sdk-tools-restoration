#include "stdafx.h"
#include "GDBEditTypeStringID.h"
#include "StringEditRuntime.h"
#include "GDBEditTypeStringIDView.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEdit.h"
#include "BaseFrame.h"
#include "ValidationCore.h"
#include "AssetLibrarySource.h"
#include "streamsim_fear.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

const GUID CGDBEditTypeStringID::s_TypeID = { 0x4383ce14, 0x1f34, 0x43a4, { 0x9f, 0x92, 0xd9, 0xf7, 0x1c, 0xd8, 0xed, 0x65 } };
static SGDBEditTypeRegister s_RegisterType(L"StringID", CGDBEditTypeStringID::Create);

const GUID& CGDBEditTypeStringID::GetTypeID() const { return s_TypeID; }
const wchar_t* CGDBEditTypeStringID::GetDisplayTypeName() const { return L"StringID"; }
const wchar_t* CGDBEditTypeStringID::GetClassTypeName() const { return L"StringID"; }

void CGDBEditTypeStringID::Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pData)
{
	m_nBuild = pData->m_nBuild;
	m_pAttribData = pData;
	pData->AddRef();
	if (szDefault && *szDefault)
	{
		if (m_pAttribData->m_nNumValues > 0)
		{
			for (int i = 0; i < m_pAttribData->m_nNumValues; ++i)
				m_Values.AddValue(szDefault);
		}
		else
			m_Values.AddValue(szDefault);
	}
	else
	{
		if (m_pAttribData->m_nNumValues > 0)
		{
			for (int i = 0; i < m_pAttribData->m_nNumValues; ++i)
				m_Values.AddValue(L"<none>");
		}
		else
			m_Values.AddValue(L"<none>");
	}
	CGDBEditAttrib::Init(szDefault, pData);
}

bool CGDBEditTypeStringID::Validate(CValidationCore* pCore)
{
	IStringEditMgr* pStringMgr = GetStringEditMgr();
	HSTRINGEDIT hDatabase = GetStringDatabase();
	if (!pStringMgr || !hDatabase)
		return false;

	bool bValid = true;
	for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
	{
		const wchar_t* szValue = GetValue(i);
		if (LTStrCmp(szValue, L"<none>"))
		{
			if (!pStringMgr->DoesIDExist(hDatabase, MPW2A(GetValue(i))))
			{
				CString sError;
				sError.Format(L"Invalid StringID '%s'", GetValue(i));
				pCore->AddResult(0, L"Invalid String ID", sError, this, i);
				bValid = false;
			}
		}
	}
	return bValid;
}
bool CGDBEditTypeStringID::SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix)
{
#line 192
	LTASSERT(pDatabaseMgr, "CGDBEditTypeStringID::SaveToOverride");
	LTASSERT(hDatabase, "CGDBEditTypeStringID::SaveToOverride");
	if (!pDatabaseMgr || !hDatabase)
		return false;
	if (!IsOverride())
		return false;
#line 200
	LTASSERT(GetStringIDAttribData(), "CGDBEditTypeStringID::SaveToOverride");
	if (!GetStringIDAttribData())
		return false;
	CString sName;
	GetPathName(sName, szPrefix);
	CString sPath(szParentPath);
	sPath += sName;
	HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_RecordLink, (const char*)MPW2A(L"StringID"),
		(const char*)MPW2A(m_pAttribData->GetData()), (const char*)MPW2A(m_pAttribData->GetHelpText()), true, GetStringIDAttribData()->GetNumValues());
	if (!hAttribute)
		return false;
	for (uint32 i = 0; i < GetNumValues(); ++i)
	{
		if (!pDatabaseMgr->SetString(hAttribute, MPW2A(GetValue(i))))
			return false;
	}
	return true;
}

bool CGDBEditTypeStringID::SaveToDependency(CAssetLibrarySource& Library, uint32 nBuild, const wchar_t* szParentPath)
{
	CGDBEditRecord* pParent = m_pParentRecord;
#line 239
	LTASSERT(pParent, "Attribute has no parent!");
	if (!pParent)
		return false;
	std::wstring sPath;
	theApp.m_GDBEditMgr.GetVirtualRecordPath(pParent, sPath);
	for (uint32 i = 0; i < GetNumValues(); ++i)
	{
		const wchar_t* szFile = GetValue(i);
		if (LTStrICmp(szFile, L"<none>"))
			Library.AddDependency(MPW2A(sPath.c_str()), MPW2A(GetValue(i)), MPW2A(L"StringID"), NULL, NULL, false);
	}
	return true;
}

CGDBEditType* CGDBEditTypeStringID::Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeStringID* pType = new CGDBEditTypeStringID;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->Init(szDefault, pSchemaData);
	return pType;
}

CGDBEditType* CGDBEditTypeStringID::Clone(CGDBEditRecord* pRecord)
{
	CGDBEditTypeStringID* pType = new CGDBEditTypeStringID;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->CGDBEditType::operator=((const CGDBEditAttrib&)*this);
	pType->SetParentRecord(pRecord);
	return pType;
}

bool CGDBEditTypeStringID::SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix)
{
	CString sPath;
	if (szPrefix && szPrefix[0])
		sPath.Format(L"%s.%s", szPrefix, GetName());
	else
		sPath = GetName();

	HATTRIBUTECREATOR hAttribute;
	if (m_pAttribData->m_dwFlags & SCHEMA_ATTRIB_UNICODE)
	{
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_WString, eAttributeUsage_Default, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
			pDatabaseMgr->SetWString(hAttribute, i, GetValue(i));
	}
	else
	{
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_String, eAttributeUsage_Default, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
			pDatabaseMgr->SetString(hAttribute, i, MPW2A(GetValue(i)));
	}
	if (phAttribute)
		*phAttribute = hAttribute;
	return true;
}

IGDBEditTypeView* CGDBEditTypeStringID::CreateView(CGDBEditListViewList* pList)
{
	CGDBEditTypeStringIDView* pView = new CGDBEditTypeStringIDView(this, pList);
	if (!pView)
		return NULL;
	pView->AddRef();
	m_aViews.push_back(pView);
	return pView;
}
