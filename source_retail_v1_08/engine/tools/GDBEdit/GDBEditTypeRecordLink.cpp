#include "stdafx.h"
#include "GDBEditTypeRecordLink.h"
#include "GDBEditTypeRecordLinkView.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEdit.h"
#include "GDBEditCategory.h"
#include "BaseFrame.h"
#include "ValidationCore.h"
#include "AssetLibrarySource.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

const GUID CGDBEditTypeRecordLink::s_TypeID = { 0xb2797f2b, 0xde80, 0x4ee6, { 0xa3, 0x66, 0x07, 0x96, 0xb9, 0x91, 0x80, 0xf2 } };
static SGDBEditTypeRegister s_RegisterType(L"RecordLink", CGDBEditTypeRecordLink::Create);
static bool s_bNotify = false;	// OnDatabaseNotify is registered
static std::vector<CGDBEditTypeRecordLink*> s_aLinks;

CGDBEditTypeRecordLink::CGDBEditTypeRecordLink()
{
	s_aLinks.push_back(this);
	if (!s_bNotify)
	{
		theApp.m_GDBEditMgr.AddNotify(OnDatabaseNotify, NULL);
		s_bNotify = true;
	}
}

CGDBEditTypeRecordLink::~CGDBEditTypeRecordLink()
{
	std::vector<CGDBEditTypeRecordLink*>::iterator it = std::find(s_aLinks.begin(), s_aLinks.end(), this);
	if (it != s_aLinks.end())
		s_aLinks.erase(it);
}

const GUID& CGDBEditTypeRecordLink::GetTypeID() const { return s_TypeID; }
const wchar_t* CGDBEditTypeRecordLink::GetDisplayTypeName() const { return L"RecordLink"; }
const wchar_t* CGDBEditTypeRecordLink::GetClassTypeName() const { return L"RecordLink"; }

void CGDBEditTypeRecordLink::Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pData)
{
	if (szDefault && *szDefault)
		CGDBEditType::Init(szDefault, pData);
	else
		CGDBEditType::Init(L"<none>", pData);
}

const wchar_t* CGDBEditTypeRecordLink::GetValue(uint32 nValue)
{
	const wchar_t* szValue = CGDBEditAttrib::GetValue(nValue);
	if (!LTStrICmp(szValue, L""))
		return L"<none>";
	return szValue;
}

bool CGDBEditTypeRecordLink::SetValue(uint32 nValue, const wchar_t* szValue)
{
	return CGDBEditType::SetValue(nValue, szValue);
}

CGDBEditRecord* CGDBEditTypeRecordLink::GetValue(int nValue)
{
	if (m_pParentRecord && m_pParentRecord->GetParentRecord() && IsInherited())
	{
		CGDBEditAttrib* pAttrib = NULL;
		if (!theApp.m_GDBEditMgr.FindSymmetricAttribute(m_pParentRecord, this, m_pParentRecord->GetParentRecord(), &pAttrib))
		{
#line 142
			LTERROR("CGDBEditTypeRecordLink::GetValue");
			return NULL;
		}
		if (nValue < 0 || (int)pAttrib->GetValueArray().GetValueList().size() <= nValue)
			return static_cast<CGDBEditTypeRecordLink*>(pAttrib->m_pDefault)->GetValue((int)0);
	}
	else if (nValue < 0 || (int)m_Values.GetValueList().size() <= nValue)
		return static_cast<CGDBEditTypeRecordLink*>(m_pDefault)->GetValue((int)0);

	const wchar_t* szValue = CGDBEditAttrib::GetValue(nValue);
	if (!LTStrICmp(szValue, L"<none>"))
		return NULL;
	return theApp.m_GDBEditMgr.FindRecord(szValue, NULL);
}

void CGDBEditTypeRecordLink::GetRecordPath(int nValue, std::wstring& sPath)
{
	sPath = GetValue((uint32)nValue);
	const wchar_t* szPath = sPath.c_str();
	if (LTStrCmp(szPath, L"<none>"))
	{
		CGDBEditRecord* pRecord = GetValue(nValue);
		theApp.m_GDBEditMgr.GetRecordPath(pRecord, sPath);
	}
}

