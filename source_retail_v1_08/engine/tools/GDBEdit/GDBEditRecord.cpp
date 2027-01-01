// A record of the database. See GDBEditRecord.h about the names.
#include "stdafx.h"
#include "GDBEditRecord.h"
#include "GDBEditCategory.h"
#include "GDBEditSchema.h"
#include "GDBEditDoc.h"
#include "GDBEditMgr.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditTypeView.h"
#include "GDBEditListView.h"
#include "GDBEditSourceControl.h"
#include "ValidationCore.h"
#include "GDBEdit.h"
#include "BaseFrame.h"
#include "resource.h"
#include "UnicodeFileParse.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// (our name)
struct SReleaseRef
{
	void operator()(CGDBEditRef* pRef) const { if (pRef) pRef->Release(); }
};

CGDBEditRecord::CGDBEditRecord()
{
	m_dwFlags = 0;
	m_nFileTime = 0;
	m_pDocument = NULL;
	m_pParentRecord = NULL;
	m_pParent = NULL;
}

CGDBEditRecord::~CGDBEditRecord()
{
	Term();
}

CGDBEditRecord* CGDBEditRecord::CreateFromFile(const wchar_t* szFileName, CGDBEditCategory* pParent)
{
#line 65
	LTASSERT(pParent, "CGDBEditRecord::CreateFromFile");
	LTASSERT(pParent->GetSchema(), "CGDBEditRecord::CreateFromFile");

	CGDBEditSchema* pSchema = pParent->GetSchema();
	if (!pSchema)
		return NULL;

	CUnicodeFileParse_ReadOnly File;
	if (!File.Import(szFileName))
	{
		if (::GetLastError() == ERROR_INVALID_DATA)
		{
			CString sText;
			sText.Format(L"The following record file is not in Unicode format and cannot be parsed:\n\n%s", szFileName);
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Invalid Record File Format", MB_ICONERROR);
		}
		return NULL;
	}

	std::wstring sSchema;
	File.ReadString(L"Record", L"Schema", sSchema);
	std::wstring sName;
	File.ReadString(L"Record", L"Name", sName);
	std::wstring sComment;
	File.ReadString(L"Record", L"Comment", sComment);
	theApp.UnescapeText(sComment);
	std::wstring sCategory;
	File.ReadString(L"Record", L"VirtualRelativeCategory", sCategory);

	CGDBEditCategory* pCategory = theApp.m_GDBEditMgr.GetVirtualRelativeCategory(pParent, sCategory.c_str());
	for (uint32 i = 0; i < pCategory->m_aRecords.size(); ++i)
	{
		bool bLoaded = (LTStrIEquals(pCategory->m_aRecords[i]->GetFileName(), szFileName));
		if (bLoaded)
			return NULL;
	}

	const wchar_t* szSchema = pSchema->GetName();
	if (LTStrICmp(szSchema, sSchema.c_str()) != 0)
		return NULL;
	CGDBEditRecord* pRecord = pSchema->CloneRecordFromTemplate();
	if (!pRecord)
		return NULL;
#line 121
	LTASSERT(pRecord->m_pParent == NULL, "CGDBEditRecord::CreateFromFile");
	pRecord->m_sName = sName;
	pRecord->m_sComment = sComment;
	pRecord->m_pParent = pCategory;
	pRecord->m_pParent->AddRef();
	File.ReadString(L"Hierarchy", L"Record", pRecord->m_sParentRecord);
	pRecord->m_sFileName = szFileName;
	pRecord->GetFileTime(&pRecord->m_nFileTime);

	for (int i = (int)pRecord->m_aAttributes.size() - 1; i >= 0; --i)
	{
		wchar_t szSection[1024];
		LTSNPrintF(szSection, LTARRAYSIZE(szSection), L"Attrib.%s.%d", pRecord->m_aAttributes[i]->GetName(), pRecord->m_aAttributes[i]->GetBuild());
		bool bFound = File.IsSection(szSection);
		if (!bFound && pRecord->m_aAttributes[i]->GetBuild() == 0)
		{
			LTSNPrintF(szSection, LTARRAYSIZE(szSection), L"Attrib.%s", pRecord->m_aAttributes[i]->GetName());
			bFound = File.IsSection(szSection);
		}
		if (!bFound)
		{
			theApp.m_GDBEditMgr.AddNewAttribute(pRecord->m_aAttributes[i]);
			pRecord->m_aAttributes[i]->SetInherited(true, false);
			continue;
		}
		pRecord->m_aAttributes[i]->LoadFromFile(pRecord, NULL, &File, szSection);
	}
	return pRecord;
}

