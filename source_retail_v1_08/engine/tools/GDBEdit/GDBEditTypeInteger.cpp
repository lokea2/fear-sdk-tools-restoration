// The value type Integer. See GDBEditTypeInteger.h about the names.
#include "stdafx.h"
#include "GDBEditTypeInteger.h"
#include "GDBEditTypeIntegerView.h"
#include "ValidationCore.h"
#include <limits.h>
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// {BC524DA6-FD15-4212-9376-5A71D806E9D0}
const GUID CGDBEditTypeInteger::s_TypeID = { 0xbc524da6, 0xfd15, 0x4212, { 0x93, 0x76, 0x5a, 0x71, 0xd8, 0x06, 0xe9, 0xd0 } };

static SGDBEditTypeRegister s_RegisterType(TYPENAME_INTEGER, CGDBEditTypeInteger::Create);

CGDBEditType* CGDBEditTypeInteger::Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeInteger* pType = new CGDBEditTypeInteger;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->Init(szDefault, pSchemaData);
	return pType;
}

int32 CGDBEditTypeInteger::GetInt(int nValue)
{
	if (nValue >= 0 && (int)m_Values.GetValueList().size() > nValue)
		return _wtoi(CGDBEditAttrib::GetValue(nValue));
	return static_cast<CGDBEditTypeInteger*>(m_pDefault)->GetInt(0);
}

CGDBEditType* CGDBEditTypeInteger::Clone(CGDBEditRecord* pRecord)
{
	CGDBEditTypeInteger* pType = new CGDBEditTypeInteger;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->CGDBEditType::operator=((const CGDBEditAttrib&)*this);
	pType->SetParentRecord(pRecord);
	return pType;
}

void CGDBEditTypeInteger::Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData)
{
	int32 nValue = _wtoi(szDefault);
	CGDBEditSchemaAttribDataInteger* pData = static_cast<CGDBEditSchemaAttribDataInteger*>(pSchemaData);
	if (nValue < pData->GetMin() || nValue > pData->GetMax())
	{
		CString sText;
		const wchar_t* szSchema = pData->m_pSchema->GetName();
		sText.Format(L"The attribute '%s' of schema '%s' contains an invalid default integer of '%d'.", pData->GetName(), szSchema, nValue);
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Invalid Schema Default Value", MB_ICONERROR);
		nValue = max(pData->GetMin(), min(pData->GetMax(), nValue));
	}

	wchar_t szValue[30];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%d", nValue);
	CGDBEditType::Init(szValue, pData);
}

bool CGDBEditTypeInteger::SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix)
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
		pDatabaseMgr->SetInt32(hAttribute, i, GetInt(i));
	if (phAttribute)
		*phAttribute = hAttribute;
	return true;
}

bool CGDBEditTypeInteger::SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix)
{
#line 159
	LTASSERT(pDatabaseMgr, "CGDBEditTypeInteger::SaveToOverride");
	LTASSERT(hDatabase, "CGDBEditTypeInteger::SaveToOverride");
	if (!pDatabaseMgr || !hDatabase)
		return false;
	if (!IsOverride())
		return false;
#line 167
	LTASSERT(GetIntegerAttribData(), "CGDBEditTypeInteger::SaveToOverride");
	if (!GetIntegerAttribData())
		return false;
	CString sName;
	GetPathName(sName, szPrefix);
	CString sPath(szParentPath);
	sPath += sName;
	HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Int32, (const char*)MPW2A(TYPENAME_INTEGER),
		(const char*)MPW2A(m_pAttribData->GetData()), (const char*)MPW2A(m_pAttribData->GetHelpText()), true, GetIntegerAttribData()->GetNumValues());
	if (!hAttribute)
		return false;
	int32 nMax = GetIntegerAttribData()->m_nMax;
	int32 nMin = GetIntegerAttribData()->m_nMin;
	if (!pDatabaseMgr->SetInt32MinMaxValues(hAttribute, nMin, nMax))
		return false;
	for (uint32 i = 0; i < GetNumValues(); ++i)
	{
		if (!pDatabaseMgr->SetInt32(hAttribute, GetInt(i)))
			return false;
	}
	return true;
}

IGDBEditTypeView* CGDBEditTypeInteger::CreateView(CGDBEditListViewList* pList)
{
	CGDBEditTypeIntegerView* pView = new CGDBEditTypeIntegerView(this, pList);
	if (!pView)
		return NULL;
	pView->AddRef();
	m_aViews.push_back(pView);
	return pView;
}

bool CGDBEditTypeInteger::Validate(CValidationCore* pCore)
{
#line 208
	LTASSERT(pCore, "CGDBEditTypeInteger::Validate");

	bool bValid = true;
	for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
	{
		int32 nValue = GetInt(i);
		if (nValue < GetIntegerAttribData()->m_nMin || nValue > GetIntegerAttribData()->m_nMax)
		{
			wchar_t szText[600];
			LTSNPrintF(szText, LTARRAYSIZE(szText), L"The value '%d' is not within the valid range of (%d, %d).",
				nValue, GetIntegerAttribData()->m_nMin, GetIntegerAttribData()->m_nMax);
			pCore->AddResult(1, L"Invalid Integer", szText, this, i);
			bValid = false;
		}
	}
	return bValid;
}

void CGDBEditTypeInteger::SetInt(int nValue, int32 nInt)
{
	if ((int)m_Values.GetNumValues() > nValue)
	{
		wchar_t szValue[30];
		LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%d", nInt);
		CGDBEditType::SetValue(nValue, szValue);
	}
}

const GUID& CGDBEditTypeInteger::GetTypeID() const
{
	return s_TypeID;
}
