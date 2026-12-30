// The value type Boolean. See GDBEditTypeBoolean.h about the names.
#include "stdafx.h"
#include "GDBEditTypeBoolean.h"
#include "GDBEditTypeBooleanView.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// {203B616F-6C6A-6D41-9FF7-42280E067800}
const GUID CGDBEditTypeBoolean::s_TypeID = { 0x203b616f, 0x6a6c, 0x416d, { 0x9f, 0xf7, 0x42, 0x28, 0x0e, 0x06, 0x78, 0x00 } };

static SGDBEditTypeRegister s_RegisterType(TYPENAME_BOOLEAN, CGDBEditTypeBoolean::Create);

CGDBEditType* CGDBEditTypeBoolean::Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeBoolean* pType = new CGDBEditTypeBoolean;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->Init(szDefault, pSchemaData);
	return pType;
}

bool CGDBEditTypeBoolean::GetBool(int nValue)
{
	if (nValue >= 0 && (int)m_Values.GetValueList().size() > nValue)
	{
		bool bValue = LTStrIEquals(CGDBEditAttrib::GetValue(nValue), L"True");
		return bValue;
	}
	return ((CGDBEditTypeBoolean*)m_pDefault)->GetBool(0);
}

CGDBEditType* CGDBEditTypeBoolean::Clone(CGDBEditRecord* pRecord)
{
	CGDBEditTypeBoolean* pType = new CGDBEditTypeBoolean;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->CGDBEditType::operator=((const CGDBEditAttrib&)*this);
	pType->SetParentRecord(pRecord);
	return pType;
}

void CGDBEditTypeBoolean::Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData)
{
	const wchar_t* szValue = szDefault;
	if (!szValue[0])
	{
		CGDBEditType::Init(L"True", pSchemaData);
		return;
	}
	if (LTStrIEquals(szValue, L"True"))
		CGDBEditType::Init(L"True", pSchemaData);
	else if (LTStrIEquals(szValue, L"False"))
		CGDBEditType::Init(L"False", pSchemaData);
	else
	{
		CString sText;
		const wchar_t* szSchema = pSchemaData->m_pSchema->GetName();
		sText.Format(L"The attribute '%s' of schema '%s' contains an invalid boolean default value of '%s'.", pSchemaData->GetName(), szSchema, szValue);
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Invalid Schema Default Value", MB_ICONERROR);
		CGDBEditType::Init(L"True", pSchemaData);
	}
	CGDBEditAttrib::Init(szValue, pSchemaData);
}

bool CGDBEditTypeBoolean::SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix)
{
	CString sPath;
	if (szPrefix && szPrefix[0])
		sPath.Format(L"%s.%s", szPrefix, GetName());
	else
		sPath = GetName();
	HATTRIBUTECREATOR hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Bool, eAttributeUsage_Default, GetValueArray().GetValueList().size());
	if (!hAttribute)
		return false;
	for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		pDatabaseMgr->SetBool(hAttribute, i, GetBool(i));
	if (phAttribute)
		*phAttribute = hAttribute;
	return true;
}

bool CGDBEditTypeBoolean::SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix)
{
#line 157
	LTASSERT(pDatabaseMgr, "CGDBEditTypeBoolean::SaveToOverride");
	LTASSERT(hDatabase, "CGDBEditTypeBoolean::SaveToOverride");
	if (!pDatabaseMgr || !hDatabase)
		return false;
	if (!IsOverride())
		return false;
#line 165
	LTASSERT(GetBooleanAttribData(), "CGDBEditTypeBoolean::SaveToOverride");
	if (!GetBooleanAttribData())
		return false;
	CString sName;
	GetPathName(sName, szPrefix);
	CString sPath(szParentPath);
	sPath += sName;
	HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Bool, (const char*)MPW2A(TYPENAME_BOOLEAN),
		(const char*)MPW2A(m_pAttribData->GetData()), (const char*)MPW2A(m_pAttribData->GetHelpText()), true, GetBooleanAttribData()->GetNumValues());
	if (!hAttribute)
		return false;
	for (uint32 i = 0; i < GetNumValues(); ++i)
	{
		if (!pDatabaseMgr->SetBool(hAttribute, GetBool(i)))
			return false;
	}
	return true;
}

IGDBEditTypeView* CGDBEditTypeBoolean::CreateView(CGDBEditListViewList* pList)
{
	CGDBEditTypeBooleanView* pView = new CGDBEditTypeBooleanView(this, pList);
	if (!pView)
		return NULL;
	pView->AddRef();
	m_aViews.push_back(pView);
	return pView;
}

const GUID& CGDBEditTypeBoolean::GetTypeID() const
{
	return s_TypeID;
}
