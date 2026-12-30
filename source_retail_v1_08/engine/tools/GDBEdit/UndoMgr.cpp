#include "stdafx.h"
#include "UndoMgr.h"

CUndoMgr::CUndoMgr()
    : m_dwFlags(0), m_dwGroupRef(0), m_dwMaxMemory(0), m_dwMaxGroups(0), m_pCurrentGroup(NULL)
{
}
CUndoMgr::~CUndoMgr()
{
#line 42
    LTASSERT(m_dwGroupRef == 0, "CUndoMgr::~CUndoMgr");
    Clear();
}
bool CUndoMgr::BeginGroup(const char* pszFile, int nLine)
{
    if(++m_dwGroupRef != 1)
        return true;
    m_dwFlags |= GROUP_OPEN;
    m_pCurrentGroup = new CUndoGroup;
    return m_pCurrentGroup ? true : false;
}
bool CUndoMgr::AcceptGroup(LPCTSTR pszName)
{
#line 96
    LTASSERT(m_pCurrentGroup, "CUndoMgr::AcceptGroup");
    if(!m_pCurrentGroup)
        return false;
    if(--m_dwGroupRef == 0)
    {
        if(!m_pCurrentGroup->Accept(pszName))
            return false;
        m_UndoList.push_back(m_pCurrentGroup);
        m_pCurrentGroup = NULL;
        m_dwFlags &= ~GROUP_OPEN;
        ClearRedo();
        Trim();
    }
    return true;
}
bool CUndoMgr::RestoreGroup()
{
#line 120
    LTASSERT(m_pCurrentGroup, "CUndoMgr::RestoreGroup");
    if(!m_pCurrentGroup)
        return false;
    m_pCurrentGroup->Restore(false);
    return true;
}
bool CUndoMgr::ReleaseGroup()
{
    if(!m_pCurrentGroup)
    {
#line 132
        LTASSERT(m_pCurrentGroup, "CUndoMgr::ReleaseGroup");
        if(!m_pCurrentGroup)
            return false;
    }
    if(!RestoreGroup())
        return false;
    m_pCurrentGroup->Release();
    return true;
}
bool CUndoMgr::CancelGroup()
{
    if(!m_pCurrentGroup)
    {
#line 147
        LTASSERT(m_pCurrentGroup, "CUndoMgr::CancelGroup");
        if(!m_pCurrentGroup)
            return false;
    }
    if(--m_dwGroupRef == 0)
    {
        if(!ReleaseGroup())
            return false;
        delete m_pCurrentGroup;
        m_pCurrentGroup = NULL;
        m_dwFlags &= ~GROUP_OPEN;
    }
    return true;
}
void CUndoMgr::AddRestorePoint(CUndoRestorePoint* pPoint)
{
#line 167
    LTASSERT(m_pCurrentGroup, "CUndoMgr::AddRestorePoint");
    if(m_pCurrentGroup)
        m_pCurrentGroup->AddRestorePoint(pPoint);
}
unsigned int CUndoMgr::GetMemoryUsage()
{
    unsigned int nSize = m_UndoList.capacity()*sizeof(CUndoGroup*);
    nSize += m_RedoList.capacity()*sizeof(CUndoGroup*);
    for(unsigned int i=0; i<m_UndoList.size(); ++i)
        nSize += m_UndoList[i]->GetMemoryUsage();
    for(unsigned int i=0; i<m_RedoList.size(); ++i)
        nSize += m_RedoList[i]->GetMemoryUsage();
    return nSize;
}
void CUndoMgr::ClearRedo()
{
    while(m_RedoList.size())
    {
        m_RedoList[m_RedoList.size() - 1]->Release();
        delete m_RedoList[m_RedoList.size() - 1];
        m_RedoList.pop_back();
    }
}
void CUndoMgr::Clear()
{
    while(m_UndoList.size())
    {
        m_UndoList[m_UndoList.size() - 1]->Release();
        delete m_UndoList[m_UndoList.size() - 1];
        m_UndoList.pop_back();
    }
    ClearRedo();
}
void CUndoMgr::Trim()
{
    switch(m_dwFlags & (LIMIT_GROUPS | LIMIT_MEMORY))
    {
    case LIMIT_GROUPS:
        if(m_dwMaxGroups)
            while(m_dwMaxGroups < m_UndoList.size())
            {
                m_UndoList[0]->Release();
                delete m_UndoList[0];
                m_UndoList.erase(m_UndoList.begin());
            }
        break;
    case LIMIT_MEMORY:
        if(m_dwMaxMemory)
        {
            unsigned int nSize = GetMemoryUsage();
            while(m_dwMaxGroups < nSize)
            {
                nSize -= m_UndoList[0]->GetMemoryUsage();
                m_UndoList[0]->Release();
                delete m_UndoList[0];
                m_UndoList.erase(m_UndoList.begin());
            }
        }
        break;
    }
}

// Takes back the last groups
bool CUndoMgr::Undo(int nCount)
{
    if(m_UndoList.empty())
    {
        MessageBeep(MB_OK);
        return false;
    }
    m_dwFlags |= UNDOING;
    for(int i = (int)m_UndoList.size()-1; i >= 0 && nCount > 0; --i, --nCount)
    {
        if(!m_UndoList[i]->Restore(true))
        {
            m_dwFlags &= ~UNDOING;
            return false;
        }
        m_UndoList[i]->SetRedo(false);
        m_RedoList.push_back(m_UndoList[i]);
        m_UndoList.pop_back();
    }
    m_dwFlags &= ~UNDOING;
    return true;
}

// Repeats the last groups that were taken back
bool CUndoMgr::Redo(int nCount)
{
    if(m_RedoList.empty())
    {
        MessageBeep(MB_OK);
        return false;
    }
    m_dwFlags |= REDOING;
    for(int i = (int)m_RedoList.size()-1; i >= 0 && nCount > 0; --i, --nCount)
    {
        if(!m_RedoList[i]->CanRestore())
        {
            m_dwFlags &= ~REDOING;
            return false;
        }
        m_RedoList[i]->SetRedo(true);
        m_UndoList.push_back(m_RedoList[i]);
        m_RedoList.pop_back();
    }
    m_dwFlags &= ~REDOING;
    return true;
}
