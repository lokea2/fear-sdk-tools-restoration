// An attribute of a record. See GDBEditAttrib.h about the names.
#include "stdafx.h"
#include "GDBEditAttrib.h"
#include "GDBEditRecord.h"
#include "GDBEditMgr.h"
#include "GDBEditFindItem.h"
#include "BaseFrame.h"
#include "GDBEdit.h"
#include "UnicodeFileParse.h"
#include "ltstrutils.h"

// (our name)
struct SDeleteRef
{
	void operator()(CGDBEditRef* pRef) const { delete pRef; }
};

CGDBEditAttrib::CGDBEditAttrib()
{
	m_dwFlags = 0;
	m_pParentRecord = NULL;
	m_pParentAttrib = NULL;
	m_pDefault = NULL;
	m_bInherit = false;
	m_bLocked = false;
	m_bPlaceHolder = false;
	m_bTodo = false;
	m_bOverride = false;
	m_bModified = false;
}

CGDBEditAttrib::~CGDBEditAttrib()
{
	Term();
	if (m_pDefault)
	{
		if (m_pDefault != this)
			m_pDefault->Release();
		m_pDefault = NULL;
	}
}

void CGDBEditAttrib::Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData)
{
	::CoCreateGuid(&m_ID);
}

bool CGDBEditAttrib::SetModified(bool bModified)
{
	if (bModified == m_bModified || CheckOut())
	{
		m_bModified = bModified;
		return true;
	}
	return false;
}

bool CGDBEditAttrib::SetPlaceHolder(bool bSet)
{
	m_bPlaceHolder = bSet;
	return true;
}

bool CGDBEditAttrib::SetOverride(bool bSet)
{
	m_bOverride = bSet;
	return true;
}

bool CGDBEditAttrib::SetTodo(bool bSet)
{
	m_bTodo = bSet;
	return true;
}

bool CGDBEditAttrib::SetComment(const wchar_t* szComment)
{
	if (!CheckOut())
		return false;
	m_pParentRecord->SetModified(true);
	m_sComment = szComment;
	return true;
}

void CGDBEditAttrib::GetHelp(CGDBEditListViewList* pList, CString& sText)
{
	sText = m_pAttribData->GetHelpText();
	theApp.FormatHelpText(sText);
}

void CGDBEditAttrib::SetParentRecord(CGDBEditRecord* pRecord)
{
	if (pRecord)
		pRecord->AddRef();
	if (m_pParentRecord)
		m_pParentRecord->Release();
	m_pParentRecord = pRecord;
	if (m_pParentRecord)
		m_pParentRecord->AddRef();
	if (pRecord)
		pRecord->Release();
}

void CGDBEditAttrib::Term()
{
	m_sComment.resize(0);
	m_sLockUser.resize(0);
	m_Values.Clear();
	m_bInherit = false;
	m_bLocked = false;
	m_bPlaceHolder = false;
	m_bTodo = false;
	m_bOverride = false;
	std::for_each(m_aUnknown96.begin(), m_aUnknown96.end(), SDeleteRef());
	m_aUnknown96.resize(0);
	if (m_pParentRecord)
	{
		m_pParentRecord->Release();
		m_pParentRecord = NULL;
	}
	if (m_pParentAttrib)
		m_pParentAttrib = NULL;
}

CGDBEditAttrib& CGDBEditAttrib::operator=(const CGDBEditAttrib& Other)
{
	if (Other.m_pParentRecord)
		Other.m_pParentRecord->AddRef();
	if (Other.m_pParentAttrib)
		Other.m_pParentAttrib->AddRef();
	Term();
	m_pParentRecord = Other.m_pParentRecord;
	if (m_pParentRecord)
		m_pParentRecord->AddRef();
	if (Other.m_pParentRecord)
		Other.m_pParentRecord->Release();
	m_pParentAttrib = Other.m_pParentAttrib;
	if (Other.m_pParentAttrib)
		Other.m_pParentAttrib->Release();
	m_sName = Other.m_sName;
	m_sComment = Other.m_sComment;
	m_sLockUser = Other.m_sLockUser;
	m_nBuild = Other.m_nBuild;
	m_Values = Other.m_Values;
	m_ID = Other.m_ID;
	m_bInherit = Other.m_bInherit;
	m_bLocked = Other.m_bLocked;
	m_bPlaceHolder = Other.m_bPlaceHolder;
	m_bTodo = Other.m_bTodo;
	m_bOverride = Other.m_bOverride;
	SetDefaultRecord(Other.m_pDefault);
	return *this;
}

