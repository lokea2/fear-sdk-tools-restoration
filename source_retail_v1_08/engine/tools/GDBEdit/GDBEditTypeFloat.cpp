// The value type Float. See GDBEditTypeFloat.h about the names.
#include "stdafx.h"
#include "GDBEditTypeFloat.h"
#include "GDBEditTypeFloatView.h"
#include "ValidationCore.h"
#include <float.h>
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// {2A908B1E-2C3F-4D04-9FC5-BADF11AD5FF1}
const GUID CGDBEditTypeFloat::s_TypeID = { 0x2a908b1e, 0x2c3f, 0x4d04, { 0x9f, 0xc5, 0xba, 0xdf, 0x11, 0xad, 0x5f, 0xf1 } };

static SGDBEditTypeRegister s_RegisterType(TYPENAME_FLOAT, CGDBEditTypeFloat::Create);

CGDBEditType* CGDBEditTypeFloat::Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeFloat* pType = new CGDBEditTypeFloat;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->Init(szDefault, pSchemaData);
	return pType;
}

CGDBEditType* CGDBEditTypeFloat::Clone(CGDBEditRecord* pRecord)
{
	CGDBEditTypeFloat* pType = new CGDBEditTypeFloat;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->CGDBEditType::operator=((const CGDBEditAttrib&)*this);
	pType->SetParentRecord(pRecord);
	return pType;
}

void CGDBEditTypeFloat::Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData)
{
	float fValue = 0.0f;
	swscanf(szDefault, L"%f", &fValue);
	CGDBEditSchemaAttribDataFloat* pData = static_cast<CGDBEditSchemaAttribDataFloat*>(pSchemaData);
	if (fValue < pData->GetMin() || fValue > pData->GetMax())
	{
		CString sText;
		const wchar_t* szSchema = pData->m_pSchema->GetName();
		sText.Format(L"The attribute '%s' of schema '%s' contains an invalid default float of '%f'.", pData->GetName(), szSchema, fValue);
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Invalid Schema Default Value", MB_ICONERROR);
		fValue = max(pData->m_fMin, min(pData->m_fMax, fValue));
	}

	wchar_t szValue[30];
	LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%f", fValue);
	CGDBEditType::Init(szValue, pData);
}

bool CGDBEditTypeFloat::SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix)
{
	CString sPath;
	if (szPrefix && szPrefix[0])
		sPath.Format(L"%s.%s", szPrefix, GetName());
	else
		sPath = GetName();
	HATTRIBUTECREATOR hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Float, eAttributeUsage_Default, GetValueArray().GetValueList().size());
	if (!hAttribute)
		return false;
	for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		pDatabaseMgr->SetFloat(hAttribute, i, GetFloat(i));
	if (phAttribute)
		*phAttribute = hAttribute;
	return true;
}

bool CGDBEditTypeFloat::SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix)
{
#line 158
	LTASSERT(pDatabaseMgr, "CGDBEditTypeFloat::SaveToOverride");
	LTASSERT(hDatabase, "CGDBEditTypeFloat::SaveToOverride");
	if (!pDatabaseMgr || !hDatabase)
		return false;
	if (!IsOverride())
		return false;
#line 166
	LTASSERT(GetFloatAttribData(), "CGDBEditTypeFloat::SaveToOverride");
	if (!GetFloatAttribData())
		return false;
	CString sName;
	GetPathName(sName, szPrefix);
	CString sPath(szParentPath);
	sPath += sName;
	HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_Float, (const char*)MPW2A(TYPENAME_FLOAT),
		(const char*)MPW2A(m_pAttribData->GetData()), (const char*)MPW2A(m_pAttribData->GetHelpText()), true, GetFloatAttribData()->GetNumValues());
	if (!hAttribute)
		return false;
	float fMax = GetFloatAttribData()->m_fMax;
	float fMin = GetFloatAttribData()->m_fMin;
	if (!pDatabaseMgr->SetFloatMinMaxValues(hAttribute, fMin, fMax))
		return false;
	for (uint32 i = 0; i < GetNumValues(); ++i)
	{
		if (!pDatabaseMgr->SetFloat(hAttribute, GetFloat(i)))
			return false;
	}
	return true;
}

IGDBEditTypeView* CGDBEditTypeFloat::CreateView(CGDBEditListViewList* pList)
{
	CGDBEditTypeFloatView* pView = new CGDBEditTypeFloatView(this, pList);
	if (!pView)
		return NULL;
	pView->AddRef();
	m_aViews.push_back(pView);
	return pView;
}

bool CGDBEditTypeFloat::Validate(CValidationCore* pCore)
{
#line 207
	LTASSERT(pCore, "CGDBEditTypeFloat::Validate");

	bool bValid = true;
	for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
	{
		float fValue = GetFloat(i);
		if (fValue < GetFloatAttribData()->m_fMin || fValue > GetFloatAttribData()->m_fMax)
		{
			wchar_t szText[600];
			LTSNPrintF(szText, LTARRAYSIZE(szText), L"The value '%f' is not within the valid range of (%f, %f).",
				fValue, GetFloatAttribData()->m_fMin, GetFloatAttribData()->m_fMax);
			pCore->AddResult(1, L"Invalid Float", szText, this, i);
			bValid = false;
		}
	}
	return bValid;
}

void CGDBEditTypeFloat::SetFloat(int nValue, float fValue)
{
	if ((int)m_Values.GetNumValues() > nValue)
	{
		wchar_t szValue[30];
		LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%f", fValue);
		CGDBEditType::SetValue(nValue, szValue);
	}
}

const GUID& CGDBEditTypeFloat::GetTypeID() const
{
	return s_TypeID;
}
