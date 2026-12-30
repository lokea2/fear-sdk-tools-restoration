// The value type Boolean. (File, class, SaveToOverride and GetBooleanAttribData are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPEBOOLEAN_H__
#define __GDBEDITTYPEBOOLEAN_H__

#include "GDBEditType.h"

#define TYPENAME_BOOLEAN	L"Boolean"

class CGDBEditSchemaAttribDataBoolean : public CGDBEditSchemaAttribData
{
public:
	CGDBEditSchemaAttribDataBoolean() {}
	CGDBEditSchemaAttribDataBoolean(const SGDBEditSchemaAttribParams& Params) : CGDBEditSchemaAttribData(Params) {}
	virtual ~CGDBEditSchemaAttribDataBoolean() {}

	virtual CGDBEditSchemaAttribData*	Clone() const;
	static CGDBEditSchemaAttribData*	Create(const SGDBEditSchemaAttribParams& Params);
};

class CGDBEditTypeBoolean : public CGDBEditType
{
public:
	virtual ~CGDBEditTypeBoolean() {}

	static CGDBEditType*		Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord);

	virtual void				Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData);
	virtual bool				SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix);
	virtual bool				SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix);
	virtual const GUID&			GetTypeID() const;
	static const GUID s_TypeID;	// (name ours)
	virtual CGDBEditAttrib&		operator=(const CGDBEditAttrib& Other)
	{
		CGDBEditType::operator=(Other);
		return *this;
	}
	virtual const wchar_t*		GetDisplayTypeName() const { return TYPENAME_BOOLEAN; }
	virtual const wchar_t*		GetClassTypeName() const { return TYPENAME_BOOLEAN; }
	virtual void DeleteThis() { delete this; }
	virtual CGDBEditType*		Clone(CGDBEditRecord* pRecord);
	virtual IGDBEditTypeView*	CreateView(CGDBEditListViewList* pList);

	bool						GetBool(int nValue);
	CGDBEditSchemaAttribDataBoolean* GetBooleanAttribData() { return (CGDBEditSchemaAttribDataBoolean*)m_pAttribData; }
};

#endif
