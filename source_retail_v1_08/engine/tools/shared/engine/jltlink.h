/*!  This is for simple but very convenient doubly linked lists.  You
need an \b JLTLink for the list head, and this header merely defines common
routines to insert, remove, and tie off.  */

#ifndef __JLTLINK_H__
#define __JLTLINK_H__


class JLTLink;


#ifndef __LTBASETYPES_H__
#include "ltbasetypes.h"
#endif




/*!
This goes through and C++ deletes everything in a list.
You need an JLTLink *pCur, *pNext;
*/
#define CPP_DELETELIST(_list_pointer, type) \
{\
    pCur = (_list_pointer)->m_Head.m_pNext;\
    while (pCur != &(_list_pointer)->m_Head)\
    {\
        pNext = pCur->m_pNext;\
        delete ((type*)pCur->m_pData);\
        pCur = pNext;\
    }\
    jdl_InitList(_list_pointer);\
}




/*!
Use these to declare blank \b LTLinks and \b LTLists.
*/
#define DECLARE_LTLINK(name) \
    JLTLink name(JLTLink_Init);

#define DECLARE_LTLIST(name) \
    JLTList name(JLTLink_Init);


typedef enum
{
    JLTLink_Init=0
} LTLinkCommand;


#if !defined(force_inline)
#if defined(_MSC_VER) && (_MSC_VER >= 1200) 
  // MS Visual C++ version 6.0 and later
  #define force_inline __forceinline
#else
  #define force_inline inline
#endif
#define local_force_inline
#endif // !defined(force_inline)

/*!  Use \b JLTLink whenever you need \b m_pData, but you can use this if you
have a list head.  */

 
class JCheapLTLink {
public:
    
    force_inline void Init();
    force_inline void Term();
    force_inline void Remove();
    force_inline void TieOff();
    force_inline void AddAfter(JCheapLTLink *pLink);
    force_inline void AddBefore(JCheapLTLink *pLink);
    force_inline JLTLink *operator[](unsigned long i);
    force_inline JLTLink *AsDLink()   {return (JLTLink*)this;}
    force_inline JLTLink *AsLTLink()  {return (JLTLink*)this;}
    force_inline bool IsTiedOff();


public:

    JLTLink *m_pPrev, *m_pNext;
};


class JLTLink : public JCheapLTLink {
public:

    force_inline JLTLink() {}
    force_inline JLTLink(LTLinkCommand cmd) {
        TieOff();
    }

    force_inline void Init2(void *pData) {
        TieOff();
        m_pData = pData;
    }


public:
    void *m_pData;
};


force_inline void JCheapLTLink::Init() {
    TieOff();
}

force_inline void JCheapLTLink::Term() {
    Remove();
}

force_inline void JCheapLTLink::Remove() {
    m_pPrev->m_pNext = m_pNext;
    m_pNext->m_pPrev = m_pPrev;
    TieOff();
}

force_inline void JCheapLTLink::TieOff() {
    m_pPrev = m_pNext = (JLTLink*)this;
}

force_inline void JCheapLTLink::AddAfter(JCheapLTLink *pLink) {
    pLink->m_pPrev = (JLTLink*)this;
    pLink->m_pNext = m_pNext;
    pLink->m_pPrev->m_pNext = pLink->m_pNext->m_pPrev = (JLTLink*)pLink;
}

force_inline void JCheapLTLink::AddBefore(JCheapLTLink *pLink) {
    pLink->m_pPrev = m_pPrev;
    pLink->m_pNext = (JLTLink*)this;
    pLink->m_pPrev->m_pNext = pLink->m_pNext->m_pPrev = (JLTLink*)pLink;
}

/*!
Make it easy to traverse the list in either direction.  
*/
force_inline JLTLink* JCheapLTLink::operator[](unsigned long i) {
    return ((JLTLink**)this)[i];
}

force_inline bool JCheapLTLink::IsTiedOff() {
    return m_pPrev == this && m_pNext == this;
}

force_inline void jdl_TieOff(JCheapLTLink *pLink) {
    pLink->TieOff();
}

 
force_inline void jdl_Insert(JCheapLTLink *pAfter, JCheapLTLink *pLink) {
    pAfter->AddAfter(pLink);
}

// CrossFire: insert pLink before pBefore (at the end of a list when pBefore is the head).
force_inline void jdl_InsertBefore(JCheapLTLink *pBefore, JCheapLTLink *pLink) {
    jdl_Insert(pBefore->m_pPrev, pLink);
}


force_inline void jdl_Remove(JCheapLTLink *pLink) {
    pLink->Remove();
}

/*!  You can use this list structure to wrap up a linked list if you
want to keep a count of the elements.  */

class JLTList {
public:

    force_inline JLTList() {
        m_Head.TieOff();
        m_nElements = 0;
    }
                    
    force_inline JLTList(LTLinkCommand cmd) {
        m_Head.TieOff();
        m_nElements = 0;
    }

 
    unsigned long m_nElements;
    JLTLink m_Head;
};