// "Outer.Inner.Name" for an attribute of a struct
void CGDBEditAttrib::SetSchemaData(CGDBEditSchemaAttribData* pSchemaData)
{
	pSchemaData->AddRef();
	if (m_pAttribData)
	{
		m_pAttribData->Release();
		m_pAttribData = NULL;
	}
	m_pAttribData = pSchemaData;
}

void CGDBEditAttrib::GetFullName(CString& sName, const wchar_t* szSeparator)
{
	uint32 nSeparator = LTStrLen(szSeparator);
	uint32 nLength = 0;
	CGDBEditAttrib* pParent = m_pParentAttrib;
	while (pParent)
	{
		nLength += LTStrLen(pParent->GetName()) + nSeparator;
		pParent = pParent->m_pParentAttrib;
	}
	sName.Preallocate(nLength + LTStrLen(GetName()) + 1);
	sName = GetName();
	pParent = m_pParentAttrib;
	while (pParent)
	{
		sName.Insert(0, szSeparator);
		sName.Insert(0, pParent->GetName());
		pParent = pParent->m_pParentAttrib;
	}
}

bool CGDBEditAttrib::LoadFromFile(CGDBEditRecord* pRecord, CGDBEditAttrib* pParent, CUnicodeFileParse_ReadOnly* pFile)
{
	CString sSection;
	GetSectionName(sSection, NULL);
	if (!pFile->IsSection(sSection))
		return false;
	return LoadFromFile(pRecord, pParent, pFile, sSection);
}

bool CGDBEditAttrib::LoadFromFile(CGDBEditRecord* pRecord, CGDBEditAttrib* pParent, CUnicodeFileParse_ReadOnly* pFile, const wchar_t* szSection)
{
	if (pRecord)
		pRecord->AddRef();
	Term();
#line 191
	LTASSERT(m_pParentRecord == NULL, "CGDBEditAttrib::LoadFromFile");
	m_pParentRecord = pRecord;
	if (m_pParentRecord)
		m_pParentRecord->AddRef();
	if (pRecord)
		pRecord->Release();
	m_pParentAttrib = pParent;

	std::wstring sValue;
	if (pFile->ReadString(szSection, L"Inherit", sValue))
		m_bInherit = LTStrIEquals(sValue.c_str(), L"True");
	if (pFile->ReadString(szSection, L"Override", sValue))
		m_bOverride = LTStrIEquals(sValue.c_str(), L"True");
	if (pFile->ReadString(szSection, L"PlaceHolder", sValue))
		m_bPlaceHolder = LTStrIEquals(sValue.c_str(), L"True");
	if (pFile->ReadString(szSection, L"Todo", sValue))
		m_bTodo = LTStrIEquals(sValue.c_str(), L"True");
	if (pFile->ReadString(szSection, L"Lock", sValue))
	{
		if (sValue[0] == 0)
			m_bLocked = false;
		else
		{
			m_bLocked = true;
			m_sLockUser = sValue;
		}
	}
	if (pFile->ReadString(szSection, L"Modified", sValue))
		m_bModified = LTStrIEquals(sValue.c_str(), L"True");
	if (pFile->ReadString(szSection, L"Comment", sValue))
	{
		m_sComment = sValue;
		theApp.UnescapeText(m_sComment);
	}
	uint32 nValue = 0;
	m_nBuild = m_pAttribData->GetBuild();
	wchar_t szKey[60];
	LTSNPrintF(szKey, LTARRAYSIZE(szKey), L"Value.%.4d", nValue);
	while (pFile->ReadString(szSection, szKey, sValue))
	{
		m_Values.SetValue(nValue, sValue.c_str());
		++nValue;
		LTSNPrintF(szKey, LTARRAYSIZE(szKey), L"Value.%.4d", nValue);
	}
	return true;
}

