// Names without assertions or runtime class records are reconstructed.
#ifndef __GDBEDITTYPEFILE_H__
#define __GDBEDITTYPEFILE_H__

#include "GDBEditType.h"

class CGDBEditSchemaAttribDataFile : public CGDBEditSchemaAttribData
{
public:
	CGDBEditSchemaAttribDataFile() {}
	virtual ~CGDBEditSchemaAttribDataFile();
	CGDBEditSchemaAttribDataFile(const SGDBEditSchemaAttribParams& Params);
	virtual CGDBEditSchemaAttribData* Clone() const;
	virtual void ParseDataItem(const wchar_t* szItem);
	static CGDBEditSchemaAttribData* Create(const SGDBEditSchemaAttribParams& Params);

	std::wstring m_sFilter;
};

class CGDBEditTypeFile : public CGDBEditType
{
public:
	virtual ~CGDBEditTypeFile() {}
	static CGDBEditType* Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pData, CGDBEditRecord* pRecord);
	virtual void Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pData);
	virtual bool AddValue(const wchar_t* szValue);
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
	virtual const wchar_t* GetFile(uint32 nValue);
	virtual bool SetFile(int nValue, const wchar_t* szValue);
	virtual bool Execute(const wchar_t* szFile);
	virtual bool ExecuteValue(uint32 nValue);

	CGDBEditSchemaAttribDataFile* GetFileAttribData() { return static_cast<CGDBEditSchemaAttribDataFile*>(m_pAttribData); }
	void MakeRelative(std::wstring& sPath);
	void MakeAbsolute(std::wstring& sPath);
};

#endif
