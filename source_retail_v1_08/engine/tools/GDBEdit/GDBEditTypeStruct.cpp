// The value type Struct. See GDBEditTypeStruct.h about the names.
#include "stdafx.h"
#include "GDBEditTypeStruct.h"
#include "GDBEditTypeStructView.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditFindItem.h"
#include "GDBEditFind.h"
#include "ValidationCore.h"
#include "GDBEdit.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// {FE918B97-B0D2-4D9E-B5C2-140D73095F06}
const GUID CGDBEditTypeStruct::s_TypeID = { 0xfe918b97, 0xb0d2, 0x4d9e, { 0xb5, 0xc2, 0x14, 0x0d, 0x73, 0x09, 0x5f, 0x06 } };

static SGDBEditTypeRegister s_RegisterType(TYPENAME_STRUCT, CGDBEditTypeStruct::Create);

CGDBEditType* CGDBEditTypeStruct::Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeStruct* pType = new CGDBEditTypeStruct;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->Init(szDefault, pSchemaData);
	return pType;
}

CGDBEditTypeStruct::~CGDBEditTypeStruct()
{
	DeleteInherited();
	for (uint32 i = 0; i < m_aValues.size(); ++i)
	{
		for (uint32 j = 0; j < m_aValues[i]->size(); ++j)
			m_aValues[i]->at(j)->Release();
		delete m_aValues[i];
	}
}

void CGDBEditTypeStruct::Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData)
{
	if (!pSchemaData)
		return;
	CGDBEditStructFile* pStructFile = ((CGDBEditTypeStructData*)pSchemaData)->m_pStructFile;
	if (!pStructFile)
		return;
	int nValues = 1;
	if (pSchemaData->m_nNumValues > 0)
		nValues = pSchemaData->m_nNumValues;
	for (int i = 0; i < nValues; ++i)
	{
		TAttributeList* pList = new TAttributeList;
		GetAttributePointerList().push_back(pList);
		for (uint32 j = 0; j < pStructFile->m_aAttributes.size(); ++j)
		{
			pStructFile->m_aAttributes[j]->SetParentRecord(pStructFile);
			CGDBEditType* pAttrib = pStructFile->m_aAttributes[j]->Clone(m_pParentRecord);
			pList->push_back(pAttrib);
			pAttrib->SetParentAttrib(this);
		}
	}
	pStructFile->m_aStructs.push_back(this);
	CGDBEditType::Init(szDefault, pSchemaData);
}

CGDBEditType* CGDBEditTypeStruct::Clone(CGDBEditRecord* pRecord)
{
	CGDBEditTypeStruct* pType = new CGDBEditTypeStruct;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->CGDBEditType::operator=((const CGDBEditAttrib&)*this);
	for (uint32 i = 0; i < GetAttributePointerList().size(); ++i)
	{
		TAttributeList* pList = new TAttributeList;
		pType->m_aValues.push_back(pList);
		for (uint32 j = 0; j < GetAttributePointerList()[i]->size(); ++j)
		{
			CGDBEditType* pAttrib = GetAttributePointerList()[i]->at(j)->Clone(pRecord);
			pList->push_back(pAttrib);
			pAttrib->SetParentAttrib(pType);
		}
	}
	pType->SetParentRecord(pRecord);
	CGDBEditAttrib* pParent = NULL;
	if (m_pParentAttrib)
		theApp.m_GDBEditMgr.FindSymmetricAttribute(m_pParentRecord, m_pParentAttrib, pRecord, &pParent);
	pType->SetParentAttrib(pParent);
	if (GetStructAttribData())
	{
		CGDBEditStructFile* pStructFile = GetStructAttribData()->m_pStructFile;
		if (pStructFile)
			pStructFile->m_aStructs.push_back(pType);
	}
	return pType;
}

IGDBEditTypeView* CGDBEditTypeStruct::CreateView(CGDBEditListViewList* pList)
{
	CGDBEditTypeStructView* pView = new CGDBEditTypeStructView(this, pList);
	if (!pView)
		return NULL;
	pView->AddRef();
	m_aViews.push_back(pView);
	return pView;
}

bool CGDBEditTypeStruct::SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nBuild, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix)
{
	CString sPath;
	if (szPrefix && szPrefix[0])
		sPath.Format(L"%s.%s", szPrefix, GetName());
	else
		sPath = GetName();
	HATTRIBUTECREATOR hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_Struct, eAttributeUsage_Default, GetAttributePointerList().size());
	if (!hAttribute)
		return false;
	for (uint32 i = 0; i < GetAttributePointerList().size(); ++i)
	{
		CString sValue;
		sValue.Format(L"%s.%d", sPath, i);
		for (uint32 j = 0; j < GetAttributePointerList()[i]->size(); ++j)
		{
			CGDBEditType* pAttrib = GetAttributePointerList()[i]->at(j);
			if (theApp.m_GDBEditMgr.IsAttributeAvailableForBuild(pAttrib, nBuild))
			{
				if (!pAttrib->SaveToPacked(pDatabaseMgr, hRecord, nBuild, NULL, sValue))
					return false;
			}
		}
	}
	return true;
}