bool CGDBEditAttrib::SaveToFile(IUnicodeFileParse* pFile, const wchar_t* szPrefix)
{
	CString sSection;
	GetSectionName(sSection, szPrefix);
	pFile->WriteBoolean(sSection, L"Inherit", IsInherited());
	pFile->WriteBoolean(sSection, L"PlaceHolder", IsPlaceHolder());
	pFile->WriteBoolean(sSection, L"Todo", IsTodo());
	pFile->WriteBoolean(sSection, L"Modified", IsModified());
	pFile->WriteBoolean(sSection, L"Override", IsOverride());
	pFile->WriteString(sSection, L"Lock", GetLockUser());
	std::wstring sComment(GetComment());
	theApp.EscapeText(sComment);
	pFile->WriteString(sSection, L"Comment", sComment.c_str());
	for (uint32 nValue = 0; nValue < GetValueArray().GetNumValues(); ++nValue)
	{
		wchar_t szKey[60];
		LTSNPrintF(szKey, LTARRAYSIZE(szKey), L"Value.%.4d", nValue);
		pFile->WriteString(sSection, szKey, GetValue(nValue));
	}
	return true;
}

bool CGDBEditAttrib::AddValue(const wchar_t* szValue)
{
	if (m_pAttribData->m_nNumValues != -1)
		return false;
	theApp.m_GDBEditMgr.MarkAttributeAsModified(this);
	bool bResult = m_Values.AddValue(szValue);
	if (bResult)
	{
		CGDBEditRecord* pRecord = GetOwnerRecord();
		if (pRecord)
			pRecord->NotifyChildren(0, this, 0, 0);
	}
	return bResult;
}

bool CGDBEditAttrib::InsertValue(uint32 nValue, const wchar_t* szValue)
{
	if (m_pAttribData->m_nNumValues != -1)
		return false;
	theApp.m_GDBEditMgr.MarkAttributeAsModified(this);
	bool bResult = m_Values.InsertValue(nValue, szValue);
	if (bResult)
	{
		CGDBEditRecord* pRecord = GetOwnerRecord();
		if (pRecord)
			pRecord->NotifyChildren(0, this, 0, 0);
	}
	return bResult;
}

bool CGDBEditAttrib::SetValue(uint32 nValue, const wchar_t* szValue)
{
	if (nValue >= m_Values.GetNumValues())
		return false;
	if (m_pParentRecord && m_pParentRecord->GetParentRecord())
		SetInherited(false, false);
	m_Values.m_aValues[nValue] = szValue;
	if (m_pParentRecord)
		m_pParentRecord->OnAttributeChange(this, nValue);
	theApp.m_GDBEditMgr.MarkAttributeAsModified(this);
	CGDBEditRecord* pRecord = GetOwnerRecord();
	if (pRecord)
		pRecord->NotifyChildren(1, this, 0, 0);
	return true;
}

bool CGDBEditAttrib::DeleteValue(uint32 nValue)
{
	if (m_pAttribData->m_nNumValues != -1)
		return false;
	theApp.m_GDBEditMgr.MarkAttributeAsModified(this);
	return m_Values.DeleteValue(nValue);
}

bool CGDBEditAttrib::MoveValueUp(int nValue)
{
	if (nValue > 0 && (int)m_Values.m_aValues.size() > nValue)
	{
		std::wstring sValue(m_Values.m_aValues[nValue]);
		DeleteValue(nValue);
		InsertValue(nValue - 1, sValue.c_str());
		return true;
	}
	return false;
}

bool CGDBEditAttrib::MoveValueDown(int nValue)
{
	if (nValue >= 0 && (int)m_Values.m_aValues.size() - 1 > nValue)
	{
		std::wstring sValue(m_Values.m_aValues[nValue]);
		DeleteValue(nValue);
		InsertValue(nValue + 1, sValue.c_str());
		return true;
	}
	return false;
}

