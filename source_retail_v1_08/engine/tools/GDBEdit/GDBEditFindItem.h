// What a text search has found: a category, a record or a value of an attribute. (All names are ours.)
#ifndef __GDBEDITFINDITEM_H__
#define __GDBEDITFINDITEM_H__

#include "GDBEditAttrib.h"
#include "GDBEditCategory.h"

class CGDBEditFindItem
{
public:
	enum { TYPE_CATEGORY, TYPE_RECORD, TYPE_ATTRIBUTE };

	CGDBEditFindItem(CGDBEditCategory* pCategory, uint32 nValue = 0) : m_pRef(pCategory)
	{
		if (m_pRef)
			m_pRef->AddRef();
		m_nType = TYPE_CATEGORY;
		m_nValue = nValue;
	}
	CGDBEditFindItem(CGDBEditRecord* pRecord, uint32 nValue = 0) : m_pRef(pRecord)
	{
		if (m_pRef)
			m_pRef->AddRef();
		m_nType = TYPE_RECORD;
		m_nValue = nValue;
	}
	CGDBEditFindItem(CGDBEditAttrib* pAttrib, uint32 nValue) : m_pRef(pAttrib)
	{
		if (m_pRef)
			m_pRef->AddRef();
		m_nType = TYPE_ATTRIBUTE;
		m_nValue = nValue;
	}
	CGDBEditFindItem(const CGDBEditFindItem& Other) : m_nType(Other.m_nType), m_nValue(Other.m_nValue), m_pRef(Other.m_pRef)
	{
		if (m_pRef)
			m_pRef->AddRef();
	}
	virtual ~CGDBEditFindItem()
	{
		if (m_pRef)
		{
			m_pRef->Release();
			m_pRef = NULL;
		}
	}

	uint32				GetType() const { return m_nType; }
	uint32				GetValue() const { return m_nValue; }
	CGDBEditCategory*	GetCategory() const { return (CGDBEditCategory*)m_pRef; }
	CGDBEditRecord*		GetRecord() const { return (CGDBEditRecord*)m_pRef; }
	CGDBEditAttrib*		GetAttrib() const { return (CGDBEditAttrib*)m_pRef; }

	uint32			m_nType;
	uint32			m_nValue;
	CGDBEditRef*	m_pRef;
};

#endif