bool CGDBEditTypeStruct::SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix)
{
#line 225
	LTASSERT(pDatabaseMgr, "CGDBEditTypeStruct::SaveToOverride");
	LTASSERT(hDatabase, "CGDBEditTypeStruct::SaveToOverride");
	if (!pDatabaseMgr || !hDatabase)
		return false;
	if (!IsOverride())
		return false;
#line 233
	LTASSERT(GetStructAttribData(), "CGDBEditTypeStruct::SaveToOverride");
	if (!GetStructAttribData())
		return false;
	CString sName;
	GetPathName(sName, szPrefix);
	CString sPath(szParentPath);
	sPath += sName;
	for (uint32 i = 0; i < GetAttributePointerList().size(); ++i)
	{
		CString sValue;
		sValue.Format(L"%s.%d", sName, i);
		for (uint32 j = 0; j < GetAttributePointerList()[i]->size(); ++j)
		{
			CGDBEditType* pAttrib = GetAttributePointerList()[i]->at(j);
			if (!pAttrib)
				continue;
			if (pAttrib->IsOverride())
				pAttrib->SaveToOverride(pDatabaseMgr, hDatabase, szParentPath, sValue);
		}
	}
	return true;
}

bool CGDBEditTypeStruct::SaveToDependency(CAssetLibrarySource& Library, uint32 nBuild, const wchar_t* szParentPath)
{
	CString sPath;
	if (szParentPath && szParentPath[0])
		sPath.Format(L"%s.%s", szParentPath, GetName());
	else
		sPath = GetName();
	for (uint32 i = 0; i < GetAttributePointerList().size(); ++i)
	{
		CString sValue;
		sValue.Format(L"%s.%d", sPath, i);
		for (uint32 j = 0; j < GetAttributePointerList()[i]->size(); ++j)
		{
			CGDBEditType* pAttrib = GetAttributePointerList()[i]->at(j);
			if (theApp.m_GDBEditMgr.IsAttributeAvailableForBuild(pAttrib, nBuild))
			{
				if (!pAttrib->SaveToDependency(Library, nBuild, sValue))
					return false;
			}
		}
	}
	return true;
}

bool CGDBEditTypeStruct::LoadFromFile(CGDBEditRecord* pRecord, CGDBEditAttrib* pParent, CUnicodeFileParse_ReadOnly* pFile, const wchar_t* szSection)
{
	if (pRecord)
		pRecord->AddRef();
	Term();
#line 304
	LTASSERT(m_pParentRecord == NULL, "CGDBEditTypeStruct::LoadFromFile");
	m_pParentRecord = pRecord;
	if (pRecord)
	{
		pRecord->AddRef();
		pRecord->Release();
	}
	m_pParentAttrib = pParent;

	std::wstring sValue;
	if (pFile->ReadString(szSection, L"Override", sValue))
		m_bOverride = LTStrIEquals(sValue.c_str(), L"True");
	if (pFile->ReadString(szSection, L"PlaceHolder", sValue))
		m_bPlaceHolder = LTStrIEquals(sValue.c_str(), L"True");
	if (pFile->ReadString(szSection, L"Todo", sValue))
		m_bTodo = LTStrIEquals(sValue.c_str(), L"True");
	if (pFile->ReadString(szSection, L"Lock", sValue))
	{
		if (!sValue[0])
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
	m_nBuild = m_pAttribData->GetBuild();

	CString sKey;
	int nValue = 0;
	for (;;)
	{
		sKey.Format(L"%s.%d", szSection, nValue);
		if (!pFile->IsSection(sKey, true))
			break;
		if (nValue >= (int)GetAttributePointerList().size())
			AddValue(NULL);
		for (uint32 i = 0; i < GetAttributePointerList()[nValue]->size(); ++i)
		{
			sKey.Format(L"%s.%d.%s.%d", szSection, nValue, GetAttributePointerList()[nValue]->at(i)->GetName(), GetAttributePointerList()[nValue]->at(i)->GetBuild());
			if (!pFile->IsSection(sKey))
				sKey.Format(L"%s.%d.%s", szSection, nValue, GetAttributePointerList()[nValue]->at(i)->GetName());
			if (pFile->IsSection(sKey) == true)
				GetAttributePointerList()[nValue]->at(i)->LoadFromFile(pRecord, this, pFile, sKey);
		}
		++nValue;
	}
	int nLast = GetAttributePointerList().size() - 1;
	while (nLast >= nValue)
	{
		DeleteValue(nLast);
		--nLast;
	}
	if (pFile->ReadString(szSection, L"Inherit", sValue))
		m_bInherit = LTStrIEquals(sValue.c_str(), L"True");
	return true;
}

bool CGDBEditTypeStruct::SaveToFile(IUnicodeFileParse* pFile, const wchar_t* szPrefix)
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
	for (uint32 i = 0; i < GetAttributePointerList().size(); ++i)
	{
		CString sValue;
		sValue.Format(L"%s.%d", sSection, i);
		for (uint32 j = 0; j < GetAttributePointerList()[i]->size(); ++j)
			GetAttributePointerList()[i]->at(j)->SaveToFile(pFile, sValue);
	}
	return true;
}

