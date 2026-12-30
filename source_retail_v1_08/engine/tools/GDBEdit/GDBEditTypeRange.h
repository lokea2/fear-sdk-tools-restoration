// The value type Float. (File, class, SaveToOverride and GetRangeAttribData are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPERANGE_H__
#define __GDBEDITTYPERANGE_H__

#include "GDBEditType.h"

#define TYPENAME_RANGE	L"Range"

class CGDBEditSchemaAttribDataRange : public CGDBEditSchemaAttribData
{
public:
	CGDBEditSchemaAttribDataRange() {}
	CGDBEditSchemaAttribDataRange(const SGDBEditSchemaAttribParams& Params);
	virtual ~CGDBEditSchemaAttribDataRange() {}

	virtual void ParseDataItem(const wchar_t* szItem);

	virtual CGDBEditSchemaAttribData*	Clone() const;
	static CGDBEditSchemaAttribData*	Create(const SGDBEditSchemaAttribParams& Params);

	//the names of these two are ours
	float GetMin() const { return m_fMin; }
	float GetMax() const { return m_fMax; }

	float m_fMin;
	float m_fMax;
	bool m_bInteger;
};

class CGDBEditTypeRange : public CGDBEditType
{
public:
	virtual ~CGDBEditTypeRange() {}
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
	virtual const wchar_t*		GetDisplayTypeName() const { return TYPENAME_RANGE; }
	virtual const wchar_t*		GetClassTypeName() const { return TYPENAME_RANGE; }
	virtual void DeleteThis() { delete this; }
	virtual CGDBEditType*		Clone(CGDBEditRecord* pRecord);
	virtual IGDBEditTypeView*	CreateView(CGDBEditListViewList* pList);

	virtual bool				Validate(CValidationCore* pCore);
	LTVector2				GetRange(int nValue);
	void						SetRange(int nValue, LTVector2 vRange);
	CGDBEditSchemaAttribDataRange* GetRangeAttribData() { return (CGDBEditSchemaAttribDataRange*)m_pAttribData; }
};

#endif