bool CGDBEditTypeRecordLink::SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nBuild, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix)
{
	CString sPath;
	if (szPrefix && *szPrefix)
		sPath.Format(L"%s.%s", szPrefix, GetName());
	else
		sPath = GetName();
	HATTRIBUTECREATOR hAttribute = pDatabaseMgr->CreateAttribute(hRecord, MPW2A(sPath), eAttributeType_RecordLink,
		eAttributeUsage_Default, GetValueArray().GetValueList().size());
	if (!hAttribute)
		return false;
	std::string sValue;
	for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
	{
		HRECORDCREATOR hLink = theApp.m_GDBEditMgr.GetPackedRecord(GetValue((int32)i));
		pDatabaseMgr->SetRecordLink(hAttribute, i, hLink);
	}
	if (phAttribute)
		*phAttribute = hAttribute;
	return true;
}

bool CGDBEditTypeRecordLink::Validate(CValidationCore* pCore)
{
#line 296
	LTASSERT(pCore, "CGDBEditTypeRecordLink::Validate");
	bool bValid = true;
	CGDBEditTypeRecordLinkData::TSchemas& aSchemas = GetRecordLinkAttribData()->GetSchemas();
	for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
	{
		CGDBEditRecord* pRecord = GetValue((int32)i);
		if (!pRecord || theApp.m_GDBEditMgr.GetSourceControl().IsCheckedOutForDelete(pRecord))
		{
			const wchar_t* szValue = CGDBEditAttrib::GetValue(i);
			if (!LTStrICmp(szValue, L"<none>"))
				continue;
			wchar_t szText[600];
			LTSNPrintF(szText, LTARRAYSIZE(szText), L"Invalid record '%s'", szValue);
			pCore->AddResult(1, L"Invalid Record Link", szText, this, i);
			bValid = false;
		}
		if (pRecord)
		{
			CGDBEditSchema* pSchema = NULL;
			if (pRecord->m_pParent)
				pSchema = pRecord->m_pParent->GetSchema();
			if (!pSchema)
			{
				wchar_t szText[600];
				LTSNPrintF(szText, LTARRAYSIZE(szText), L"Invalid record '%s'.  The record has an invalid parent category or schema.", CGDBEditAttrib::GetValue(i));
				pCore->AddResult(1, L"Invalid Record Link", szText, this, i);
				bValid = false;
			}
			uint32 nSchema;
			for (nSchema = 0; nSchema < aSchemas.size(); ++nSchema)
			{
				if (pSchema == aSchemas[nSchema])
					break;
			}
			if (nSchema == aSchemas.size())
			{
				wchar_t szText[600];
				LTSNPrintF(szText, LTARRAYSIZE(szText), L"Invalid record '%s'.  The record is of an invalid schema type.", CGDBEditAttrib::GetValue(i));
				pCore->AddResult(1, L"Invalid Record Link", szText, this, i);
				bValid = false;
			}
		}
	}
	return bValid;
}

// Our name: tells all links about the change
int CGDBEditTypeRecordLink::NotifyLinks(uint32 nMsg, void* pData)
{
	for (uint32 i = 0; i < s_aLinks.size(); ++i)
	{
		if (s_aLinks[i]->m_pParentRecord)
		{
			int nResult = s_aLinks[i]->OnRecordNotify(nMsg, pData);
			if (nResult)
				return nResult;
		}
	}
	return 0;
}

int CGDBEditTypeRecordLink::OnDatabaseNotify(uint32 nMsg, void* pData, void* pUser)
{
	switch (nMsg)
	{
	case GDBEDIT_NOTIFY_RECORD_DELETING:
	case GDBEDIT_NOTIFY_RECORD_DELETED:
	case GDBEDIT_NOTIFY_RECORD_MOVING:
	case GDBEDIT_NOTIFY_RECORD_MOVED:
	case GDBEDIT_NOTIFY_RECORD_RENAMED:
	case GDBEDIT_NOTIFY_RECORD_REFRESHED:
		{
			int nResult = NotifyLinks(nMsg, pData);
			if (nResult)
				return nResult;
		}
		break;
	}
	return 0;
}

bool CGDBEditTypeRecordLink::IsKeptValue(const wchar_t* szValue)
{
	TKeptValues::iterator it = std::find(m_aKeptValues.begin(), m_aKeptValues.end(), szValue);
	if (it == m_aKeptValues.end())
		return false;
	return true;
}