const wchar_t* CGDBEditAttrib::GetValue(uint32 nValue)
{
	if (m_pParentRecord && m_pParentRecord->GetParentRecord() && IsInherited())
	{
		CGDBEditAttrib* pAttrib = NULL;
		if (!theApp.m_GDBEditMgr.FindSymmetricAttribute(m_pParentRecord, this, m_pParentRecord->GetParentRecord(), &pAttrib))
		{
#line 430
			LTERROR("CGDBEditAttrib::GetValue");
			return NULL;
		}
		if (pAttrib->GetValueArray().GetValueList().size() > nValue)
			return pAttrib->GetValueArray().GetValueList()[nValue].c_str();
		return pAttrib->m_pDefault->GetValue(0);
	}
	if (m_Values.m_aValues.size() > nValue)
		return m_Values.m_aValues[nValue].c_str();
#line 445
	LTASSERT(m_pDefault != this, "CGDBEditAttrib::GetValue");
	return m_pDefault->GetValue(0);
}

bool CGDBEditAttrib::IsValueSet(uint32 nValue)
{
	if (m_pParentRecord && m_pParentRecord->GetParentRecord() && IsInherited())
	{
		CGDBEditAttrib* pAttrib = NULL;
		if (!theApp.m_GDBEditMgr.FindSymmetricAttribute(m_pParentRecord, this, m_pParentRecord->GetParentRecord(), &pAttrib))
		{
#line 461
			LTERROR("CGDBEditAttrib::IsValueSet");
			return false;
		}
		return pAttrib->IsValueSet(nValue);
	}
	if (nValue >= m_Values.GetNumValues())
		return false;
	return !m_Values.m_aValues[nValue].empty();
}

CGDBEditValueArray& CGDBEditAttrib::GetValueArray()
{
	if (!m_pParentRecord)
		return m_Values;
	int nIndex = m_pParentRecord->FindAttribute(this);
	if (nIndex == -1)
		return m_Values;
	if (m_pParentRecord && m_pParentRecord->GetParentRecord() && IsInherited())
		return m_pParentRecord->GetParentRecord()->m_aAttributes[nIndex]->GetValueArray();
	return m_Values;
}

CGDBEditRecord* CGDBEditAttrib::GetOwnerRecord()
{
	CGDBEditRecord* pRecord = GetParentRecord();
	if (pRecord)
		return pRecord;
	CGDBEditAttrib* pAttrib = GetParentAttrib();
	while (pAttrib && pAttrib->GetParentAttrib())
		pAttrib = pAttrib->GetParentAttrib();
	if (pAttrib)
		return pAttrib->GetOwnerRecord();
	return NULL;
}

bool CGDBEditAttrib::GetBuildRange(int& nFirst, int& nLast)
{
	CGDBEditAttrib* pParent = m_pParentAttrib;
	if (pParent)
		return pParent->GetChildBuildRange(this, nFirst, nLast);
	nFirst = m_nBuild;
	nLast = -1;
	int nIndex = m_pParentRecord->FindAttribute(this);
	if (nIndex == -1)
		return false;
	if (nIndex == 0)
	{
		if (m_pAttribData->m_dwFlags & SCHEMA_ATTRIB_DEFERRED)
			nLast = nFirst;
		else
			nLast = -1;
		return true;
	}
	CGDBEditAttrib* pPrev = m_pParentRecord->m_aAttributes[nIndex - 1];
	if (pPrev && LTStrIEquals(pPrev->GetName(), GetName()))
		nLast = pPrev->m_nBuild - 1;
	else
		nLast = -1;
	return true;
}

