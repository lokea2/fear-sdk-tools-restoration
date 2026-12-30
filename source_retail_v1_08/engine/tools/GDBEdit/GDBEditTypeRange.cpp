// The value type Float. See GDBEditTypeRange.h about the names.
#include "stdafx.h"
#include "GDBEditTypeRange.h"
#include "GDBEditTypeRangeView.h"
#include "ValidationCore.h"
#include <float.h>
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// {21966B34-701C-4B6B-B606-9A2FA85C9E43}
const GUID CGDBEditTypeRange::s_TypeID = { 0x21966b34, 0x701c, 0x4b6b, { 0xb6, 0x06, 0x9a, 0x2f, 0xa8, 0x5c, 0x9e, 0x43 } };

static SGDBEditTypeRegister s_RegisterType(TYPENAME_RANGE, CGDBEditTypeRange::Create);

CGDBEditType* CGDBEditTypeRange::Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeRange* pType = new CGDBEditTypeRange;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->Init(szDefault, pSchemaData);
	return pType;
}

LTVector2 CGDBEditTypeRange::GetRange(int nValue)
{
	if (nValue >= 0 && (int)m_Values.GetValueList().size() > nValue)
	{
		LTVector2 vRange;
		vRange.Init();
		swscanf(CGDBEditAttrib::GetValue(nValue), L"%f, %f", &vRange.x, &vRange.y);
		return vRange;
	}
	return static_cast<CGDBEditTypeRange*>(m_pDefault)->GetRange(0);
}

CGDBEditType* CGDBEditTypeRange::Clone(CGDBEditRecord* pRecord)
{
	CGDBEditTypeRange* pType = new CGDBEditTypeRange;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->CGDBEditType::operator=((const CGDBEditAttrib&)*this);
	pType->SetParentRecord(pRecord);
	return pType;
}

void CGDBEditTypeRange::Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData)
{
	float fLow = 0.0f;
	float fHigh = 0.0f;
	swscanf(szDefault, L"%f, %f", &fLow, &fHigh);

	CGDBEditSchemaAttribDataRange* pData = static_cast<CGDBEditSchemaAttribDataRange*>(pSchemaData);
	if (fLow < pData->GetMin() || fLow > pData->GetMax() || fHigh < pData->GetMin() || fHigh > pData->GetMax())
	{
		CString sText;
		const wchar_t* szSchema = pData->m_pSchema->GetName();
		sText.Format(L"The attribute '%s' of schema '%s' contains an invalid default range of '%f, %f'.",
			pData->GetName(), szSchema, fLow, fHigh);
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Invalid Schema Default Value", MB_ICONERROR);
	}
	fLow = max(pData->m_fMin, min(pData->m_fMax, fLow));
	fHigh = max(pData->m_fMin, min(pData->m_fMax, fHigh));
	wchar_t szValue[100];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%f, %f", fLow, fHigh);
	CGDBEditType::Init(szValue, pData);
}

bool CGDBEditTypeRange::SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix)
{
	CString sPath;
	if (szPrefix && szPrefix[0])
		sPath.Format(L"%s.%s", szPrefix, GetName());
	else
		sPath = GetName();
	HATTRIBUTECREATOR hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Vector2, eAttributeUsage_Default, GetValueArray().GetValueList().size());
	if (!hAttribute)
		return false;
	for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		pDatabaseMgr->SetVector2(hAttribute, i, GetRange(i));
	if (phAttribute)
		*phAttribute = hAttribute;
	return true;
}

bool CGDBEditTypeRange::SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix)
{
#line 165
	LTASSERT(pDatabaseMgr, "CGDBEditTypeRange::SaveToOverride");
	LTASSERT(hDatabase, "CGDBEditTypeRange::SaveToOverride");
	if (!pDatabaseMgr || !hDatabase)
		return false;
	if (!IsOverride())
		return false;
#line 173
	LTASSERT(GetRangeAttribData(), "CGDBEditTypeRange::SaveToOverride");
	if (!GetRangeAttribData())
		return false;
	CString sName;
	GetPathName(sName, szPrefix);
	CString sPath(szParentPath);
	sPath += sName;
	HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Vector2, (const char*)MPW2A(TYPENAME_RANGE),
		(const char*)MPW2A(m_pAttribData->GetData()), (const char*)MPW2A(m_pAttribData->GetHelpText()), true, GetRangeAttribData()->GetNumValues());
	if (!hAttribute)
		return false;
	for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		pDatabaseMgr->SetVector2(hAttribute, GetRange(i));
	return true;
}

IGDBEditTypeView* CGDBEditTypeRange::CreateView(CGDBEditListViewList* pList)
{
	CGDBEditTypeRangeView* pView = new CGDBEditTypeRangeView(this, pList);
	if (!pView)
		return NULL;
	pView->AddRef();
	m_aViews.push_back(pView);
	return pView;
}

bool CGDBEditTypeRange::Validate(CValidationCore* pCore)
{
#line 209
	LTASSERT(pCore, "CGDBEditTypeRange::Validate");

	bool bValid = true;
	for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
	{
		LTVector2 vRange = GetRange(i);
		if (vRange.x < GetRangeAttribData()->m_fMin || vRange.x > GetRangeAttribData()->m_fMax ||
			vRange.y < GetRangeAttribData()->m_fMin || vRange.y > GetRangeAttribData()->m_fMax)
		{
			wchar_t szText[600];
			LTSNPrintF(szText, LTARRAYSIZE(szText), L"The range (%f, %f) is not within the allowed range of (%f, %f).",
				vRange.x, vRange.y, GetRangeAttribData()->m_fMin, GetRangeAttribData()->m_fMax);
			pCore->AddResult(1, L"Invalid Range", szText, this, i);
			bValid = false;
		}
		else if (vRange.y < vRange.x)
		{
			wchar_t szText[600];
			LTSNPrintF(szText, LTARRAYSIZE(szText), L"The min value exceeds the max value. (%f, %f)", vRange.x, vRange.y);
			pCore->AddResult(1, L"Invalid Range", szText, this, i);
			bValid = false;
		}
	}
	return bValid;
}

void CGDBEditTypeRange::SetRange(int nValue, LTVector2 vRange)
{
	if ((int)m_Values.GetNumValues() > nValue)
	{
		wchar_t szValue[100];
		LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%f, %f", vRange.x, vRange.y);
		CGDBEditType::SetValue(nValue, szValue);
	}
}

const GUID& CGDBEditTypeRange::GetTypeID() const
{
	return s_TypeID;
}
