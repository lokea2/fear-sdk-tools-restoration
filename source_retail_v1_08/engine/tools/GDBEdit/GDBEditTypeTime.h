// The value type Integer. (File, class, SaveToOverride and GetTimeAttribData are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPETIME_H__
#define __GDBEDITTYPETIME_H__

#include "GDBEditType.h"

#define TYPENAME_TIME	L"Time"

class CGDBEditSchemaAttribDataTime : public CGDBEditSchemaAttribData
{
public:
	CGDBEditSchemaAttribDataTime() {}
	CGDBEditSchemaAttribDataTime(const SGDBEditSchemaAttribParams& Params);
	virtual ~CGDBEditSchemaAttribDataTime() {}

	virtual void ParseDataItem(const wchar_t* szItem);

	virtual CGDBEditSchemaAttribData*	Clone() const;
	static CGDBEditSchemaAttribData*	Create(const SGDBEditSchemaAttribParams& Params);

	bool m_bAllowNegative;
};

class CGDBEditTypeTime : public CGDBEditType
{
public:
	virtual ~CGDBEditTypeTime() {}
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
	virtual const wchar_t*		GetDisplayTypeName() const { return TYPENAME_TIME; }
	virtual const wchar_t*		GetClassTypeName() const { return TYPENAME_TIME; }
	virtual void DeleteThis() { delete this; }
	virtual CGDBEditType*		Clone(CGDBEditRecord* pRecord);
	virtual IGDBEditTypeView*	CreateView(CGDBEditListViewList* pList);

	bool						IsValidTime(int32 nTime);
	int32						GetTime(int nValue);
	void						SetTime(int nValue, int32 nTime);
	void						SplitTime(int32 nTime, int& nHours, int& nMinutes, int& nSeconds, int& nMilliseconds);	// our name
	CGDBEditSchemaAttribDataTime* GetTimeAttribData() { return (CGDBEditSchemaAttribDataTime*)m_pAttribData; }
};

inline int32 CGDBEditTypeTime::GetTime(int nValue)
{
	if (nValue < 0 || (int)m_Values.GetValueList().size() <= nValue)
		return static_cast<CGDBEditTypeTime*>(m_pDefault)->GetTime(0);
	int32 nTime = 0;
	swscanf(CGDBEditAttrib::GetValue(nValue), L"%d", &nTime);
	return nTime;
}

#endif
