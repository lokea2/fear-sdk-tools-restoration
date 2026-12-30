// The value type Memo. (File, class, SaveToOverride and GetMemoAttribData are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPEMEMO_H__
#define __GDBEDITTYPEMEMO_H__

#include "GDBEditType.h"

#define TYPENAME_MEMO	L"Memo"

class CGDBEditSchemaAttribDataMemo : public CGDBEditSchemaAttribData
{
public:
	CGDBEditSchemaAttribDataMemo() {}
	CGDBEditSchemaAttribDataMemo(const SGDBEditSchemaAttribParams& Params);
	virtual ~CGDBEditSchemaAttribDataMemo() {}

	virtual void ParseDataItem(const wchar_t* szItem);

	virtual CGDBEditSchemaAttribData*	Clone() const;
	static CGDBEditSchemaAttribData*	Create(const SGDBEditSchemaAttribParams& Params);

	int32 m_nMaxLength;
};

class CGDBEditTypeMemo : public CGDBEditType
{
public:
	virtual ~CGDBEditTypeMemo() {}
	static CGDBEditType*		Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord);

	virtual bool				SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix);
	virtual bool				SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix);
	virtual bool AddValue(const wchar_t* szValue);
	virtual bool SetValue(uint32 nValue, const wchar_t* szValue);
	bool GetValue(int nValue, std::wstring& sValue);
	virtual const GUID&			GetTypeID() const;
	static const GUID s_TypeID;	// (name ours)
	virtual CGDBEditAttrib&		operator=(const CGDBEditAttrib& Other)
	{
		CGDBEditType::operator=(Other);
		return *this;
	}
	virtual const wchar_t*		GetDisplayTypeName() const { return TYPENAME_MEMO; }
	virtual const wchar_t*		GetClassTypeName() const { return TYPENAME_MEMO; }
	virtual void DeleteThis() { delete this; }
	virtual CGDBEditType*		Clone(CGDBEditRecord* pRecord);
	virtual IGDBEditTypeView*	CreateView(CGDBEditListViewList* pList);

	CGDBEditSchemaAttribDataMemo* GetMemoAttribData() { return (CGDBEditSchemaAttribDataMemo*)m_pAttribData; }
};

#endif
