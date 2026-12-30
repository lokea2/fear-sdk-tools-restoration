// The value type Enum. See GDBEditTypeEnum.h about the names.
#include "stdafx.h"
#include "GDBEdit.h"
#include "GDBEditTypeEnum.h"
#include "GDBEditCategory.h"
#include "UnicodeFileParse.h"
#include "GDBEditTypeEnumView.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "GDBEditMgr.h"
#include "ValidationCore.h"
#include "resourceextensions.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// {690BC00D-F604-4566-AAF1-F08B4C40DCDE}
const GUID CGDBEditTypeEnum::s_TypeID = { 0x690bc00d, 0xf604, 0x4566, { 0xaa, 0xf1, 0xf0, 0x8b, 0x4c, 0x40, 0xdc, 0xde } };

static SGDBEditTypeRegister s_RegisterType(TYPENAME_ENUM, CGDBEditTypeEnum::Create);

CGDBEditType* CGDBEditTypeEnum::Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeEnum* pType = new CGDBEditTypeEnum;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->Init(szDefault, pSchemaData);
	return pType;
}

CGDBEditType* CGDBEditTypeEnum::Clone(CGDBEditRecord* pRecord)
{
	CGDBEditTypeEnum* pType = new CGDBEditTypeEnum;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->CGDBEditType::operator=((const CGDBEditAttrib&)*this);
	pType->SetParentRecord(pRecord);
	return pType;
}

const wchar_t* CGDBEditTypeEnum::GetValue(int nValue)
{
	if (m_pParentRecord && m_pParentRecord->GetParentRecord() && IsInherited())
	{
		CGDBEditAttrib* pAttrib = NULL;
		if (!theApp.m_GDBEditMgr.FindSymmetricAttribute(m_pParentRecord, this, m_pParentRecord->GetParentRecord(), &pAttrib))
		{
#line 136
			LTERROR("CGDBEditAttrib::GetValue");
			return NULL;
		}
		if (nValue < 0 || (int)pAttrib->GetValueArray().GetValueList().size() <= nValue)
			return static_cast<CGDBEditTypeEnum*>(pAttrib->m_pDefault)->GetValue(0);
	}
	else if (nValue < 0 || (int)m_Values.GetValueList().size() <= nValue)
		return static_cast<CGDBEditTypeEnum*>(m_pDefault)->GetValue(0);
	return CGDBEditAttrib::GetValue(nValue);
}

bool CGDBEditTypeEnum::SetEnum(int nValue, const wchar_t* szValue)
{
	if ((int)m_Values.GetValueList().size() <= nValue)
		return false;
	return CGDBEditType::SetValue(nValue, szValue);
}

void CGDBEditTypeEnum::Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData)
{
	CGDBEditSchemaAttribDataEnum* pData = static_cast<CGDBEditSchemaAttribDataEnum*>(pSchemaData);
	CGDBEditSchemaAttribDataEnum::TValues& aValues = pData->m_aValues;
	CGDBEditSchemaAttribDataEnum::TValues::iterator it = std::find(aValues.begin(), aValues.end(), szDefault);
	if (it == aValues.end())
	{
		CString sError;
		if (!pData->m_pSchema)
			sError.Format(L"The attribute '%s' of a struct contains an invalid default enum of '%s'.", pData->GetName(), szDefault);
		else
		{
			const wchar_t* szSchema = pData->m_pSchema->GetName();
			sError.Format(L"The attribute '%s' of schema '%s' contains an invalid default enum of '%s'.",
				pData->GetName(), szSchema, szDefault);
		}
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sError, L"Invalid Schema Default Value", MB_ICONERROR);
		CGDBEditType::Init(aValues.size() == 0 ? L"" : aValues[0].c_str(), pData);
	}
	else
		CGDBEditType::Init(it->c_str(), pData);
}

bool CGDBEditTypeEnum::ValidateValue(const wchar_t* szValue)
{
	CGDBEditSchemaAttribDataEnum* pData = GetEnumAttribData();
	const wchar_t* szFind = szValue;
	return std::find(pData->m_aValues.begin(), pData->m_aValues.end(), szFind) != pData->m_aValues.end();
}

bool CGDBEditTypeEnum::SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix)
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
		std::string sValue;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
			pDatabaseMgr->SetString(hAttribute, i, MPW2A(GetValue(i)));
	}
	if (phAttribute)
		*phAttribute = hAttribute;
	return true;
}

bool CGDBEditTypeEnum::SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix)
{
#line 217
	LTASSERT(pDatabaseMgr, "CGDBEditTypeEnum::SaveToOverride");
	LTASSERT(hDatabase, "CGDBEditTypeEnum::SaveToOverride");
	if (!pDatabaseMgr || !hDatabase)
		return false;
	if (!IsOverride())
		return false;
#line 225
	LTASSERT(GetEnumAttribData(), "CGDBEditTypeEnum::SaveToOverride");
	if (!GetEnumAttribData())
		return false;
	CString sName;
	GetPathName(sName, szPrefix);
	CString sPath(szParentPath);
	sPath += sName;
	HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_String, (const char*)MPW2A(TYPENAME_ENUM),
		(const char*)MPW2A(m_pAttribData->GetData()), (const char*)MPW2A(m_pAttribData->GetHelpText()), true, GetEnumAttribData()->GetNumValues());
	if (!hAttribute)
		return false;
	for (uint32 i = 0; i < GetNumValues(); ++i)
	{
		if (!pDatabaseMgr->SetString(hAttribute, MPW2A(GetValue(i))))
			return false;
	}
	return true;
}

IGDBEditTypeView* CGDBEditTypeEnum::CreateView(CGDBEditListViewList* pList)
{
	CGDBEditTypeEnumView* pView = new CGDBEditTypeEnumView(this, pList);
	if (!pView)
		return NULL;
	pView->AddRef();
	m_aViews.push_back(pView);
	return pView;
}

bool CGDBEditTypeEnum::Validate(CValidationCore* pCore)
{
#line 263
	LTASSERT(pCore, "CGDBEditTypeEnum::Validate");

	bool bValid = true;
	for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
	{
		CGDBEditSchemaAttribDataEnum* pData = GetEnumAttribData();
		const wchar_t* szValue = GetValue(i);
		if (std::find(pData->m_aValues.begin(), pData->m_aValues.end(), szValue) == pData->m_aValues.end())
		{
			wchar_t szText[600];
			LTSNPrintF(szText, LTARRAYSIZE(szText), L"The value '%s' is not a valid enum", GetValue(i));
			pCore->AddResult(1, L"Invalid Enum", szText, this, i);
			bValid = false;
		}
	}
	return bValid;
}

const GUID& CGDBEditTypeEnum::GetTypeID() const
{
	return s_TypeID;
}
