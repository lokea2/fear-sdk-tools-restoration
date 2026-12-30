// The value type Memo. See GDBEditTypeMemo.h about the names.
#include "stdafx.h"
#include "GDBEditTypeMemo.h"
#include "GDBEditTypeMemoView.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "GDBEditMgr.h"
#include "GDBEdit.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// {7CB1AF07-D24D-4AA1-972C-51FD646EA9A4}
const GUID CGDBEditTypeMemo::s_TypeID = { 0x7cb1af07, 0xd24d, 0x4aa1, { 0x97, 0x2c, 0x51, 0xfd, 0x64, 0x6e, 0xa9, 0xa4 } };

static SGDBEditTypeRegister s_RegisterType(TYPENAME_MEMO, CGDBEditTypeMemo::Create);

CGDBEditType* CGDBEditTypeMemo::Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeMemo* pType = new CGDBEditTypeMemo;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->Init(szDefault, pSchemaData);
	return pType;
}

CGDBEditType* CGDBEditTypeMemo::Clone(CGDBEditRecord* pRecord)
{
	CGDBEditTypeMemo* pType = new CGDBEditTypeMemo;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->CGDBEditType::operator=((const CGDBEditAttrib&)*this);
	pType->SetParentRecord(pRecord);
	return pType;
}

bool CGDBEditTypeMemo::AddValue(const wchar_t* szValue)
{
	std::wstring sValue(szValue);
	theApp.EscapeText(sValue);
	return CGDBEditType::AddValue(sValue.c_str());
}

bool CGDBEditTypeMemo::SetValue(uint32 nValue, const wchar_t* szValue)
{
	std::wstring sValue(szValue);
	theApp.EscapeText(sValue);
	return CGDBEditType::SetValue(nValue, sValue.c_str());
}

bool CGDBEditTypeMemo::GetValue(int nValue, std::wstring& sValue)
{
	if (m_pParentRecord && m_pParentRecord->GetParentRecord() && IsInherited())
	{
		CGDBEditAttrib* pAttrib = NULL;
		if (!theApp.m_GDBEditMgr.FindSymmetricAttribute(m_pParentRecord, this, m_pParentRecord->GetParentRecord(), &pAttrib))
		{
			//Note: nothing is returned here (as in the original)
#line 273
			LTERROR("CGDBEditAttrib::GetValue");
		}
		else
		{
			CGDBEditTypeMemo* pMemo = static_cast<CGDBEditTypeMemo*>(pAttrib);
			if (nValue < 0 || pMemo->GetValueArray().GetValueList().size() <= (uint32)nValue)
				return static_cast<CGDBEditTypeMemo*>(pMemo->m_pDefault)->GetValue(0, sValue);
			return pMemo->GetValue(nValue, sValue);
		}
	}
	else if (nValue >= 0 && m_Values.GetValueList().size() > (uint32)nValue)
	{
		sValue = CGDBEditAttrib::GetValue(nValue);
		return theApp.UnescapeText(sValue);
	}
	else
		return static_cast<CGDBEditTypeMemo*>(m_pDefault)->GetValue(0, sValue);
}

bool CGDBEditTypeMemo::SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix)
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
		std::wstring sValue;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			GetValue(i, sValue);
			pDatabaseMgr->SetWString(hAttribute, i, sValue.c_str());
		}
	}
	else
	{
		hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_String, eAttributeUsage_Default, GetValueArray().GetValueList().size());
		if (!hAttribute)
			return false;
		std::wstring sValue;
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			GetValue(i, sValue);
			pDatabaseMgr->SetString(hAttribute, i, MPW2A(sValue.c_str()));
		}
	}
	if (phAttribute)
		*phAttribute = hAttribute;
	return true;
}

bool CGDBEditTypeMemo::SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix)
{
#line 180
	LTASSERT(pDatabaseMgr, "CGDBEditTypeMemo::SaveToOverride");
	LTASSERT(hDatabase, "CGDBEditTypeMemo::SaveToOverride");
	if (!pDatabaseMgr || !hDatabase)
		return false;
	if (!IsOverride())
		return false;
#line 188
	LTASSERT(GetMemoAttribData(), "CGDBEditTypeMemo::SaveToOverride");
	if (!GetMemoAttribData())
		return false;
	CString sName;
	GetPathName(sName, szPrefix);
	CString sPath(szParentPath);
	sPath += sName;
	HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_String, (const char*)MPW2A(TYPENAME_MEMO),
		(const char*)MPW2A(m_pAttribData->GetData()), (const char*)MPW2A(m_pAttribData->GetHelpText()), true, GetMemoAttribData()->GetNumValues());
	if (!hAttribute)
		return false;
	uint32 nMaxLength = GetMemoAttribData()->m_nMaxLength;
	bool bSet = pDatabaseMgr->SetStringMinMaxLengths(hAttribute, 0, nMaxLength);
	if (!bSet)
		return false;
	std::wstring sValue;
	for (uint32 i = 0; i < GetNumValues(); ++i)
	{
		GetValue(i, sValue);
		bool bFailed = !pDatabaseMgr->SetString(hAttribute, MPW2A(sValue.c_str()));
		if (bFailed)
			return false;
	}
	return true;
}

IGDBEditTypeView* CGDBEditTypeMemo::CreateView(CGDBEditListViewList* pList)
{
	CGDBEditTypeMemoView* pView = new CGDBEditTypeMemoView(this, pList);
	if (!pView)
		return NULL;
	pView->AddRef();
	m_aViews.push_back(pView);
	return pView;
}

const GUID& CGDBEditTypeMemo::GetTypeID() const
{
	return s_TypeID;
}
