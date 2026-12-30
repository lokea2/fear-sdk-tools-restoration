// The value type Flags. See GDBEditTypeFlags.h about the names.
#include "stdafx.h"
#include "GDBEditTypeFlags.h"
#include "GDBEditTypeFlagsView.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "GDBEditCategory.h"
#include "GDBEditRecord.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// {690E13FE-697A-4D3F-A9B4-29BE6F21DECA}
const GUID CGDBEditTypeFlags::s_TypeID = { 0x690e13fe, 0x697a, 0x4d3f, { 0xa9, 0xb4, 0x29, 0xbe, 0x6f, 0x21, 0xde, 0xca } };

static SGDBEditTypeRegister s_RegisterType(TYPENAME_FLAGS, CGDBEditTypeFlags::Create);

CGDBEditType* CGDBEditTypeFlags::Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeFlags* pType = new CGDBEditTypeFlags;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->Init(szDefault, pSchemaData);
	return pType;
}

CGDBEditType* CGDBEditTypeFlags::Clone(CGDBEditRecord* pRecord)
{
	CGDBEditTypeFlags* pType = new CGDBEditTypeFlags;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->CGDBEditType::operator=((const CGDBEditAttrib&)*this);
	pType->SetParentRecord(pRecord);
	return pType;
}

void CGDBEditTypeFlags::Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData)
{
	if (!szDefault[0])
	{
		CGDBEditType::Init(L"0x00000000", pSchemaData);
		return;
	}
	uint32 nFlags = 0;
	swscanf(szDefault, L"0x%X", &nFlags);
	wchar_t szValue[30];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"0x%.8X", nFlags);
	CGDBEditType::Init(szValue, pSchemaData);
}

bool CGDBEditTypeFlags::SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix)
{
	CString sPath;
	if (szPrefix && szPrefix[0])
		sPath.Format(L"%s.%s", szPrefix, GetName());
	else
		sPath = GetName();
	HATTRIBUTECREATOR hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Int32, eAttributeUsage_Default, GetValueArray().GetValueList().size());
	if (!hAttribute)
		return false;
	for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		pDatabaseMgr->SetInt32(hAttribute, i, GetFlags(i));
	if (phAttribute)
		*phAttribute = hAttribute;
	return true;
}

bool CGDBEditTypeFlags::SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix)
{
#line 149
	LTASSERT(pDatabaseMgr, "CGDBEditTypeFlags::SaveToOverride");
	LTASSERT(hDatabase, "CGDBEditTypeFlags::SaveToOverride");
	if (!pDatabaseMgr || !hDatabase)
		return false;
	if (!IsOverride())
		return false;
#line 157
	LTASSERT(GetFlagsAttribData(), "CGDBEditTypeFlags::SaveToOverride");
	if (!GetFlagsAttribData())
		return false;
	CString sName;
	GetPathName(sName, szPrefix);
	CString sPath(szParentPath);
	sPath += sName;
	HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Int32, (const char*)MPW2A(TYPENAME_FLAGS),
		(const char*)MPW2A(m_pAttribData->GetData()), (const char*)MPW2A(m_pAttribData->GetHelpText()), true, GetFlagsAttribData()->GetNumValues());
	if (!hAttribute)
		return false;
	for (uint32 i = 0; i < GetNumValues(); ++i)
	{
		if (!pDatabaseMgr->SetInt32(hAttribute, GetFlags(i)))
			return false;
	}
	return true;
}

IGDBEditTypeView* CGDBEditTypeFlags::CreateView(CGDBEditListViewList* pList)
{
	CGDBEditTypeFlagsView* pView = new CGDBEditTypeFlagsView(this, pList);
	if (!pView)
		return NULL;
	pView->AddRef();
	m_aViews.push_back(pView);
	return pView;
}

void CGDBEditTypeFlags::SetFlags(int nValue, uint32 nFlags)
{
	if ((int)m_Values.GetNumValues() > nValue)
	{
		wchar_t szValue[30];
		LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"0x%.8X", nFlags);
		CGDBEditType::SetValue(nValue, szValue);
	}
}

const GUID& CGDBEditTypeFlags::GetTypeID() const
{
	return s_TypeID;
}
