// The value type Integer. See GDBEditTypeTime.h about the names.
#include "stdafx.h"
#include "GDBEditTypeTime.h"
#include "GDBEditCategory.h"
#include "GDBEditTypeTimeView.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// {26EDA866-F69B-42C6-9915-69E61C1B0CF3}
const GUID CGDBEditTypeTime::s_TypeID = { 0x26eda866, 0xf69b, 0x42c6, { 0x99, 0x15, 0x69, 0xe6, 0x1c, 0x1b, 0x0c, 0xf3 } };

static SGDBEditTypeRegister s_RegisterType(TYPENAME_TIME, CGDBEditTypeTime::Create);

CGDBEditType* CGDBEditTypeTime::Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeTime* pType = new CGDBEditTypeTime;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->Init(szDefault, pSchemaData);
	return pType;
}

CGDBEditType* CGDBEditTypeTime::Clone(CGDBEditRecord* pRecord)
{
	CGDBEditTypeTime* pType = new CGDBEditTypeTime;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->CGDBEditType::operator=((const CGDBEditAttrib&)*this);
	pType->SetParentRecord(pRecord);
	return pType;
}

void CGDBEditTypeTime::Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData)
{
	int32 nValue = _wtoi(szDefault);
	CGDBEditSchemaAttribDataTime* pData = static_cast<CGDBEditSchemaAttribDataTime*>(pSchemaData);
	if (nValue < 0 && !pData->m_bAllowNegative)
	{
		CString sText;
		const wchar_t* szSchema = pData->m_pSchema->GetName();
		sText.Format(L"The attribute '%s' of schema '%s' contains an invalid default time of '%d'.", pData->GetName(), szSchema, nValue);
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Invalid Schema Default Value", MB_ICONERROR);
		nValue = 0;
	}

	wchar_t szValue[30];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%d", nValue);
	CGDBEditType::Init(szValue, pData);
}

bool CGDBEditTypeTime::SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix)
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
		pDatabaseMgr->SetInt32(hAttribute, i, GetTime(i));
	if (phAttribute)
		*phAttribute = hAttribute;
	return true;
}

bool CGDBEditTypeTime::SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix)
{
#line 167
	LTASSERT(pDatabaseMgr, "CGDBEditTypeTime::SaveToOverride");
	LTASSERT(hDatabase, "CGDBEditTypeTime::SaveToOverride");
	if (!pDatabaseMgr || !hDatabase)
		return false;
	if (!IsOverride())
		return false;
#line 175
	LTASSERT(GetTimeAttribData(), "CGDBEditTypeTime::SaveToOverride");
	if (!GetTimeAttribData())
		return false;
	CString sName;
	GetPathName(sName, szPrefix);
	CString sPath(szParentPath);
	sPath += sName;
	HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Int32, (const char*)MPW2A(TYPENAME_TIME),
		(const char*)MPW2A(m_pAttribData->GetData()), (const char*)MPW2A(m_pAttribData->GetHelpText()), true, GetTimeAttribData()->GetNumValues());
	if (!hAttribute)
		return false;
	for (uint32 i = 0; i < GetNumValues(); ++i)
	{
		if (!pDatabaseMgr->SetInt32(hAttribute, GetTime(i)))
			return false;
	}
	return true;
}

IGDBEditTypeView* CGDBEditTypeTime::CreateView(CGDBEditListViewList* pList)
{
	CGDBEditTypeTimeView* pView = new CGDBEditTypeTimeView(this, pList);
	if (!pView)
		return NULL;
	pView->AddRef();
	m_aViews.push_back(pView);
	return pView;
}

void CGDBEditTypeTime::SetTime(int nValue, int32 nTime)
{
	if ((int)m_Values.GetNumValues() > nValue)
	{
		wchar_t szValue[100];
		LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%d", nTime);
		CGDBEditType::SetValue(nValue, szValue);
	}
}

const GUID& CGDBEditTypeTime::GetTypeID() const
{
	return s_TypeID;
}
