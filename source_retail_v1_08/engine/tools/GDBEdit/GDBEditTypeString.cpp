// The value type String. See GDBEditTypeString.h about the names.
#include "stdafx.h"
#include "GDBEditTypeString.h"
#include "GDBEditTypeStringView.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// {4098F8BC-FCBC-4208-94F6-9EB5D30A8932}
const GUID CGDBEditTypeString::s_TypeID = { 0x4098f8bc, 0xfcbc, 0x4208, { 0x94, 0xf6, 0x9e, 0xb5, 0xd3, 0x0a, 0x89, 0x32 } };

static SGDBEditTypeRegister s_RegisterType(TYPENAME_STRING, CGDBEditTypeString::Create);

CGDBEditType* CGDBEditTypeString::Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeString* pType = new CGDBEditTypeString;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->Init(szDefault, pSchemaData);
	return pType;
}

CGDBEditType* CGDBEditTypeString::Clone(CGDBEditRecord* pRecord)
{
	CGDBEditTypeString* pType = new CGDBEditTypeString;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->CGDBEditType::operator=((const CGDBEditAttrib&)*this);
	pType->SetParentRecord(pRecord);
	return pType;
}

bool CGDBEditTypeString::SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix)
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

bool CGDBEditTypeString::SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix)
{
#line 152
	LTASSERT(pDatabaseMgr, "CGDBEditTypeString::SaveToOverride");
	LTASSERT(hDatabase, "CGDBEditTypeString::SaveToOverride");
	if (!pDatabaseMgr || !hDatabase)
		return false;
	if (!IsOverride())
		return false;
#line 160
	LTASSERT(GetStringAttribData(), "CGDBEditTypeString::SaveToOverride");
	if (!GetStringAttribData())
		return false;
	CString sName;
	GetPathName(sName, szPrefix);
	CString sPath(szParentPath);
	sPath += sName;
	HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_String, (const char*)MPW2A(TYPENAME_STRING),
		(const char*)MPW2A(m_pAttribData->GetData()), (const char*)MPW2A(m_pAttribData->GetHelpText()), true, GetStringAttribData()->GetNumValues());
	if (!hAttribute)
		return false;
	uint32 nMaxLength = GetStringAttribData()->m_nMaxLength;
	if (!pDatabaseMgr->SetStringMinMaxLengths(hAttribute, 0, nMaxLength))
		return false;
	for (uint32 i = 0; i < GetNumValues(); ++i)
	{
		if (!pDatabaseMgr->SetString(hAttribute, MPW2A(GetValue(i))))
			return false;
	}
	return true;
}

IGDBEditTypeView* CGDBEditTypeString::CreateView(CGDBEditListViewList* pList)
{
	CGDBEditTypeStringView* pView = new CGDBEditTypeStringView(this, pList);
	if (!pView)
		return NULL;
	pView->AddRef();
	m_aViews.push_back(pView);
	return pView;
}

const GUID& CGDBEditTypeString::GetTypeID() const
{
	return s_TypeID;
}