void CGDBEditTypeStruct::RecreateViews()
{
	for (uint32 i = 0; i < m_aViews.size(); ++i)
	{
		CGDBEditTypeStructView* pView = (CGDBEditTypeStructView*)m_aViews[i];
		if (pView)
		{
			pView->DeleteViews();
			pView->CreateViews();
		}
	}
}

bool CGDBEditTypeStruct::AddValue(const wchar_t* szValue)
{
	if (!(theApp.m_dwFlags & OPTION_LOADING) && !CheckOut())
		return false;
	if (!GetStructAttribData())
		return false;
	CGDBEditStructFile* pStructFile = GetStructAttribData()->m_pStructFile;
	if (!pStructFile)
		return false;
	CGDBEditRecord* pRecord = GetOwnerRecord();
	TAttributeList* pList = new TAttributeList;
	GetAttributePointerList().push_back(pList);
	for (uint32 i = 0; i < pStructFile->m_aAttributes.size(); ++i)
	{
		CGDBEditType* pAttrib = pStructFile->m_aAttributes[i]->Clone(m_pParentRecord);
		pList->push_back(pAttrib);
		pAttrib->SetParentAttrib(this);
		if (pRecord && pRecord->GetParentRecord())
		{
			CGDBEditAttrib* pParent = NULL;
			if (theApp.m_GDBEditMgr.FindSymmetricAttribute(pRecord, pAttrib, pRecord->GetParentRecord(), &pParent) && pParent)
				pAttrib->SetInherited(pAttrib->m_pAttribData ? pAttrib->m_pAttribData->IsInherit() : true, true);
		}
	}
	if (!(theApp.m_dwFlags & OPTION_LOADING))
		m_pParentRecord->SetModified(true);
	if (pRecord)
		pRecord->NotifyChildren(0, this, 0, 0);
	return true;
}

bool CGDBEditTypeStruct::InsertAttributeList(int nValue, TAttributeList* pList)
{
	if (m_pAttribData->m_nNumValues != -1)
		return false;
	theApp.m_GDBEditMgr.MarkAttributeAsModified(this);
	GetAttributePointerList().insert(GetAttributePointerList().begin() + nValue, pList);
	CGDBEditRecord* pRecord = GetOwnerRecord();
	if (pRecord)
		pRecord->NotifyChildren(0, this, 0, 0);
	return true;
}

bool CGDBEditTypeStruct::DeleteValue(uint32 nValue)
{
	if (nValue >= GetAttributePointerList().size())
		return false;
	if (!(theApp.m_dwFlags & OPTION_LOADING) && !CheckOut())
		return false;
	TAttributeList* pList = GetAttributePointerList()[nValue];
	GetAttributePointerList().erase(GetAttributePointerList().begin() + nValue);
	for (uint32 i = 0; pList->size() > i; ++i)
		pList->at(i)->Release();
	delete pList;
	if (!(theApp.m_dwFlags & OPTION_LOADING))
		m_pParentRecord->SetModified(true);
	CGDBEditRecord* pRecord = GetOwnerRecord();
	if (pRecord)
		pRecord->NotifyChildren(1, this, 0, 0);
	return true;
}

#line 511
bool CGDBEditTypeStruct::SetValue(uint32 nValue, const wchar_t* szValue)
{
	LTERROR("CGDBEditTypeStruct::SetValue - Not Supported");
	return false;
}

#line 518
bool CGDBEditTypeStruct::InsertValue(uint32 nValue, const wchar_t* szValue)
{
	LTERROR("CGDBEditTypeStruct::InsertValue - Not Supported");
	return false;
}

