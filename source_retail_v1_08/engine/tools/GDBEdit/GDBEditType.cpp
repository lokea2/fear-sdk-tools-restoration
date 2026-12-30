// The base of the value types. See GDBEditType.h about the names.
#include "stdafx.h"
#include "GDBEdit.h"
#include "GDBEditType.h"
#include "GDBEditTypeView.h"
#include "GDBEditTypeUndo.h"
#include "GDBEditRecord.h"

CGDBEditType& CGDBEditType::operator=(const CGDBEditType& Other)
{
	CGDBEditAttrib::operator=(Other);
	if (Other.m_pAttribData)
		Other.m_pAttribData->AddRef();
	if (m_pAttribData)
	{
		m_pAttribData->Release();
		m_pAttribData = NULL;
	}
	m_pAttribData = Other.m_pAttribData;
	m_nBuild = Other.m_nBuild;
	if (m_pAttribData)
		m_pAttribData->AddRef();
	if (Other.m_pAttribData)
		Other.m_pAttribData->Release();
	return *this;
}

bool CGDBEditType::DeleteValue(uint32 nValue)
{
	if (!CheckOut())
		return false;
	m_pParentRecord->SetModified(true);
	return CGDBEditAttrib::DeleteValue(nValue);
}

bool CGDBEditType::AddValue(const wchar_t* szValue)
{
	if (!CheckOut())
		return false;
	if (g_UndoMgr.IsRecording())
		g_UndoMgr.AddRestorePoint(new CGDBEditUndoValue(this, NULL, m_Values.m_aValues.size()));
	m_pParentRecord->SetModified(true);
	return CGDBEditAttrib::AddValue(szValue);
}

bool CGDBEditType::SetValue(uint32 nValue, const wchar_t* szValue)
{
	if (!CheckOut())
		return false;
	if (g_UndoMgr.IsRecording())
		g_UndoMgr.AddRestorePoint(new CGDBEditUndoValue(this, GetValue(nValue), nValue));
	m_pParentRecord->SetModified(true);
	return CGDBEditAttrib::SetValue(nValue, szValue);
}

// (our name)
struct SViewOfList
{
	SViewOfList(CGDBEditListViewList* pList) : m_pList(pList) {}
	bool operator()(IGDBEditTypeView* pView) const { return m_pList == pView->GetList(); }
	CGDBEditListViewList* m_pList;
};

IGDBEditTypeView* CGDBEditType::FindView(CGDBEditListViewList* pList)
{
	std::vector<IGDBEditTypeView*>::iterator it = std::find_if(m_aViews.begin(), m_aViews.end(), SViewOfList(pList));
	if (it != m_aViews.end())
		return *it;
	return NULL;
}

void CGDBEditType::NotifyViews(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData)
{
	for (uint32 i = 0; i < m_aViews.size(); ++i)
	{
		if (m_aViews[i] != pFrom)
			m_aViews[i]->OnNotify(pFrom, nMsg, pData);
	}
}

void CGDBEditType::DeleteView(IGDBEditTypeView* pView)
{
	AddRef();
	std::vector<IGDBEditTypeView*>::iterator it = std::find(m_aViews.begin(), m_aViews.end(), pView);
	if (it != m_aViews.end())
	{
		(*it)->Release();
		m_aViews.erase(it);
	}
	Release();
}

void CGDBEditType::DeleteView(CGDBEditListViewList* pList)
{
	AddRef();
	std::vector<IGDBEditTypeView*>::iterator it = std::find_if(m_aViews.begin(), m_aViews.end(), SViewOfList(pList));
	if (it != m_aViews.end())
	{
		(*it)->Release();
		m_aViews.erase(it);
	}
	Release();
}

void CGDBEditType::Term()
{
	CGDBEditAttrib::Term();
	if (m_pDefault && m_pAttribData && m_pAttribData->m_nNumValues > 0)
	{
		for (int i = 0; i < m_pAttribData->m_nNumValues; ++i)
			m_Values.AddValue(m_pDefault->GetValue(0));
	}
}

void CGDBEditType::Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData)
{
	m_nBuild = pSchemaData->m_nBuild;
	m_pAttribData = pSchemaData;
	m_pAttribData->AddRef();
	if (m_pAttribData->m_nNumValues > 0)
	{
		for (int i = 0; i < m_pAttribData->m_nNumValues; ++i)
			m_Values.AddValue(szDefault);
	}
	else
		m_Values.AddValue(szDefault);
	CGDBEditAttrib::Init(szDefault, pSchemaData);
}

