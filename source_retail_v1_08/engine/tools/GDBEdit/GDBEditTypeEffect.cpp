// The value type Effect. See GDBEditTypeEffect.h about the names.
#include "stdafx.h"
#include "GDBEdit.h"
#include "GDBEditTypeEffect.h"
#include "GDBEditTypeEffectView.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "ValidationCore.h"
#include "BaseFrame.h"
#include "AssetLibrarySource.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

#define EFFECT_NONE	L"<none>"

// {B7A9BCB1-6787-4619-90A0-CE4115EBECD6}
const GUID CGDBEditTypeEffect::s_TypeID = { 0xb7a9bcb1, 0x6787, 0x4619, { 0x90, 0xa0, 0xce, 0x41, 0x15, 0xeb, 0xec, 0xd6 } };

static SGDBEditTypeRegister s_RegisterType(TYPENAME_EFFECT, CGDBEditTypeEffect::Create);

CGDBEditType* CGDBEditTypeEffect::Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeEffect* pType = new CGDBEditTypeEffect;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->Init(szDefault, pSchemaData);
	return pType;
}

CGDBEditType* CGDBEditTypeEffect::Clone(CGDBEditRecord* pRecord)
{
	CGDBEditTypeEffect* pType = new CGDBEditTypeEffect;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->CGDBEditType::operator=((const CGDBEditAttrib&)*this);
	pType->SetParentRecord(pRecord);
	return pType;
}

const wchar_t* CGDBEditTypeEffect::GetValue(uint32 nValue)
{
	const wchar_t* szValue = CGDBEditAttrib::GetValue(nValue);
	if (LTStrIEquals(szValue, L""))
		return EFFECT_NONE;
	return szValue;
}

void CGDBEditTypeEffect::Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData)
{
	if (!szDefault[0])
	{
		CGDBEditType::Init(szDefault, pSchemaData);
		return;
	}
	CGDBEditSchemaAttribDataEffect::TEffects& aEffects = CGDBEditSchemaAttribDataEffect::s_aEffects;
	CGDBEditSchemaAttribDataEffect::TEffects::iterator it = std::find(aEffects.begin(), aEffects.end(), szDefault);
	if (it == aEffects.end())
	{
		CString sError;
		const wchar_t* szSchema = pSchemaData->m_pSchema->GetName();
		sError.Format(L"The attribute '%s' of schema '%s' contains an invalid default effect of '%s'.", pSchemaData->GetName(), szSchema, szDefault);
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sError, L"Invalid Schema Default Value", MB_ICONERROR);
		CGDBEditType::Init(EFFECT_NONE, pSchemaData);
	}
	else
		CGDBEditType::Init(it->c_str(), pSchemaData);
}

bool CGDBEditTypeEffect::SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix)
{
	CString sPath;
	if (szPrefix && szPrefix[0])
		sPath.Format(L"%s.%s", szPrefix, GetName());
	else
		sPath = GetName();
	HATTRIBUTECREATOR hAttribute;
	if (m_pAttribData->m_dwFlags & SCHEMA_ATTRIB_UNICODE)
	{
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_WString, eAttributeUsage_ClientFX, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		std::wstring sValue;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			sValue = CGDBEditAttrib::GetValue(i);
			if (LTStrIEquals(sValue.c_str(), EFFECT_NONE))
				pDatabaseMgr->SetWString(hAttribute, i, L"");
			else
				pDatabaseMgr->SetWString(hAttribute, i, sValue.c_str());
		}
	}
	else
	{
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_String, eAttributeUsage_ClientFX, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		std::string sValue;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			sValue = MPW2A(CGDBEditAttrib::GetValue(i));
			if (LTStrIEquals(sValue.c_str(), "<none>"))
				pDatabaseMgr->SetString(hAttribute, i, "");
			else
				pDatabaseMgr->SetString(hAttribute, i, sValue.c_str());
		}
	}
	if (phAttribute)
		*phAttribute = hAttribute;
	return true;
}

bool CGDBEditTypeEffect::SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix)
{
#line 187
	LTASSERT(pDatabaseMgr, "CGDBEditTypeEffect::SaveToOverride");
	LTASSERT(hDatabase, "CGDBEditTypeEffect::SaveToOverride");
	if (!pDatabaseMgr || !hDatabase)
		return false;
	if (!IsOverride())
		return false;
#line 195
	LTASSERT(GetEffectAttribData(), "CGDBEditTypeEffect::SaveToOverride");
	if (!GetEffectAttribData())
		return false;
	CString sName;
	GetPathName(sName, szPrefix);
	CString sPath(szParentPath);
	sPath += sName;
	HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_String, (const char*)MPW2A(TYPENAME_EFFECT),
		(const char*)MPW2A(m_pAttribData->GetData()), (const char*)MPW2A(m_pAttribData->GetHelpText()), true, GetEffectAttribData()->GetNumValues());
	if (!hAttribute)
		return false;
	for (uint32 i = 0; i < GetNumValues(); ++i)
	{
		if (!pDatabaseMgr->SetString(hAttribute, MPW2A(GetValue(i))))
			return false;
	}
	return true;
}

bool CGDBEditTypeEffect::SaveToDependency(CAssetLibrarySource& Library, uint32 nBuild, const wchar_t* szParentPath)
{
	CGDBEditRecord* pParent = m_pParentRecord;
	if (!pParent)
	{
#line 234
		LTASSERT(pParent, "Attribute has no parent!");
		return false;
	}
	std::wstring sRecord;
	theApp.m_GDBEditMgr.GetVirtualRecordPath(pParent, sRecord);
	for (uint32 i = 0; i < GetNumValues(); ++i)
	{
		if (!LTStrIEquals(GetValue(i), EFFECT_NONE))
			Library.AddDependency(MPW2A(sRecord.c_str()), MPW2A(GetValue(i)), "FX", NULL, NULL, 0);
	}
	return true;
}

bool CGDBEditTypeEffect::Validate(CValidationCore* pCore)
{
#line 254
	LTASSERT(pCore, "CGDBEditTypeEffect::Validate");

	bool bValid = true;
	for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
	{
		const wchar_t* szValue = GetValue(i);
		if (std::find(CGDBEditSchemaAttribDataEffect::s_aEffects.begin(), CGDBEditSchemaAttribDataEffect::s_aEffects.end(), szValue) == CGDBEditSchemaAttribDataEffect::s_aEffects.end())
		{
			wchar_t szText[600];
			LTSNPrintF(szText, LTARRAYSIZE(szText), L"Invalid effect '%s'", CGDBEditAttrib::GetValue(i));
			pCore->AddResult(1, L"Invalid Effect", szText, this, i);
			bValid = false;
		}
	}
	return bValid;
}

IGDBEditTypeView* CGDBEditTypeEffect::CreateView(CGDBEditListViewList* pList)
{
	CGDBEditTypeEffectView* pView = new CGDBEditTypeEffectView(this, pList);
	if (!pView)
		return NULL;
	pView->AddRef();
	m_aViews.push_back(pView);
	return pView;
}

const GUID& CGDBEditTypeEffect::GetTypeID() const
{
	return s_TypeID;
}
