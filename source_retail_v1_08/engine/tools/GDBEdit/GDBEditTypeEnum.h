// The value type Enum. (File, class, SaveToOverride and GetEnumAttribData are the authors' names; the rest is ours.)
#ifndef __GDBEDITTYPEENUM_H__
#define __GDBEDITTYPEENUM_H__

#include "GDBEditType.h"
#include "ltstrutils.h"

#define TYPENAME_ENUM	L"Enum"

class CGDBEditSchemaAttribDataEnum : public CGDBEditSchemaAttribData
{
public:
	CGDBEditSchemaAttribDataEnum() {}
	CGDBEditSchemaAttribDataEnum(const SGDBEditSchemaAttribParams& Params);
	virtual ~CGDBEditSchemaAttribDataEnum();

	virtual void ParseDataItem(const wchar_t* szItem);

	virtual CGDBEditSchemaAttribData*	Clone() const;
	static CGDBEditSchemaAttribData*	Create(const SGDBEditSchemaAttribParams& Params);

	// A string that is compared without regard to case. (The program has three such classes, for effects, enums and record links; their names are ours.)
	struct SEnumValue : public std::wstring
	{
		SEnumValue() {}
		SEnumValue(const wchar_t* sz) { std::wstring::operator=(sz); }

		bool operator==(const wchar_t* sz) const { return LTStrIEquals(c_str(), sz); }
	};

	typedef std::vector<SEnumValue> TValues;
	typedef std::vector<CGDBEditSchemaAttribDataEnum*> TDefinitions;
	static TDefinitions GetDefinitions() { return s_aDefinitions; }
	TValues m_aValues;

private:
	bool LoadEnumFile(const wchar_t* szFileName);
	template<class FILEIO> bool ParseEnumFile(FILEIO File);

	static TDefinitions s_aDefinitions;	// all that came from a schema
};

class CGDBEditTypeEnum : public CGDBEditType
{
public:
	virtual ~CGDBEditTypeEnum() {}
	static CGDBEditType*		Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord);

	virtual void Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData);
	virtual bool Validate(CValidationCore* pCore);
	virtual bool ValidateValue(const wchar_t* szValue);
	virtual bool				SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nUnused, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix);
	virtual bool				SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix);
	virtual const GUID&			GetTypeID() const;
	static const GUID s_TypeID;	// (name ours)
	virtual CGDBEditAttrib&		operator=(const CGDBEditAttrib& Other)
	{
		CGDBEditType::operator=(Other);
		return *this;
	}
	virtual const wchar_t*		GetDisplayTypeName() const { return TYPENAME_ENUM; }
	virtual bool AddValue(const wchar_t* szValue) { return CGDBEditType::AddValue(szValue); }
	virtual const wchar_t*		GetClassTypeName() const { return TYPENAME_ENUM; }
	virtual void DeleteThis() { delete this; }
	virtual CGDBEditType*		Clone(CGDBEditRecord* pRecord);
	virtual IGDBEditTypeView*	CreateView(CGDBEditListViewList* pList);

	virtual const wchar_t* GetValue(int nValue);
	virtual bool SetEnum(int nValue, const wchar_t* szValue);
	CGDBEditSchemaAttribDataEnum* GetEnumAttribData() { return (CGDBEditSchemaAttribDataEnum*)m_pAttribData; }
};

#endif
