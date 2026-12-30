#include "stdafx.h"
#include "UndoMgr.h"


bool CUndoGroup::Accept(LPCTSTR pszName)
{
    m_sName = pszName;
    return true;
}
bool CUndoGroup::Restore(bool bRedo)
{
    for(int i = (int)m_Points.size()-1; i >= 0; --i)
        if(!m_Points[i]->Restore(bRedo))
            return false;
    return true;
}
bool CUndoGroup::CanRestore()
{
    for(unsigned int i=0; i<m_Points.size(); ++i)
        if(!m_Points[i]->Redo())
            return false;
    return true;
}
unsigned int CUndoGroup::GetMemoryUsage()
{
    unsigned int nSize = sizeof(*this) + m_Points.capacity()*sizeof(CUndoRestorePoint*);
    for(unsigned int i=0; i<m_Points.size(); ++i)
        nSize += m_Points[i]->GetMemoryUsage();
    return nSize;
}
void CUndoGroup::SetRedo(bool bRedo)
{
    for(unsigned int i=0; i<m_Points.size(); ++i)
        m_Points[i]->m_bRedo = bRedo;
}
void CUndoGroup::AddRestorePoint(CUndoRestorePoint* pPoint)
{
    if(pPoint)
        m_Points.push_back(pPoint);
}
void CUndoGroup::Release()
{
    for(unsigned int i=0; i<m_Points.size(); ++i)
        m_Points[i]->Release();
    m_Points.resize(0);
}
