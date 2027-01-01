// Names without assertions or runtime class records are reconstructed.
#ifndef __GDBEDITTYPERECORDLINK_H__
#define __GDBEDITTYPERECORDLINK_H__

#include "GDBEditType.h"
#include "GDBEditTypeRecordLinkData.h"
#include "ltstrutils.h"

class CGDBEditTypeRecordLink : public CGDBEditType
{
public:
	CGDBEditTypeRecordLink();
	virtual ~CGDBEditTypeRecordLink();
	static CGDBEditType* Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pData, CGDBEditRecord* pRecord);
	virtual void Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pData);
	virtual const wchar_t* GetValue(uint32 nValue);
	virtual bool SetValue(uint32 nValue, const wchar_t* szValue);
	virtual bool SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nBuild, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix);
	virtual bool SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix);
	virtual bool SaveToDependency(CAssetLibrarySource& Library, uint32 nBuild, const wchar_t* szParentPath);
	virtual bool Validate(CValidationCore* pCore);
	virtual const GUID& GetTypeID() const;
	static const GUID s_TypeID;	// (name ours)
	virtual const wchar_t* GetDisplayTypeName() const;
	virtual CGDBEditAttrib& operator=(const CGDBEditAttrib& Other) { CGDBEditType::operator=(Other); return *this; }
	virtual const wchar_t* GetClassTypeName() const;
	virtual void DeleteThis() { delete this; }
	virtual CGDBEditType* Clone(CGDBEditRecord* pRecord);
	virtual IGDBEditTypeView* CreateView(CGDBEditListViewList* pList);

	CGDBEditRecord* GetValue(int nValue);
	void GetRecordPath(int nValue, std::wstring& sPath);
	CGDBEditTypeRecordLinkData* GetRecordLinkAttribData() { return static_cast<CGDBEditTypeRecordLinkData*>(m_pAttribData); }
	static const wchar_t* None() { return L"<none>"; }

private:
	int OnRecordNotify(uint32 nMsg, void* pData);
	static int NotifyLinks(uint32 nMsg, void* pData);
	static int OnDatabaseNotify(uint32 nMsg, void* pData, void* pUser);
	bool IsKeptValue(const wchar_t* szValue);
	void RemoveKeptValue(const wchar_t* szValue);
	void AddKeptValue(const wchar_t* szValue);

	// A string that is compared without regard to case. (The program has three such classes, for effects, enums and record links; their names are ours.)
	struct SKeptValue : public std::wstring
	{
		SKeptValue() {}
		SKeptValue(const wchar_t* sz) { std::wstring::operator=(sz); }

		bool operator==(const wchar_t* sz) const { return LTStrIEquals(c_str(), sz); }
	};

	typedef std::vector<SKeptValue> TKeptValues;
	TKeptValues m_aKeptValues;	// values without a record that the user did not want to change
};

#endif