force_inline void jdl_InitList(JLTList *pList) {
    jdl_TieOff(&pList->m_Head);
    pList->m_nElements = 0;
}

force_inline void jdl_AddAfter(JLTList *pList, JLTLink *pAfter, JLTLink *pLink, void *pObj) {
    pLink->m_pData = pObj;
    jdl_Insert(pAfter, pLink);
    ++pList->m_nElements;
}

force_inline void jdl_AddBefore(JLTList *pList, JLTLink *pBefore, JLTLink *pLink, void *pObj) {
    jdl_AddAfter(pList, pBefore->m_pPrev, pLink, pObj);
}

force_inline void jdl_AddHead(JLTList *pList, JLTLink *pLink, void *pObj) {
    jdl_AddAfter(pList, &pList->m_Head, pLink, pObj);
}

force_inline void jdl_AddTail(JLTList *pList, JLTLink *pLink, void *pObj) {
    jdl_AddAfter(pList, pList->m_Head.m_pPrev, pLink, pObj);
}

force_inline void jdl_RemoveAt(JLTList *pList, JLTLink *pLink) {
    jdl_Remove(pLink);
    --pList->m_nElements;
}


//
// CLTList (TBD: move this to ltlink.h after completely tested)
//
class CLTList : public JLTList
{
public:
    force_inline CLTList(){} // list is automatically initialized by the JLTList constructor

    class Iterator {
    public:
        force_inline Iterator() : m_pCur(0) {}
        force_inline Iterator(JLTLink * pLink) : m_pCur(pLink) {}
        force_inline Iterator(JLTLink& link) : m_pCur(&link) {}
        force_inline JLTLink * operator->() { return m_pCur; }
        force_inline operator JLTLink *() { return m_pCur; }
        force_inline operator JLTLink&() { return *m_pCur; }
        force_inline Iterator& operator++() { m_pCur = m_pCur->m_pNext; return *this; }
        force_inline Iterator operator++(int) { Iterator tmp = *this; m_pCur = m_pCur->m_pNext; return tmp; }
        force_inline Iterator& operator--() { m_pCur = m_pCur->m_pPrev; return *this; }
        force_inline Iterator operator--(int) { Iterator tmp = *this; m_pCur = m_pCur->m_pPrev; return tmp; }
        force_inline Iterator& operator=(JLTLink * pLink) { m_pCur = pLink; return *this; }
        force_inline bool operator==(JLTLink * pLink) const { return pLink == m_pCur; }
        force_inline bool operator!=(JLTLink * pLink) const { return pLink != m_pCur; }
    private:
        JLTLink * m_pCur;
    }; // Iterator

    force_inline JLTLink * Begin() {// support STL-ish "for(iter=list.Begin(); iter!=list.End(); ++iter)"
        return m_Head.m_pNext;
    }

    force_inline JLTLink * End() {
        return &m_Head;
    }

    // add link so that "after" comes after link in the list
    // order afterwards:  x <-> link <-> after <-> y
    // pObj is assigned to the m_pData member item of "link"
    // (the semantics may seem odd it matches jdl_AddAfter)
    force_inline void AddAfter(JLTLink& after, JLTLink& link, void *pObj) { 
        jdl_AddAfter(this, &after, &link, pObj); 
    }

    // add link so that "after" comes after it in the list
    // order afterwards:  x <-> link <-> after <-> y
    force_inline void AddAfter(JLTLink& after, JLTLink& link) { // use if link.m_pData already set
        jdl_Insert(&after, &link);
        m_nElements++;
    }

    // add link so that "before" comes before link in the list
    // order afterwards:  x <-> before <-> link <-> y
    // pObj is assigned to the m_pData member item of "link"
    force_inline void AddBefore(JLTLink& before, JLTLink& link, void * pObj) { 
        jdl_AddAfter(this, before.m_pPrev, &link, pObj); 
    }

    // add link so that "before" comes before link in the list
    // order afterwards:  x <-> before <-> link <-> y
    force_inline void AddBefore(JLTLink& before, JLTLink& link) {// use if link.m_pData already set 
        jdl_Insert(before.m_pPrev, &link);
        m_nElements++;
    }

    force_inline void AddHead(JLTLink& link, void * pObj) { 
        jdl_AddHead(this, &link, pObj); 
    }

    force_inline void AddHead(JLTLink& link) {// use if link.m_pData already set
        AddAfter(m_Head, link); 
    }

    force_inline void AddTail(JLTLink& link, void * pObj) { 
        jdl_AddTail(this, &link, pObj); 
    }

    force_inline void AddTail(JLTLink& link) {// use if link.m_pData already set
        AddAfter(*m_Head.m_pPrev, link); 
    }

 
    force_inline uint32 GetCount() const {
        return m_nElements; 
    }


    force_inline void Remove(JLTLink& link) { 
        jdl_RemoveAt(this, &link); 
    }

    force_inline void Reset() { 
        jdl_InitList(this); 
    }
}; // CLTList

#if defined(local_force_inline)
#undef force_inline
#undef local_force_inline
#endif

typedef CLTList::Iterator CLTListIterator;

#endif  //! __JLTLINK_H__

