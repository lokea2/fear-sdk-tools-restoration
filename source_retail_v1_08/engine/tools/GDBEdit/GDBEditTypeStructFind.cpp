// Find and replace of the value type Struct
#include "stdafx.h"
#include "GDBEditTypeStruct.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditFindItem.h"
#include "GDBEditFind.h"
#include "ValidationCore.h"
#include "GDBEdit.h"
#include "BaseFrame.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// Passes the search on to the attributes of the values. (Our names.)
class CGDBEditTypeStructFind : public IGDBEditFind
{
public:
	virtual CWnd* CreateView(CWnd* pParent) { return NULL; }
	virtual void DestroyView() {}
	virtual CWnd* GetView() { return NULL; }
	virtual bool IsSelectable() { return false; }
	virtual const GUID& GetGUID() { return CGDBEditTypeStruct::s_TypeID; }
	virtual bool Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser);
	virtual bool FindAll(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser);
	virtual bool Replace(CGDBEditAttrib* pAttrib, int nValue) { return false; }
	virtual const wchar_t* GetName() { return TYPENAME_STRUCT; }
	virtual bool ReadFindValue() { return false; }
	virtual bool ReadReplaceValue() { return false; }
};

static TGDBEditFindRegister<CGDBEditTypeStructFind> s_RegisterFind;

bool CGDBEditTypeStructFind::Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser)
{
	if (pAttrib->GetTypeID() != GetGUID())
		return false;
	CGDBEditTypeStruct* pStruct = (CGDBEditTypeStruct*)pAttrib;
	uint32 nClasses = CGDBEditFindMgr::GetClassCount();
	for (uint32 i = 0; i < pStruct->GetAttributePointerList().size(); ++i)
	{
		for (uint32 j = 0; j < pStruct->GetAttributePointerList()[i]->size(); ++j)
		{
			CGDBEditType* pChild = pStruct->GetAttributePointerList()[i]->at(j);
			if (!pChild)
				continue;
			for (uint32 k = 0; k < nClasses; ++k)
				CGDBEditFindMgr::GetClass(k)->Find(pFind, pFn, pChild, pUser);
		}
	}
	return true;
}

bool CGDBEditTypeStructFind::FindAll(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser)
{
	if (pAttrib->GetTypeID() != GetGUID())
		return false;
	CGDBEditTypeStruct* pStruct = (CGDBEditTypeStruct*)pAttrib;
	uint32 nClasses = CGDBEditFindMgr::GetClassCount();
	for (uint32 i = 0; i < pStruct->GetAttributePointerList().size(); ++i)
	{
		for (uint32 j = 0; j < pStruct->GetAttributePointerList()[i]->size(); ++j)
		{
			CGDBEditType* pChild = pStruct->GetAttributePointerList()[i]->at(j);
			if (!pChild)
				continue;
			for (uint32 k = 0; k < nClasses; ++k)
				CGDBEditFindMgr::GetClass(k)->FindAll(pFind, pFn, pChild, pUser);
		}
	}
	return true;
}