bool CGDBEditRecord::LoadFromFile()
{
	if (!m_sFileName[0])
		return false;
	CUnicodeFileParse_ReadOnly File;
	const wchar_t* szFileName = m_sFileName.c_str();
	bool bFailed = !File.Import(szFileName);
	if (bFailed)
		return false;
	m_dwFlags &= ~FLAG_MODIFIED;

	std::wstring sName;
	File.ReadString(L"Record", L"Name", sName);
	std::wstring sComment;
	File.ReadString(L"Record", L"Comment", sComment);
	theApp.UnescapeText(sComment);
	m_sName = sName;
	m_sComment = sComment;

	std::wstring sCategory;
	File.ReadString(L"Record", L"VirtualRelativeCategory", sCategory);
	CGDBEditCategory* pSystem = theApp.m_GDBEditMgr.GetCategoryForRecord(this);
	CGDBEditCategory* pCategory = theApp.m_GDBEditMgr.GetVirtualRelativeCategory(pSystem, sCategory.c_str());
	if (pCategory != m_pParent)
		theApp.m_GDBEditMgr.MoveRecordToCategory(pCategory, this, true);
	File.ReadString(L"Hierarchy", L"Record", m_sParentRecord);
	GetFileTime(&m_nFileTime);

	for (uint32 i = 0; i < m_aAttributes.size(); ++i)
		m_aAttributes[i]->LoadFromFile(this, NULL, &File);
	return true;
}