bool CGDBEditAttrib::GetChildBuildRange(CGDBEditAttrib* pAttrib, int& nFirst, int& nLast)
{
#line 564
	LTASSERT(pAttrib, "CGDBEditAttrib::GetChildBuildRange");
	if (!pAttrib)
		return false;
	nFirst = pAttrib->m_nBuild;
	nLast = -1;
	int nIndex = m_pParentRecord->FindAttribute(pAttrib);
	if (nIndex == -1)
		return false;
	if (nIndex == 0)
	{
		if (pAttrib->m_pAttribData->m_dwFlags & SCHEMA_ATTRIB_DEFERRED)
			nLast = nFirst;
		else
			nLast = -1;
		return true;
	}
	CGDBEditAttrib* pPrev = pAttrib->m_pParentRecord->m_aAttributes[nIndex - 1];
	if (pPrev && LTStrIEquals(pPrev->GetName(), pAttrib->GetName()))
		nLast = pPrev->m_nBuild - 1;
	else
		nLast = -1;
	return true;
}

void CGDBEditAttrib::SetParentAttrib(CGDBEditAttrib* pParent)
{
	if (pParent)
		m_pParentAttrib = pParent;
}

bool CGDBEditAttrib::IsDefaultValue(uint32 nValue)
{
	if (nValue >= m_Values.GetNumValues())
		return false;
	const wchar_t* szValue = GetValue(nValue);
	return LTStrIEquals(m_pDefault->GetValue(0), szValue);
}

bool CGDBEditAttrib::Find(const wchar_t* szText, uint32 dwFlags, GDBEditFindFn pFn, void* pUser)
{
	if (dwFlags & FIND_ATTRIBUTES)
	{
		if (theApp.m_GDBEditMgr.MatchText(GetName(), szText, dwFlags))
			pFn(CGDBEditFindItem(this, 0), pUser);
		if (dwFlags & FIND_COMMENTS)
		{
			if (theApp.m_GDBEditMgr.MatchText(GetComment(), szText, dwFlags))
				pFn(CGDBEditFindItem(this, 2), pUser);
		}
	}
	if (dwFlags & FIND_VALUES)
	{
		for (uint32 i = 0; i < GetValueArray().GetNumValues(); ++i)
		{
			if (theApp.m_GDBEditMgr.MatchText(GetValue(i), szText, dwFlags))
				pFn(CGDBEditFindItem(this, 1), pUser);
		}
	}
	return true;
}

bool CGDBEditAttrib::CheckOut()
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
		return true;
	if (!m_pParentRecord->GetFileName()[0])
		return true;
	ISourceControlProviderPtr pProvider = theApp.m_GDBEditMgr.GetSourceControl().GetProvider();
	if (pProvider)
	{
		try
		{
			VARIANT_BOOL bCheckedOut;
			pProvider->FileCheckedOutByThisUser(m_pParentRecord->GetFileName(), &bCheckedOut);
			if (!bCheckedOut)
			{
				VARIANT_BOOL bExists;
				pProvider->ExistsLocalOnServer(m_pParentRecord->GetFileName(), &bExists);
				if (bExists == VARIANT_TRUE)
				{
					if (!theApp.m_GDBEditMgr.GetSourceControl().CheckOutForEdit(m_pParentRecord))
						return false;
				}
			}
			else if (theApp.m_GDBEditMgr.GetSourceControl().GetCheckOut(m_pParentRecord) == CGDBEditSourceControl::CHECKOUT_DELETE)
			{
				std::wstring sPath;
				theApp.m_GDBEditMgr.GetRecordPath(m_pParentRecord, sPath);
				std::wstring sMessage;
				sMessage = L"The following record has been checked out for delete.  Any modifications made to this record will not be saved.\n\n";
				sMessage += sPath.c_str();
				sMessage += L"\n\nWould you like to check this record out for edit instead?";
				switch (((CBaseFrame*)AfxGetMainWnd())->MessageBox(sMessage.c_str(), L"Open For Edit", MB_YESNOCANCEL | MB_ICONQUESTION))
				{
				case IDCANCEL:
					return false;
				case IDYES:
					if (!theApp.m_GDBEditMgr.GetSourceControl().CheckOutForEdit(m_pParentRecord))
						return false;
					break;
				}
			}
		}
		catch (_com_error&)
		{
		}
	}
	return true;
}