bool CGDBEditTypeStruct::MoveValueUp(int nValue)
{
	if (nValue > 0 && (int)GetAttributePointerList().size() > nValue)
	{
		TAttributeList* pList = GetAttributePointerList()[nValue];
		GetAttributePointerList().erase(GetAttributePointerList().begin() + nValue);
		InsertAttributeList(nValue - 1, pList);
		RecreateViews();
		return true;
	}
	return false;
}

bool CGDBEditTypeStruct::MoveValueDown(int nValue)
{
	if (nValue >= 0 && (int)GetAttributePointerList().size() - 1 > nValue)
	{
		TAttributeList* pList = GetAttributePointerList()[nValue];
		GetAttributePointerList().erase(GetAttributePointerList().begin() + nValue);
		InsertAttributeList(nValue + 1, pList);
		RecreateViews();
		return true;
	}
	return false;
}

void CGDBEditTypeStruct::GetHelp(CGDBEditListViewList* pList, CString& sText)
{
#line 578
	LTASSERT(m_pAttribData, "CGDBEditTypeStruct::GetHelp");
	if (!m_pAttribData)
	{
		sText = L"";
		return;
	}
	CGDBEditTypeStructView* pView = (CGDBEditTypeStructView*)FindView(pList);
	if (!pView)
	{
		sText = m_pAttribData->GetHelpText();
		return;
	}
	int nValue = pView->GetSelected();
	int nChild = pView->GetSelectedChild();
	if (nValue < 0 || nChild < 0)
	{
		sText = m_pAttribData->GetHelpText();
		return;
	}
	CGDBEditType* pAttrib = NULL;
	if ((uint32)nValue < GetAttributePointerList().size() && (uint32)nChild < GetAttributePointerList()[nValue]->size())
		pAttrib = GetAttributePointerList()[nValue]->at(nChild);
	if (!pAttrib)
	{
		sText = m_pAttribData->GetHelpText();
		return;
	}
	CString sHelp;
	pAttrib->GetHelp(pList, sHelp);
	CString sStructHelp(m_pAttribData->GetHelpText());
	theApp.FormatHelpText(sStructHelp);
	theApp.FormatStructHtml(sText, sStructHelp, pAttrib->GetName(), sHelp, pAttrib->GetComment());
}

bool CGDBEditTypeStruct::Validate(CValidationCore* pCore)
{
	bool bResult = true;
	for (uint32 i = 0; i < GetAttributePointerList().size(); ++i)
	{
		for (uint32 j = 0; j < GetAttributePointerList()[i]->size(); ++j)
		{
			CGDBEditType* pAttrib = GetAttributePointerList()[i]->at(j);
			if (theApp.m_GDBEditMgr.IsAttributeAvailableForBuild(pAttrib, pCore->m_nBuild))
			{
				if (!pAttrib->Validate(pCore))
					bResult = false;
			}
		}
	}
	return bResult;
}

bool CGDBEditTypeStruct::Find(const wchar_t* szText, uint32 dwFlags, GDBEditFindFn pFn, void* pUser)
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
	for (uint32 i = 0; i < GetAttributePointerList().size(); ++i)
	{
		for (uint32 j = 0; j < GetAttributePointerList()[i]->size(); ++j)
			GetAttributePointerList()[i]->at(j)->Find(szText, dwFlags, pFn, pUser);
	}
	return true;
}

