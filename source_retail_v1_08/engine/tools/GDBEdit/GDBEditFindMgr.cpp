#include "stdafx.h"
#include "GDBEditFindMgr.h"

CGDBEditFindMgr::TFindList& CGDBEditFindMgr::FindList()
{
    static TFindList List;
    return List;
}

void CGDBEditFindMgr::RegisterClass(IGDBEditFind* pClass)
{
    TFindList::iterator it = std::find(FindList().begin(),FindList().end(),pClass);
    if(it != FindList().end())
    {
#line 31
        LTERROR("CGDBEditFindMgr::RegisterClass - The same type has been registered twice.");
        return;
    }
    FindList().push_back(pClass);
}

IGDBEditFind* CGDBEditFindMgr::GetClass(unsigned int idxClass)
{
#line 41
    LTASSERT(idxClass < FindList().size(), "CGDBEditFindMgr::GetClass");
    return FindList()[idxClass].m_pFind;
}
