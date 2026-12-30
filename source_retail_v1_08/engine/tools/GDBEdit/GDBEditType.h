// The base of the value types: an attribute with its schema data and its views in the list. (Our name: no assert names this class.)
#ifndef __GDBEDITTYPE_H__
#define __GDBEDITTYPE_H__

#include "GDBEditAttrib.h"

class IGDBEditTypeView;
class CGDBEditListViewList;

class CGDBEditType : public CGDBEditAttrib
{
public:
	CGDBEditType() { m_pAttribData = NULL; }
	virtual ~CGDBEditType()
	{
		if (m_pAttribData)
		{
			m_pAttribData->Release();
			m_pAttribData = NULL;
		}
	}

	virtual void				Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData);
	virtual void				Term();
	virtual bool				AddValue(const wchar_t* szValue);
	virtual bool				SetValue(uint32 nValue, const wchar_t* szValue);
	virtual bool				DeleteValue(uint32 nValue);
	CGDBEditType&				operator=(const CGDBEditType& Other);
	virtual CGDBEditAttrib&	operator=(const CGDBEditAttrib& Other) { return operator=((const CGDBEditType&)Other); }

	virtual const wchar_t*		GetDisplayTypeName() const = 0;
	virtual const wchar_t*		GetClassTypeName() const = 0;
	virtual CGDBEditType*		Clone(CGDBEditRecord* pRecord) = 0;
	virtual IGDBEditTypeView*	CreateView(CGDBEditListViewList* pList) = 0;
	virtual void				DeleteView(IGDBEditTypeView* pView);
	virtual void				DeleteView(CGDBEditListViewList* pList);
	virtual IGDBEditTypeView*	FindView(CGDBEditListViewList* pList);
	virtual void				NotifyViews(IGDBEditTypeView* pFrom, uint32 nMsg, void* pData);
	virtual void				DeleteThis() = 0;	// nothing calls it
	virtual bool				CanEdit() { return !m_bLocked && !IsInherited(); }

public:
	std::vector<IGDBEditTypeView*>	m_aViews;
};

#endif
