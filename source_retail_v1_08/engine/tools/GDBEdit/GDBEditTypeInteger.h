// The value type Integer. (File, class, SaveToOverride and GetIntegerAttribData are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPEINTEGER_H__
#define __GDBEDITTYPEINTEGER_H__

#include "GDBEditType.h"

#define TYPENAME_INTEGER	L"Integer"

class CGDBEditSchemaAttribDataInteger : public CGDBEditSchemaAttribData
{
public:
	CGDBEditSchemaAttribDataInteger() {}
	CGDBEditSchemaAttribDataInteger(const SGDBEditSchemaAttribParams& Params);
	virtual ~CGDBEditSchemaAttribDataInteger() {}

	virtual void ParseDataItem(const wchar_t* szItem);

	virtual CGDBEditSchemaAttribData*	Clone() const;
	static CGDBEditSchemaAttribData*	Create(const SGDBEditSchemaAttribParams& Params);

	//the names of these two are ours
	int32 GetMin() const { return m_nMin; }
	int32 GetMax() const { return m_nMax; }

	int32 m_nMin;
	int32 m_nMax;
};

class CGDBEditTypeInteger : public CGDBEditType
{
public:
	virtual ~CGDBEditTypeInteger() {}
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
	virtual const wchar_t*		GetDisplayTypeName() const { return TYPENAME_INTEGER; }
	virtual const wchar_t*		GetClassTypeName() const { return TYPENAME_INTEGER; }
	virtual void DeleteThis() { delete this; }
	virtual CGDBEditType*		Clone(CGDBEditRecord* pRecord);
	virtual IGDBEditTypeView*	CreateView(CGDBEditListViewList* pList);

	virtual bool				Validate(CValidationCore* pCore);
	int32						GetInt(int nValue);
	void						SetInt(int nValue, int32 nInt);
	CGDBEditSchemaAttribDataInteger* GetIntegerAttribData() { return (CGDBEditSchemaAttribDataInteger*)m_pAttribData; }
};

#endif