void CGDBEditTypeRecordLink::RemoveKeptValue(const wchar_t* szValue)
{
	TKeptValues::iterator it = std::find(m_aKeptValues.begin(), m_aKeptValues.end(), szValue);
	if (it != m_aKeptValues.end())
		m_aKeptValues.erase(it);
}

void CGDBEditTypeRecordLink::AddKeptValue(const wchar_t* szValue)
{
	if (!IsKeptValue(szValue))
		m_aKeptValues.push_back(CGDBEditNoCaseString(szValue));
}

int CGDBEditTypeRecordLink::OnRecordNotify(uint32 nMsg, void* pData)
{
	switch (nMsg)
	{
	case GDBEDIT_NOTIFY_RECORD_RENAMED:
		{
			CGDBEditMgr::SRenameRecord* pRename = (CGDBEditMgr::SRenameRecord*)pData;
			for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
			{
				const wchar_t* szPath = pRename->m_sOldPath.c_str();
				const wchar_t* szValue = GetValue(i);
				if (LTStrICmp(szValue, szPath) == 0)
					SetValue(i, pRename->m_sNewPath.c_str());
			}
		}
		break;
	case GDBEDIT_NOTIFY_RECORD_DELETING:
		{
			if (theApp.m_dwFlags & (OPTION_QUIET_CLOSE | OPTION_REFRESHING))
				return 0;
			std::wstring sPath;
			theApp.m_GDBEditMgr.GetVirtualRecordPath((CGDBEditRecord*)pData, sPath);
			for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
			{
				const wchar_t* szPath = sPath.c_str();
				const wchar_t* szValue = GetValue(i);
				if (LTStrICmp(szValue, szPath) == 0)
				{
					CString sMessage;
					const wchar_t* szName = GetName();
					const wchar_t* szRecord = m_pParentRecord->GetName();
					sMessage.Format(L"The record '%s' contains a RecordLink attribute '%s' that has a value linked to the record you are trying to delete.",
						szRecord, szName);
					if (!(theApp.m_dwFlags & (OPTION_QUIET_CLOSE | OPTION_REFRESHING)))
						::MessageBox(AfxGetMainWnd()->GetSafeHwnd(), sMessage, L"RecordLink Dependency", MB_ICONWARNING);
					return 1;
				}
			}
		}
		break;
	case GDBEDIT_NOTIFY_RECORD_DELETED:
		{
			if (theApp.m_dwFlags & (OPTION_QUIET_CLOSE | OPTION_REFRESHING))
				return 0;
			std::wstring sPath;
			theApp.m_GDBEditMgr.GetVirtualRecordPath((CGDBEditRecord*)pData, sPath);
			for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
			{
				const wchar_t* szPath = sPath.c_str();
				const wchar_t* szValue = GetValue(i);
				if (LTStrICmp(szValue, szPath) == 0)
					SetValue(i, None());
			}
		}
		break;
	case GDBEDIT_NOTIFY_RECORD_REFRESHED:
		{
			CGDBEditRecord* pParent = m_pParentRecord;
			CGDBEditRecord* pRecord = (CGDBEditRecord*)pData;
			if (pParent == pRecord && theApp.m_GDBEditMgr.IsAttributeAvailableForBuild(this, theApp.m_GDBEditMgr.m_nBuild))
			{
				for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
				{
					std::wstring sValue(GetValue(i));
					if (sValue.empty() || !sValue[0] || LTStrIEquals(sValue.c_str(), None()))
						continue;
					if (!theApp.m_GDBEditMgr.FindRecord(GetValue(i), NULL))
					{
						if (!IsKeptValue(sValue.c_str()))
						{
							std::wstring sPath;
							theApp.m_GDBEditMgr.GetVirtualRecordPath(pRecord, sPath);
							CString sMessage;
							sMessage.Format(L"The following RecordLink value is no longer valid.  Would you like to change the value to '<none>'?\n\nThis Record:\t\t%s\nThis Attribute:\t\t%s\n\nInvalid RecordLink Value:\t%s",
								sPath.c_str(), GetName(), sValue.c_str());
							switch (((CBaseFrame*)AfxGetMainWnd())->MessageBox(sMessage, L"Invalid RecordLink", MB_YESNO | MB_ICONERROR))
							{
							case IDYES:
								SetValue(i, None());
								break;
							case IDNO:
								AddKeptValue(sValue.c_str());
								break;
							}
						}
					}
					else
						RemoveKeptValue(sValue.c_str());
				}
			}
		}
		break;
	case GDBEDIT_NOTIFY_RECORD_MOVING:
		std::wstring sPath;
		theApp.m_GDBEditMgr.GetVirtualRecordPath((CGDBEditRecord*)pData, sPath);
		for (uint32 i = 0; i < GetValueArray().GetValueList().size(); ++i)
		{
			const wchar_t* szPath = sPath.c_str();
			const wchar_t* szValue = GetValue(i);
			if (LTStrICmp(szValue, szPath) == 0)
			{
				CString sMessage;
				const wchar_t* szName = GetName();
				const wchar_t* szRecord = m_pParentRecord->GetName();
				sMessage.Format(L"The record '%s' contains a RecordLink attribute '%s' that has a value linked to the record you are trying to move.",
					szRecord, szName);
				if (!(theApp.m_dwFlags & (OPTION_QUIET_CLOSE | OPTION_REFRESHING)))
					::MessageBox(AfxGetMainWnd()->GetSafeHwnd(), sMessage, L"RecordLink Dependency", MB_ICONWARNING);
				return 1;
			}
		}
		break;
	}
	return 0;
}
bool CGDBEditTypeRecordLink::SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix)
{
#line 229
	LTASSERT(pDatabaseMgr, "CGDBEditTypeRecordLink::SaveToOverride");
	LTASSERT(hDatabase, "CGDBEditTypeRecordLink::SaveToOverride");
	if (!pDatabaseMgr || !hDatabase)
		return false;
	if (!IsOverride())
		return false;
#line 237
	LTASSERT(GetRecordLinkAttribData(), "CGDBEditTypeRecordLink::SaveToOverride");
	if (!GetRecordLinkAttribData())
		return false;
	CString sName;
	GetPathName(sName, szPrefix);
	CString sPath(szParentPath);
	sPath += sName;
	HATTRIBUTECREATORUNPACKED hAttribute = pDatabaseMgr->CreateAttribute(hDatabase, (const char*)MPW2A(sPath), eAttributeType_String, (const char*)MPW2A(L"RecordLink"),
		(const char*)MPW2A(m_pAttribData->GetData()), (const char*)MPW2A(m_pAttribData->GetHelpText()), true, GetRecordLinkAttribData()->GetNumValues());
	if (!hAttribute)
		return false;
	for (uint32 i = 0; i < GetNumValues(); ++i)
	{
		if (!pDatabaseMgr->SetString(hAttribute, MPW2A(GetValue(i))))
			return false;
	}
	return true;
}