bool CGDBEditRecord::SaveToFile(const wchar_t* szUnused, bool bForce)
{
	if (!bForce && !(m_dwFlags & FLAG_MODIFIED))
		return true;
	CGDBEditCategory* pParent = m_pParent;
	CGDBEditCategory* pCategory = theApp.m_GDBEditMgr.GetSystemCategory(pParent);
	if (!pCategory)
		return false;
	if (!pCategory->GetFileName()[0])
		return false;

	wchar_t szDrive[_MAX_DRIVE];
	wchar_t szDir[1024];
	_wsplitpath(pCategory->GetFileName(), szDrive, szDir, NULL, NULL);
	if (m_sFileName.c_str()[0])
	{
		wchar_t szName[256];
		wchar_t szPath[1024];
		_wsplitpath(m_sFileName.c_str(), NULL, NULL, szName, NULL);
		_wmakepath(szPath, szDrive, szDir, szName, L"record");
		m_sFileName = szPath;
	}
	else
	{
		wchar_t szPath[1024];
		_wmakepath(szPath, szDrive, szDir, m_sName.c_str(), L"record");
		m_sFileName = szPath;
	}

	CUnicodeFileParse_ReadWrite File;
	File.WriteString(L"Record", L"Schema", GetParent()->GetSchema()->GetName());
	File.WriteString(L"Record", L"Name", m_sName.c_str());
	std::wstring sComment(m_sComment.c_str());
	theApp.EscapeText(sComment);
	File.WriteString(L"Record", L"Comment", sComment.c_str());
	std::wstring sCategory;
	theApp.m_GDBEditMgr.GetVirtualRelativeCategoryOffset(this, sCategory);
	File.WriteString(L"Record", L"VirtualRelativeCategory", sCategory.c_str());
	if (GetParentRecord())
	{
		std::wstring sParent;
		theApp.m_GDBEditMgr.GetVirtualRecordPath(GetParentRecord(), sParent);
		File.WriteString(L"Hierarchy", L"Record", sParent.c_str());
	}

	bool bResult = true;
	for (uint32 i = 0; i < m_aAttributes.size(); ++i)
	{
		bResult = m_aAttributes[i]->SaveToFile(&File, NULL);
		if (!bResult)
			break;
	}
	if (bResult == true)
	{
		if (theApp.m_GDBEditMgr.GetSourceControl().IsUnderSourceControl(this) && !theApp.m_GDBEditMgr.GetSourceControl().IsCheckedOutToThisUser(this) && !theApp.m_GDBEditMgr.GetSourceControl().CheckOutForEdit(this))
		{
			CString sText;
			sText.Format(L"Failed to check the following file out.  The file cannot be saved.\n\n%s", m_sFileName.c_str());
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Record Check Out Failed", MB_ICONERROR);
			return false;
		}
		bool bDone = false;
		while (!bDone)
		{
			const wchar_t* szFile = m_sFileName.c_str();
			bResult = File.Export(szFile, 1);
			if (bResult == true)
				break;
			CString sText;
			sText.Format(130, m_sFileName.c_str());
			switch (((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Write Error", MB_ICONERROR | MB_ABORTRETRYIGNORE))
			{
			case IDABORT:
				return false;
			case IDIGNORE:
				return true;
			}
		}
	}
	m_dwFlags &= ~FLAG_MODIFIED;
	GetFileTime(&m_nFileTime);
	return bResult;
}

HRECORDCREATOR CGDBEditRecord::SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HCATEGORYCREATOR hCategory)
{
	return pDatabaseMgr->CreateRecord(hCategory, MPW2A(m_sName.c_str()));
}

int CGDBEditRecord::OnAttributeChange(CGDBEditAttrib* pAttrib, uint32 nValue)
{
	Notify(0, pAttrib);
	return 0;
}

void CGDBEditRecord::NotifyChildren(uint32 nMsg, CGDBEditAttrib* pAttrib, uint32 n1, uint32 n2)
{
	for (uint32 i = 0; i < m_aChildren.size(); ++i)
	{
		if (m_aChildren[i])
			m_aChildren[i]->OnParentNotify(nMsg, this, pAttrib, n1, n2);
	}
}

void CGDBEditRecord::OnParentNotify(uint32 nMsg, CGDBEditRecord* pParent, CGDBEditAttrib* pAttrib, uint32 n1, uint32 n2)
{
	if (!pParent)
		return;
	if (!pAttrib)
		return;
	CGDBEditAttrib* pOwn = NULL;
	if (theApp.m_GDBEditMgr.FindSymmetricAttribute(pParent, pAttrib, this, &pOwn))
		pOwn->OnNotify(nMsg, (uint32)pParent, (uint32)pAttrib, n1, n2);
}

void CGDBEditRecord::Term()
{
	CloseDocument();
	std::for_each(m_aAttributes.begin(), m_aAttributes.end(), SReleaseRef());
	m_aAttributes.resize(0);

	if (m_pParentRecord)
	{
		TRecordList::iterator it = std::find(m_pParentRecord->m_aChildren.begin(), m_pParentRecord->m_aChildren.end(), this);
		if (it != m_pParentRecord->m_aChildren.end())
		{
			Release();
			m_pParentRecord->m_aChildren.erase(it);
		}
		m_pParentRecord->Release();
		m_pParentRecord = NULL;
	}

	for (uint32 i = 0; i < m_aChildren.size(); ++i)
	{
		m_aChildren[i]->m_pParentRecord->Release();
		m_aChildren[i]->m_pParentRecord = NULL;
		m_aChildren[i]->Release();
		for (uint32 j = 0; j < m_aChildren[i]->m_aAttributes.size(); ++j)
			m_aChildren[i]->m_aAttributes[j]->SetInherited(false, false);
	}
	m_aChildren.resize(0);

	m_pParentRecord = NULL;
	m_pDocument = NULL;
	m_nFileTime = 0;
	m_sName.resize(0);
	m_sComment.resize(0);
	if (m_pParent)
	{
		m_pParent->Release();
		m_pParent = NULL;
	}
}

CGDBEditRecord* CGDBEditRecord::Clone()
{
	CGDBEditRecord* pRecord = new CGDBEditRecord;
	if (!pRecord)
		return NULL;
	pRecord->AddRef();
	*pRecord = *this;
	return pRecord;
}

CGDBEditRecord* CGDBEditRecord::CreateReference()
{
	CGDBEditRecord* pRecord = new CGDBEditRecord;
	if (!pRecord)
		return NULL;
	pRecord->AddRef();
	*pRecord = *this;
	pRecord->m_pParentRecord = this;
	AddRef();
	pRecord->AddRef();
	m_aChildren.push_back(pRecord);
	for (uint32 i = 0; i < pRecord->m_aAttributes.size(); ++i)
	{
		CGDBEditSchemaAttribData* pData = pRecord->m_aAttributes[i]->m_pAttribData;
		pRecord->m_aAttributes[i]->SetInherited(pData ? pData->IsInherit() : true, true);
	}
	return pRecord;
}

CGDBEditRecord& CGDBEditRecord::operator=(const CGDBEditRecord& Other)
{
	Term();
	m_sName = Other.m_sName;
	m_sComment = Other.m_sComment;
	m_pParent = Other.m_pParent;
	m_pParentRecord = Other.m_pParentRecord;
	m_pDocument = Other.m_pDocument;
	for (uint32 i = 0; i < Other.m_aAttributes.size(); ++i)
	{
		CGDBEditType* pAttrib = Other.m_aAttributes[i]->Clone(this);
		if (pAttrib)
			m_aAttributes.push_back(pAttrib);
	}
	if (m_pParent)
		m_pParent->AddRef();
	if (m_pParentRecord)
		m_pParentRecord->AddRef();
	return *this;
}

void CGDBEditRecord::CloseDocument()
{
	if (m_pDocument)
	{
		CGDBEditDoc* pDocument = m_pDocument;
		m_pDocument = NULL;
		if (pDocument->GetRecord() == this)
			pDocument->CloseRecord();
	}
}

void CGDBEditRecord::SetDocument(CGDBEditDoc* pDocument)
{
	CloseDocument();
	m_pDocument = pDocument;
}

void CGDBEditRecord::SetModified(bool bModified)
{
	if (bModified)
	{
		m_dwFlags |= FLAG_MODIFIED;
		theApp.m_GDBEditMgr.m_bModified = bModified;
	}
	else
		m_dwFlags &= ~FLAG_MODIFIED;
}

bool CGDBEditRecord::ReloadReferences()
{
	if (m_pParentRecord)
	{
		for (uint32 i = 0; i < m_aAttributes.size(); ++i)
		{
			if (m_aAttributes[i])
				m_aAttributes[i]->OnNotify(3, 0, 0, 0, 0);
		}
	}
	for (uint32 i = 0; i < m_aChildren.size(); ++i)
	{
		if (m_aChildren[i])
			m_aChildren[i]->ReloadReferences();
	}
	return true;
}

bool CGDBEditRecord::CreateViews(CGDBEditListView* pView)
{
	if (!pView)
		return false;
	::LockWindowUpdate(pView->m_hWnd);
	if (theApp.m_dwFlags & OPTION_ALL_BUILDS)
	{
		for (uint32 i = 0; i < m_aAttributes.size(); ++i)
		{
			IGDBEditTypeView* pTypeView = m_aAttributes[i]->CreateView(&pView->m_List);
			if (pTypeView)
				pView->m_List.AddItem(pTypeView);
		}
	}
	else
	{
		uint32 nBuild = theApp.m_GDBEditMgr.m_nBuild;
		for (uint32 i = 0; i < m_aAttributes.size(); ++i)
		{
			if (theApp.m_GDBEditMgr.IsAttributeAvailableForBuild(m_aAttributes[i], nBuild))
			{
				IGDBEditTypeView* pTypeView = m_aAttributes[i]->CreateView(&pView->m_List);
				if (pTypeView)
					pView->m_List.AddItem(pTypeView);
			}
		}
	}
	::LockWindowUpdate(NULL);
	return true;
}

bool CGDBEditRecord::DeleteViews(CGDBEditListView* pView)
{
	if (!pView)
		return false;
	::LockWindowUpdate(pView->m_hWnd);
	for (uint32 i = 0; i < m_aAttributes.size(); ++i)
	{
		IGDBEditTypeView* pTypeView = m_aAttributes[i]->FindView(&pView->m_List);
		if (pTypeView)
		{
			pView->m_List.RemoveView(pTypeView);
			m_aAttributes[i]->DeleteView(pTypeView);
		}
	}
	::LockWindowUpdate(NULL);
	return true;
}

bool CGDBEditRecord::UpdateView(CGDBEditListView* pView)
{
	uint32 nBuild = theApp.m_GDBEditMgr.m_nBuild;
	for (int i = (int)pView->m_List.m_AttribList.size() - 1; i >= 0; --i)
	{
		IGDBEditTypeView* pTypeView = pView->m_List.GetAttribute(i);
#line 712
		LTASSERT(pTypeView, "CGDBEditRecord::UpdateView");
		uint32 j;
		for (j = 0; j < m_aAttributes.size(); ++j)
		{
			if (m_aAttributes[j]->FindView(&pView->m_List) == pTypeView)
				break;
		}
		if (j == m_aAttributes.size())
		{
			pView->m_List.RemoveView(pTypeView);
			pTypeView->Release();
		}
		else if (!(theApp.m_dwFlags & OPTION_ALL_BUILDS) && !theApp.m_GDBEditMgr.IsAttributeAvailableForBuild(m_aAttributes[i], nBuild))
		{
			pView->m_List.RemoveView(pTypeView);
			m_aAttributes[j]->DeleteView(&pView->m_List);
		}
	}

	if (theApp.m_dwFlags & OPTION_ALL_BUILDS)
	{
		for (uint32 i = 0; i < m_aAttributes.size(); ++i)
		{
			if (!m_aAttributes[i]->FindView(&pView->m_List))
			{
				IGDBEditTypeView* pTypeView = m_aAttributes[i]->CreateView(&pView->m_List);
				if (pTypeView)
					pView->m_List.InsertItem(pTypeView, i);
			}
		}
	}
	else
	{
		uint32 nItem = 0;
		for (uint32 i = 0; i < m_aAttributes.size(); ++i)
		{
			if (theApp.m_GDBEditMgr.IsAttributeAvailableForBuild(m_aAttributes[i], nBuild))
			{
				if (!m_aAttributes[i]->FindView(&pView->m_List))
				{
					IGDBEditTypeView* pTypeView = m_aAttributes[i]->CreateView(&pView->m_List);
					if (pTypeView)
						pView->m_List.InsertItem(pTypeView, nItem);
				}
				++nItem;
			}
		}
	}

	for (uint32 i = 0; i < m_aAttributes.size(); ++i)
	{
		IGDBEditTypeView* pTypeView = m_aAttributes[i]->FindView(&pView->m_List);
		if (pTypeView)
		{
			pTypeView->OnNotify(pTypeView, 5, pView);
			pView->m_List.MeasureAttribute(pTypeView);
		}
	}
	return true;
}

bool CGDBEditRecord::Validate(CValidationCore* pCore)
{
	bool bResult = true;
	if (theApp.m_GDBEditMgr.GetSourceControl().IsCheckedOutForDelete(this))
		return true;
	for (uint32 i = 0; i < m_aAttributes.size(); ++i)
	{
		if (theApp.m_GDBEditMgr.IsAttributeAvailableForBuild(m_aAttributes[i], pCore->m_nBuild))
		{
			if (!m_aAttributes[i]->Validate(pCore))
				bResult = false;
		}
	}
	return bResult;
}

bool CGDBEditRecord::CheckOut()
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
		return true;
	if (!m_sFileName.c_str()[0])
		return true;
	ISourceControlProviderPtr pProvider = theApp.m_GDBEditMgr.GetSourceControl().GetProvider();
	if (pProvider)
	{
		try
		{
			VARIANT_BOOL bCheckedOut;
			pProvider->FileCheckedOutByThisUser(m_sFileName.c_str(), &bCheckedOut);
			if (!bCheckedOut)
			{
				if (!theApp.m_GDBEditMgr.GetSourceControl().CheckOutForEdit(this))
					return false;
				return true;
			}
			return true;
		}
		catch (_com_error& Error)
		{
			if (Error.Error() == E_SC_NOTMANAGED)
				return true;
			return false;
		}
	}
	return true;
}

bool CGDBEditRecord::IsUnderSourceControl()
{
	if (!(theApp.m_dwFlags & OPTION_SOURCE_CONTROL))
		return false;
	if (!m_sFileName.c_str()[0])
		return false;
	ISourceControlProviderPtr pProvider = theApp.m_GDBEditMgr.GetSourceControl().GetProvider();
	if (pProvider == NULL)
		return false;
	try
	{
		VARIANT_BOOL bExists;
		pProvider->ExistsLocalOnServer(m_sFileName.c_str(), &bExists);
		if (bExists == VARIANT_TRUE)
			return true;
		return false;
	}
	catch (_com_error&)
	{
		return false;
	}
}

bool CGDBEditRecord::SetName(const wchar_t* szName)
{
	if (theApp.m_dwFlags & OPTION_SOURCE_CONTROL)
	{
		if (!LTStrEquals(szName, m_sName.c_str()) && !CheckOut())
			return false;
	}
	SetModified(true);
	m_sName = szName;
	return true;
}

bool CGDBEditRecord::SetComment(const wchar_t* szComment)
{
	if (theApp.m_dwFlags & OPTION_SOURCE_CONTROL)
	{
		if (!LTStrEquals(szComment, m_sComment.c_str()) && !CheckOut())
			return false;
	}
	SetModified(true);
	m_sComment = szComment;
	return true;
}

bool CGDBEditRecord::SetParent(CGDBEditCategory* pParent, bool bNoCheckOut)
{
	if (!bNoCheckOut && (theApp.m_dwFlags & OPTION_SOURCE_CONTROL) && m_pParent != pParent)
	{
		if (!CheckOut())
			return false;
	}
	if (pParent)
		pParent->AddRef();
	SetModified(true);
	if (m_pParent)
		m_pParent->Release();
	m_pParent = pParent;
	if (m_pParent)
		m_pParent->AddRef();
	if (pParent)
		pParent->Release();
	return true;
}

bool CGDBEditRecord::AddAttribute(const wchar_t* szName, const wchar_t* szType, const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData)
{
	CGDBEditType* pAttrib = CGDEditTypeMgr::CreateType(szType, szDefault, pSchemaData, this);
	if (!pAttrib)
		return false;
	pAttrib->SetName(szName);
	m_aAttributes.push_back(pAttrib);
	return true;
}

bool CGDBEditRecord::InheritAttributes(CGDBEditRecord* pParent)
{
#line 498
	LTASSERT(pParent, "CGDBEditRecord::InheritAttributes");
	m_aAttributes.insert(m_aAttributes.begin(), pParent->m_aAttributes.begin(), pParent->m_aAttributes.end());
	for (uint32 i = 0; i < pParent->m_aAttributes.size(); ++i)
		pParent->m_aAttributes[i]->AddRef();
	return true;
}

bool CGDBEditRecord::AddChild(CGDBEditRecord* pRecord)
{
	if (std::find(m_aChildren.begin(), m_aChildren.end(), pRecord) == m_aChildren.end())
	{
		pRecord->AddRef();
		m_aChildren.push_back(pRecord);
	}
	return true;
}

bool CGDBEditRecord::RemoveChild(CGDBEditRecord* pRecord)
{
	TRecordList::iterator it = std::find(m_aChildren.begin(), m_aChildren.end(), pRecord);
	if (it == m_aChildren.end())
		return false;
	m_aChildren.erase(it);
	pRecord->m_pParentRecord = NULL;
	pRecord->Release();
	Release();
	return true;
}

bool CGDBEditRecord::ResolveParentRecord()
{
	if (!m_sParentRecord.empty())
	{
		m_pParentRecord = theApp.m_GDBEditMgr.FindRecord(m_sParentRecord.c_str(), NULL);
		if (!m_pParentRecord)
		{
			if (!theApp.m_bSilent)
			{
				std::wstring sPath;
				theApp.m_GDBEditMgr.GetRecordPath(this, sPath);
				CString sText;
				const wchar_t* szPath = sPath.c_str();
				const wchar_t* szParent = m_sParentRecord.c_str();
				sText.Format(L"The following record referencer cannot be found.  Would you like to disconnect the referencee from the referencer and use it as a stand alone record?\n\nReferencer: %s\n\nReferencee: %s", szParent, szPath);
				if (((CBaseFrame*)AfxGetMainWnd())->MessageBox(sText, L"Missing Referencer Record", MB_ICONERROR | MB_YESNO) == IDYES)
				{
					for (uint32 i = 0; i < m_aAttributes.size(); ++i)
						m_aAttributes[i]->SetInherited(false, false);
				}
			}
		}
		else
		{
			m_pParentRecord->AddRef();
			m_pParentRecord->AddChild(this);
			for (uint32 i = 0; i < m_aAttributes.size(); ++i)
			{
				if (m_aAttributes[i])
					m_aAttributes[i]->OnNotify(2, 0, 0, 0, 0);
			}
		}
	}
	if (m_sParentRecord.empty() && !m_pParentRecord)
	{
		for (uint32 i = 0; i < m_aAttributes.size(); ++i)
			m_aAttributes[i]->SetInherited(false, false);
	}
	m_sParentRecord.resize(0);
	return true;
}

void CGDBEditRecord::Notify(uint32 nMsg, CGDBEditAttrib* pAttrib)
{
	for (uint32 i = 0; i < m_aNotify.size(); ++i)
		m_aNotify[i].m_pFn(nMsg, pAttrib, m_aNotify[i].m_pUser);
}

bool CGDBEditRecord::AddNotify(NotifyFn pFn, void* pUser)
{
	SNotify Notify(pFn, pUser);
	if (std::find(m_aNotify.begin(), m_aNotify.end(), Notify) != m_aNotify.end())
		return false;
	m_aNotify.push_back(Notify);
	return true;
}

bool CGDBEditRecord::RemoveNotify(NotifyFn pFn, void* pUser)
{
	std::vector<SNotify>::iterator it = std::find(m_aNotify.begin(), m_aNotify.end(), SNotify(pFn, pUser));
	if (it == m_aNotify.end())
		return false;
	m_aNotify.erase(it);
	return true;
}
