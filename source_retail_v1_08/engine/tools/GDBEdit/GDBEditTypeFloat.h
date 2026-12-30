// The value type Float. (File, class, SaveToOverride and GetFloatAttribData are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPEFLOAT_H__
#define __GDBEDITTYPEFLOAT_H__

#include "GDBEditType.h"

#define TYPENAME_FLOAT	L"Float"

class CGDBEditSchemaAttribDataFloat : public CGDBEditSchemaAttribData
{
public:
	CGDBEditSchemaAttribDataFloat() {}
	CGDBEditSchemaAttribDataFloat(const SGDBEditSchemaAttribParams& Params);
	virtual ~CGDBEditSchemaAttribDataFloat() {}

	virtual void ParseDataItem(const wchar_t* szItem);

	virtual CGDBEditSchemaAttribData*	Clone() const;
	static CGDBEditSchemaAttribData*	Create(const SGDBEditSchemaAttribParams& Params);

	//the names of these two are ours
	float GetMin() const { return m_fMin; }
	float GetMax() const { return m_fMax; }

	float m_fMin;
	float m_fMax;
};

class CGDBEditTypeFloat : public CGDBEditType
{
public:
	virtual ~CGDBEditTypeFloat() {}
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
	virtual const wchar_t*		GetDisplayTypeName() const { return TYPENAME_FLOAT; }
	virtual const wchar_t*		GetClassTypeName() const { return TYPENAME_FLOAT; }
	virtual void DeleteThis() { delete this; }
	virtual CGDBEditType*		Clone(CGDBEditRecord* pRecord);
	virtual IGDBEditTypeView*	CreateView(CGDBEditListViewList* pList);

	virtual bool				Validate(CValidationCore* pCore);
	float						GetFloat(int nValue);
	void						SetFloat(int nValue, float fValue);
	CGDBEditSchemaAttribDataFloat* GetFloatAttribData() { return (CGDBEditSchemaAttribDataFloat*)m_pAttribData; }
};

inline float CGDBEditTypeFloat::GetFloat(int nValue)
{
	if (nValue >= 0 && (int)m_Values.GetValueList().size() > nValue)
	{
		float fValue = 0.0f;
		swscanf(CGDBEditAttrib::GetValue(nValue), L"%f", &fValue);
		return fValue;
	}
	float fDefault = static_cast<CGDBEditTypeFloat*>(m_pDefault)->GetFloat(0);
	return fDefault;
}

#endif
