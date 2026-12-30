#include "stdafx.h"
#include "GDBEditTypeRecordLinkData.h"
#include "GDBEditCategory.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEditSchema.h"
#include "GDBEdit.h"
#include "ltstrutils.h"

CGDBEditTypeRecordLinkData::CGDBEditTypeRecordLinkData()
{
}

CGDBEditTypeRecordLinkData::CGDBEditTypeRecordLinkData(const SGDBEditSchemaAttribParams& Params)
	: CGDBEditSchemaAttribData(Params)
{
	theApp.m_GDBEditMgr.AddNotify(OnDatabaseNotify, this);
}

CGDBEditTypeRecordLinkData::~CGDBEditTypeRecordLinkData()
{
	theApp.m_GDBEditMgr.RemoveNotify(OnDatabaseNotify, this);
}

CGDBEditSchemaAttribData* CGDBEditTypeRecordLinkData::Create(const SGDBEditSchemaAttribParams& Params)
{
	CGDBEditTypeRecordLinkData* pData = new CGDBEditTypeRecordLinkData(Params);
	if (!pData)
		return NULL;
	pData->AddRef();
	return pData;
}

CGDBEditSchemaAttribData* CGDBEditTypeRecordLinkData::Clone() const
{
	CGDBEditTypeRecordLinkData* pData = new CGDBEditTypeRecordLinkData;
	if (!pData)
		return NULL;
	*pData = *this;
	pData->AddRef();
	return pData;
}

bool CGDBEditTypeRecordLinkData::AddCategory(CGDBEditCategory* pCategory)
{
#line 138
	LTASSERT(pCategory, "CGDBEditTypeRecordLinkData::AddCategory");
	if (std::find(m_aSchemas.begin(), m_aSchemas.end(), pCategory->GetSchema()) == m_aSchemas.end())
		return false;
	if (std::find(m_aCategories.begin(), m_aCategories.end(), pCategory) != m_aCategories.end())
		return false;
	m_aCategories.push_back(pCategory);
	return true;
}

bool CGDBEditTypeRecordLinkData::RemoveCategory(CGDBEditCategory* pCategory)
{
#line 158
	LTASSERT(pCategory, "CGDBEditTypeRecordLinkData::RemoveCategory");
	TCategories::iterator it = std::find(m_aCategories.begin(), m_aCategories.end(), pCategory);
	if (it == m_aCategories.end())
		return false;
	m_aCategories.erase(it);
	return true;
}

// Our name. CGDBEditSchema::m_aChildren is always empty, so "public" adds nothing (the authors' mistake, kept)
void CGDBEditTypeRecordLinkData::AddChildSchemas(CGDBEditSchema* pSchema)
{
	for (uint32 i = 0; i < pSchema->m_aChildren.size(); ++i)
	{
		m_aSchemas.push_back(pSchema->m_aChildren[i]);
		AddChildSchemas(pSchema->m_aChildren[i]);
	}
}

void CGDBEditTypeRecordLinkData::ParseDataItem(const wchar_t* szItem)
{
	int nAccess = 0;	// 1: private
	wchar_t szPublic[] = L"public ";
	wchar_t szPrivate[] = L"private ";
	if (!LTSubStrICmp(szItem, szPublic, 7))
		szItem += 7;
	else if (!LTSubStrICmp(szItem, szPrivate, 8))
	{
		nAccess = 1;
		szItem += 8;
	}

	CGDBEditSchema* pSchema = theApp.m_GDBEditMgr.FindSchema(szItem);
	if (pSchema)
	{
		m_aSchemas.push_back(pSchema);
		if (nAccess != 1)
			AddChildSchemas(pSchema);
	}
}

int CGDBEditTypeRecordLinkData::OnDatabaseNotify(uint32 nMsg, void* pData, void* pUser)
{
	CGDBEditTypeRecordLinkData* pLink = static_cast<CGDBEditTypeRecordLinkData*>(pUser);
	switch (nMsg)
	{
	case GDBEDIT_NOTIFY_LOADED_SCHEMAS:
		pLink->ParseData(pLink->m_sData.c_str(), L';');
		break;
	case GDBEDIT_NOTIFY_CATEGORY_ADDED:
		pLink->AddCategory(static_cast<CGDBEditCategory*>(pData));
		break;
	case GDBEDIT_NOTIFY_CATEGORY_DELETED:
		pLink->RemoveCategory(static_cast<CGDBEditCategory*>(pData));
		break;
	}
	return 0;
}

static SGDBEditAttribDataRegister s_RegisterData(L"RecordLink", CGDBEditTypeRecordLinkData::Create);