bool CGDBEditTypeStruct::DeferDeprecateAttribute(CGDBEditAttrib* pAttribChild, int nBuild)
{
	if (!pAttribChild)
	{
#line 726
		LTASSERT(pAttribChild, "CGDBEditTypeStruct::DeferDeprecateAttribute");
		return false;
	}
#line 730
	LTASSERT(!GetAttributePointerList().empty(), "CGDBEditTypeStruct::DeferDeprecateAttribute");
	if (GetAttributePointerList().empty())
		return false;
	CGDBEditTypeStructData* pStructData = GetStructAttribData();
	if (!pStructData)
		return false;
	CGDBEditStructFile* pStructFile = pStructData->m_pStructFile;
	if (!pStructFile)
		return false;
	for (uint32 i = 0; i < GetAttributePointerList()[0]->size(); ++i)
	{
		CGDBEditType* pAttrib = GetAttributePointerList()[0]->at(i);
		const wchar_t* szChild = pAttribChild->GetName();
		const wchar_t* szName = pAttrib->GetName();
		if (LTStrICmp(szName, szChild) == 0 && GetAttributePointerList()[0]->at(i)->m_nBuild == nBuild)
		{
			pStructFile->m_aAttribData[i]->m_dwFlags &= ~SCHEMA_ATTRIB_DEFERRED;
			return true;
		}
	}
	uint32 nIndex;
	if (!ComputeDeferAttributeLocation(pStructFile, pAttribChild->GetName(), nBuild, &nIndex))
		return false;
	CGDBEditType* pFileAttrib = NULL;
	for (uint32 i = 0; i < pStructFile->m_aAttributes.size(); ++i)
	{
		if (pStructFile->m_aAttributes[i]->IsSame(pAttribChild))
		{
			pFileAttrib = pStructFile->m_aAttributes[i];
			break;
		}
	}
	if (!pFileAttrib)
		return false;
	CGDBEditSourceControlFile* pFile = pStructFile;
	if (!pFile->CheckOut())
	{
		std::wstring sFile;
		pFile->GetFileName(sFile);
		CString sText;
		sText.Format(L"Failed to check out the following 'struct' file.  The deprecation operation will be aborted.\n\n%s", sFile.c_str());
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Check Out Failed", MB_ICONERROR);
		return false;
	}
	int nOld = pStructData->FindAttribute(pFileAttrib);
	CGDBEditRecord* pRecord = pFileAttrib->m_pParentRecord;
	CGDBEditType* pNew = pFileAttrib->Clone(pRecord);
	if (!pNew)
		return false;
	pNew->m_nBuild = nBuild;
	pStructFile->m_aAttributes.insert(pStructFile->m_aAttributes.begin() + nIndex, pNew);
	CGDBEditSchemaAttribData* pNewData = pStructFile->m_aAttribData[nOld]->Clone();
	pNewData->m_dwFlags &= ~SCHEMA_ATTRIB_DEFERRED;
	pNewData->m_nBuild = nBuild;
	pStructFile->m_aAttribData.insert(pStructFile->m_aAttribData.begin() + nIndex, pNewData);
	pNew->SetSchemaData(pNewData);
	pStructData->SynchronizeStructAttributes();
	pFile->SetModified(true);
	theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_ATTRIB_DEPRECATED, pFileAttrib);
	return true;
}