bool CGDBEditTypeRecordLink::SaveToDependency(CAssetLibrarySource& Library, uint32 nBuild, const wchar_t* szParentPath)
{
	CGDBEditRecord* pParent = m_pParentRecord;
#line 276
	LTASSERT(pParent, "Attribute has no parent!");
	if (!pParent)
		return false;
	std::wstring sPath;
	theApp.m_GDBEditMgr.GetVirtualRecordPath(pParent, sPath);
	for (uint32 i = 0; i < GetNumValues(); ++i)
	{
		const wchar_t* szFile = GetValue(i);
		if (LTStrICmp(szFile, L"<none>"))
			Library.AddDependency(MPW2A(sPath.c_str()), MPW2A(GetValue(i)), "Record", NULL, NULL, false);
	}
	return true;
}

CGDBEditType* CGDBEditTypeRecordLink::Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord)
{
	CGDBEditTypeRecordLink* pType = new CGDBEditTypeRecordLink;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->SetParentRecord(pRecord);
	pType->SetDefaultRecord(pType);
	pType->Init(szDefault, pSchemaData);
	return pType;
}

CGDBEditType* CGDBEditTypeRecordLink::Clone(CGDBEditRecord* pRecord)
{
	CGDBEditTypeRecordLink* pType = new CGDBEditTypeRecordLink;
	if (!pType)
		return NULL;
	pType->AddRef();
	pType->CGDBEditType::operator=((const CGDBEditAttrib&)*this);
	pType->SetParentRecord(pRecord);
	return pType;
}

IGDBEditTypeView* CGDBEditTypeRecordLink::CreateView(CGDBEditListViewList* pList)
{
	CGDBEditTypeRecordLinkView* pView = new CGDBEditTypeRecordLinkView(this, pList);
	if (!pView)
		return NULL;
	pView->AddRef();
	m_aViews.push_back(pView);
	return pView;
}
