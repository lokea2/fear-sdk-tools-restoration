// The value type String. (File, class, SaveToOverride and GetStringAttribData are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPESTRING_H__
#define __GDBEDITTYPESTRING_H__

#include "GDBEditType.h"

#define TYPENAME_STRING	L"Text"

class CGDBEditSchemaAttribDataString : public CGDBEditSchemaAttribData
{
public:
	CGDBEditSchemaAttribDataString() {}
	CGDBEditSchemaAttribDataString(const SGDBEditSchemaAttribParams& Params);
	virtual ~CGDBEditSchemaAttribDataString() {}

	virtual void ParseDataItem(const wchar_t* szItem);

	virtual CGDBEditSchemaAttribData*	Clone() const;
	static CGDBEditSchemaAttribData*	Create(const SGDBEditSchemaAttribParams& Params);

	int32 m_nMaxLength;
};

class CGDBEditTypeString : public CGDBEditType
{
public:
	virtual ~CGDBEditTypeString() {}
	static CGDBEditType*		Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord);

	virtual bool				SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix);
	virtual bool				SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix);
	virtual const GUID&			GetTypeID() const;
	static const GUID s_TypeID;	// (name ours)
	virtual CGDBEditAttrib&		operator=(const CGDBEditAttrib& Other)
	{
		CGDBEditType::operator=(Other);
		return *this;
	}
	virtual const wchar_t*		GetDisplayTypeName() const { return TYPENAME_STRING; }
	virtual const wchar_t*		GetClassTypeName() const { return TYPENAME_STRING; }
	virtual void DeleteThis() { delete this; }
	virtual CGDBEditType*		Clone(CGDBEditRecord* pRecord);
	virtual IGDBEditTypeView*	CreateView(CGDBEditListViewList* pList);

	CGDBEditSchemaAttribDataString* GetStringAttribData() { return (CGDBEditSchemaAttribDataString*)m_pAttribData; }
};

#endif