bool CGDBEditTypeStruct::DeferDeleteAttribute(CGDBEditAttrib* pAttribChild, int nBuild)
{
#line 840
	LTASSERT(pAttribChild, "CGDBEditTypeStruct::DeferDeleteAttribute");
	if (!pAttribChild)
		return false;
#line 844
	LTASSERT(!GetAttributePointerList().empty(), "CGDBEditTypeStruct::DeferDeleteAttribute");
	if (GetAttributePointerList().empty())
		return false;
	CGDBEditTypeStructData* pStructData = GetStructAttribData();
	if (!pStructData)
		return false;
	CGDBEditStructFile* pStructFile = pStructData->m_pStructFile;
	if (!pStructFile)
		return false;
	for (uint32 i = 0; i < GetAttributePointerList()[0]->size(); ++i)
	{
		CGDBEditType* pAttrib = GetAttributePointerList()[0]->at(i);
		const wchar_t* szChild = pAttribChild->GetName();
		const wchar_t* szName = pAttrib->GetName();
		if (LTStrICmp(szName, szChild) == 0 && GetAttributePointerList()[0]->at(i)->m_nBuild == nBuild)
		{
			pStructFile->m_aAttribData[i]->m_dwFlags |= SCHEMA_ATTRIB_DEFERRED;
			return true;
		}
	}
	uint32 nIndex;
	if (!ComputeDeferAttributeLocation(pStructFile, pAttribChild->GetName(), nBuild, &nIndex))
		return false;
	CGDBEditType* pFileAttrib = NULL;
	for (uint32 i = 0; i < pStructFile->m_aAttributes.size(); ++i)
	{
		if (pStructFile->m_aAttributes[i]->IsSame(pAttribChild))
		{
			pFileAttrib = pStructFile->m_aAttributes[i];
			break;
		}
	}
	if (!pFileAttrib)
		return false;
	CGDBEditSourceControlFile* pFile = pStructFile;
	if (!pFile->CheckOut())
	{
		std::wstring sFile;
		pFile->GetFileName(sFile);
		CString sText;
		sText.Format(L"Failed to check out the following 'struct' file.  The deletion operation will be aborted.\n\n%s", sFile.c_str());
		((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Check Out Failed", MB_ICONERROR);
		return false;
	}
	int nOld = pStructData->FindAttribute(pFileAttrib);
	CGDBEditRecord* pRecord = pFileAttrib->m_pParentRecord;
	CGDBEditType* pNew = pFileAttrib->Clone(pRecord);
	if (!pNew)
		return false;
	pNew->m_nBuild = nBuild;
	pStructFile->m_aAttributes.insert(pStructFile->m_aAttributes.begin() + nIndex, pNew);
	pNew->SetParentAttrib(this);
	CGDBEditSchemaAttribData* pNewData = pStructFile->m_aAttribData[nOld]->Clone();
	pNewData->m_dwFlags |= SCHEMA_ATTRIB_DEFERRED;
	pNewData->m_nBuild = nBuild;
	pStructFile->m_aAttribData.insert(pStructFile->m_aAttribData.begin() + nIndex, pNewData);
	pNew->SetSchemaData(pNewData);
	pStructData->SynchronizeStructAttributes();
	pFile->SetModified(true);
	theApp.m_GDBEditMgr.Notify(GDBEDIT_NOTIFY_ATTRIB_DELETE_DEFERRED, pFileAttrib);
	return true;
}

// The newest build comes first
bool CGDBEditTypeStruct::ComputeDeferAttributeLocation(CGDBEditStructFile* pStructFile, const wchar_t* szName, uint32 nBuild, uint32* piDeferIndex)
{
#line 953
	LTASSERT(piDeferIndex, "CGDBEditTypeStruct::ComputeDeferAttributeLocation");
	if (!piDeferIndex)
		return false;
#line 957
	LTASSERT(pStructFile, "CGDBEditTypeStruct::ComputeDeferAttributeLocation");
	if (!pStructFile)
		return false;
	uint32 i;
	for (i = 0; i < pStructFile->m_aAttributes.size(); ++i)
	{
		if (LTStrIEquals(pStructFile->m_aAttributes[i]->GetName(), szName))
			break;
	}
	for (; i < pStructFile->m_aAttributes.size(); ++i)
	{
		if (!LTStrIEquals(pStructFile->m_aAttributes[i]->GetName(), szName))
		{
			*piDeferIndex = i;
			return true;
		}
		if (nBuild > (uint32)pStructFile->m_aAttributes[i]->m_nBuild)
		{
			*piDeferIndex = i;
			return true;
		}
	}
	return false;
}

bool CGDBEditTypeStruct::GetChildBuildRange(CGDBEditAttrib* pAttrib, int& nFirst, int& nLast)
{
#line 990
	LTASSERT(pAttrib, "CGDBEditAttrib::GetChildBuildRange");
	if (!pAttrib)
		return false;
	nFirst = pAttrib->m_nBuild;
	nLast = -1;
	CGDBEditTypeStructData* pStructData = GetStructAttribData();
	if (!pStructData)
		return false;
	CGDBEditStructFile* pStructFile = pStructData->m_pStructFile;
	if (!pStructFile)
		return false;
	CGDBEditType* pFileAttrib = NULL;
	for (uint32 i = 0; i < pStructFile->m_aAttributes.size(); ++i)
	{
		if (pStructFile->m_aAttributes[i]->IsSame(pAttrib))
		{
			pFileAttrib = pStructFile->m_aAttributes[i];
			break;
		}
	}
	if (!pFileAttrib)
		return false;
	int nAttrib = pStructData->FindAttribute(pFileAttrib);
	if (nAttrib == -1)
		return false;
	if (nAttrib == 0)
	{
		if (pAttrib->m_pAttribData->m_dwFlags & SCHEMA_ATTRIB_DEFERRED)
			nLast = nFirst;
		else
			nLast = -1;
		return true;
	}
	CGDBEditType* pPrev = pStructData->m_pStructFile->m_aAttributes[nAttrib - 1];
	if (pPrev && LTStrIEquals(pPrev->GetName(), pAttrib->GetName()))
	{
		nLast = pPrev->m_nBuild - 1;
		return true;
	}
	nLast = -1;
	return true;
}

int CGDBEditTypeStruct::IsChildDeferred(CGDBEditAttrib* pChildAttrib)
{
#line 1048
	LTASSERT(pChildAttrib, "CGDBEditAttrib::IsChildDeferred");
	if (!pChildAttrib)
		return 0;
	CGDBEditTypeStructData* pStructData = GetStructAttribData();
	if (!pStructData)
		return 0;
	CGDBEditStructFile* pStructFile = pStructData->m_pStructFile;
	if (!pStructFile)
		return 0;
	CGDBEditType* pFileAttrib = NULL;
	for (uint32 i = 0; i < pStructFile->m_aAttributes.size(); ++i)
	{
		if (pStructFile->m_aAttributes[i]->IsSame(pChildAttrib))
		{
			pFileAttrib = pStructFile->m_aAttributes[i];
			break;
		}
	}
	if (!pFileAttrib)
		return 0;
	int nAttrib = pStructData->FindAttribute(pFileAttrib);
	if (nAttrib == -1)
		return 0;
	if (nAttrib == 0)
		return 0;
	CGDBEditType* pPrev = pStructData->m_pStructFile->m_aAttributes[nAttrib - 1];
	if (!pPrev)
		return 0;
	const wchar_t* szChild = pChildAttrib->GetName();
	const wchar_t* szPrev = pPrev->GetName();
	if (LTStrICmp(szPrev, szChild) == 0)
	{
		if (pPrev->m_pAttribData->IsDeferred())
			return 2;
		return 1;
	}
	return 0;
}

bool CGDBEditTypeStruct::EnumerateChildren(bool (*pFn)(CGDBEditAttrib* pAttrib, void* pUser), void* pUser)
{
	for (uint32 i = 0; i < GetAttributePointerList().size(); ++i)
	{
		for (uint32 j = 0; j < GetAttributePointerList()[i]->size(); ++j)
		{
			if (!pFn(GetAttributePointerList()[i]->at(j), pUser))
				return false;
			if (!GetAttributePointerList()[i]->at(j)->EnumerateChildren(pFn, pUser))
				return false;
		}
	}
	return true;
}

bool CGDBEditTypeStruct::IsOverride() const
{
	CGDBEditTypeStruct* pThis = (CGDBEditTypeStruct*)this;
	for (uint32 i = 0; i < pThis->GetAttributePointerList().size(); ++i)
	{
		TAttributeList* pList = pThis->GetAttributePointerList()[i];
		for (uint32 j = 0; j < pList->size(); ++j)
		{
			if (pList->at(j)->IsOverride())
				return true;
		}
	}
	return false;
}

void CGDBEditTypeStruct::SetParentRecord(CGDBEditRecord* pRecord)
{
	if (!pRecord)
		return;
	pRecord->AddRef();
	if (m_pParentRecord)
		m_pParentRecord->Release();
	m_pParentRecord = pRecord;
	for (uint32 i = 0; i < GetAttributePointerList().size(); ++i)
	{
		for (uint32 j = 0; j < GetAttributePointerList()[i]->size(); ++j)
			GetAttributePointerList()[i]->at(j)->SetParentRecord(pRecord);
	}
	if (m_pParentRecord)
		m_pParentRecord->AddRef();
	pRecord->Release();
}

int CGDBEditTypeStruct::FindChild(CGDBEditAttrib* pChild, int* pValue)
{
	TAttributePointerList& aList = GetAttributePointerList();
	for (int i = 0; i < (int)aList.size(); ++i)
	{
		for (int j = 0; j < (int)aList[i]->size(); ++j)
		{
			if (aList[i]->at(j) == pChild)
			{
				if (pValue)
					*pValue = i;
				return j;
			}
		}
	}
	for (int i = 0; i < (int)aList.size(); ++i)
	{
		for (int j = 0; j < (int)aList[i]->size(); ++j)
		{
			if (aList[i]->at(j)->IsSame(pChild))
			{
				if (pValue)
					*pValue = i;
				return j;
			}
		}
	}
	return -1;
}

CGDBEditAttrib* CGDBEditTypeStruct::GetChild(int nValue, int nChild)
{
	if ((int)GetAttributePointerList().size() <= nValue)
		return NULL;
	if ((int)GetAttributePointerList()[nValue]->size() <= nChild)
		return NULL;
	return GetAttributePointerList()[nValue]->at(nChild);
}

CGDBEditAttrib* CGDBEditTypeStruct::GetChildByID(int nValue, GUID id)
{
	if ((int)GetAttributePointerList().size() <= nValue)
		return NULL;
	for (uint32 i = 0; i < GetAttributePointerList()[nValue]->size(); ++i)
	{
		if (GetAttributePointerList()[nValue]->at(i)->GetID() == id)
			return GetAttributePointerList()[nValue]->at(i);
	}
	return NULL;
}

void CGDBEditTypeStruct::DeleteInherited()
{
	for (uint32 i = 0; i < m_aInherited.size(); ++i)
	{
		TAttributeList* pList = m_aInherited[i];
		if (!pList)
			continue;
		for (uint32 j = 0; j < pList->size(); ++j)
			pList->at(j)->Release();
		delete pList;
	}
	m_aInherited.clear();
}

// Fills the inherited list with as many values as the parent record has
void CGDBEditTypeStruct::CreateInherited(CGDBEditRecord* pRecord, uint32 nValues)
{
	uint32 nCount = min(m_aValues.size(), nValues);
	uint32 i;
	for (i = 0; i < nCount; ++i)
	{
		TAttributeList* pSource = m_aValues[i];
		if (!pSource)
			continue;
		TAttributeList* pList = new TAttributeList;
		m_aInherited.push_back(pList);
		for (uint32 j = 0; j < pSource->size(); ++j)
		{
			CGDBEditType* pAttrib = pSource->at(j);
			pAttrib->AddRef();
			pList->push_back(pAttrib);
		}
	}
	for (; i < nValues; ++i)
		AddValue(NULL);
	if (!(theApp.m_dwFlags & OPTION_LOADING))
		pRecord->SetModified(true);
}

void CGDBEditTypeStruct::UpdateInherited(CGDBEditRecord* pRecord, uint32 nValues)
{
	if (nValues == m_aInherited.size())
		return;
	if (nValues > m_aInherited.size())
	{
		uint32 nCount = min(m_aValues.size(), nValues);
		uint32 i;
		for (i = m_aInherited.size(); i < nCount; ++i)
		{
			TAttributeList* pSource = m_aValues[i];
			if (!pSource)
				continue;
			TAttributeList* pList = new TAttributeList;
			m_aInherited.push_back(pList);
			for (uint32 j = 0; j < pSource->size(); ++j)
			{
				CGDBEditType* pAttrib = pSource->at(j);
				pAttrib->AddRef();
				pList->push_back(pAttrib);
			}
		}
		for (; i < nValues; ++i)
			AddValue(NULL);
	}
	else
	{
		for (int i = m_aInherited.size() - 1; i >= (int)nValues; --i)
		{
			TAttributeList* pList = m_aInherited[i];
			if (!pList)
				continue;
			for (uint32 j = 0; j < pList->size(); ++j)
				pList->at(j)->Release();
			delete pList;
			m_aInherited.erase(m_aInherited.begin() + i);
		}
	}
	if (!(theApp.m_dwFlags & OPTION_LOADING))
		pRecord->SetModified(true);
}

void CGDBEditTypeStruct::SetInherited(bool bInherit, bool bInit)
{
	m_bInherit = bInherit;
	DeleteInherited();
	if (m_bInherit && !(theApp.m_dwFlags & OPTION_LOADING))
	{
		CGDBEditRecord* pRecord = GetOwnerRecord();
		if (pRecord)
		{
			CGDBEditAttrib* pParent = NULL;
			if (theApp.m_GDBEditMgr.FindSymmetricAttribute(pRecord, this, pRecord->GetParentRecord(), &pParent) && pParent)
			{
				TAttributePointerList aList = ((CGDBEditTypeStruct*)pParent)->GetAttributePointerList();
				CreateInherited(pRecord, aList.size());
			}
		}
	}
	if (bInit)
	{
		for (uint32 i = 0; i < GetAttributePointerList().size(); ++i)
		{
			for (uint32 j = 0; j < GetAttributePointerList()[i]->size(); ++j)
			{
				CGDBEditType* pAttrib = GetAttributePointerList()[i]->at(j);
				if (!pAttrib)
					continue;
				pAttrib->SetInherited(pAttrib->m_pAttribData ? pAttrib->m_pAttribData->IsInherit() : true, true);
			}
		}
	}
}

void CGDBEditTypeStruct::OnNotify(uint32 n1, uint32 n2, uint32 n3, uint32 n4, uint32 n5)
{
	switch ((int)n1)
	{
	case 3:
		if (IsInherited())
		{
			CGDBEditRecord* pRecord = GetOwnerRecord();
			if (pRecord)
			{
				CGDBEditAttrib* pParent = NULL;
				if (theApp.m_GDBEditMgr.FindSymmetricAttribute(pRecord, this, pRecord->GetParentRecord(), &pParent) && pParent)
				{
					TAttributePointerList aList = ((CGDBEditTypeStruct*)pParent)->GetAttributePointerList();
					CreateInherited(pRecord, aList.size());
				}
			}
		}
		break;
	case 0:
	case 1:
		if (IsInherited())
		{
			CGDBEditRecord* pRecord = GetOwnerRecord();
			if (pRecord)
			{
				CGDBEditAttrib* pParent = NULL;
				if (theApp.m_GDBEditMgr.FindSymmetricAttribute(pRecord, this, pRecord->GetParentRecord(), &pParent) && pParent)
				{
					TAttributePointerList aList = ((CGDBEditTypeStruct*)pParent)->GetAttributePointerList();
					UpdateInherited(pRecord, aList.size());
				}
			}
		}
		break;
	}
	for (uint32 i = 0; i < GetAttributePointerList().size(); ++i)
	{
		TAttributeList* pList = GetAttributePointerList()[i];
		if (!pList)
			continue;
		for (uint32 j = 0; j < pList->size(); ++j)
			pList->at(j)->OnNotify(n1, n2, n3, n4, n5);
	}
}

const GUID& CGDBEditTypeStruct::GetTypeID() const
{
	return s_TypeID;
}

bool CGDBEditStructFile::Reload()
{
	Term();
	LoadStruct(m_sStructFile.c_str());
	SynchronizeStructs();
	return true;
}
