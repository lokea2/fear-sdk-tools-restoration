// Names without assertions or runtime class records are reconstructed.
#ifndef __GDBEDITTYPESTRINGID_H__
#define __GDBEDITTYPESTRINGID_H__

#include "GDBEditType.h"
#include "iltinstream.h"
#include "istringeditmgr.h"

int TermStringIDs();

class CGDBEditSchemaAttribDataStringID : public CGDBEditSchemaAttribData
{
public:
	CGDBEditSchemaAttribDataStringID() {}
	CGDBEditSchemaAttribDataStringID(const SGDBEditSchemaAttribParams& Params);
	virtual ~CGDBEditSchemaAttribDataStringID() {}
	virtual CGDBEditSchemaAttribData* Clone() const;
	static CGDBEditSchemaAttribData* Create(const SGDBEditSchemaAttribParams& Params);
	static bool s_bDatabaseNotify;
};

class CGDBEditTypeStringID : public CGDBEditType
{
public:
	virtual ~CGDBEditTypeStringID() {}
	static CGDBEditType* Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pData, CGDBEditRecord* pRecord);
	virtual void Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pData);
	virtual bool SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nBuild, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix);
	virtual bool SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix);
	virtual bool SaveToDependency(CAssetLibrarySource& Library, uint32 nBuild, const wchar_t* szParentPath);
	virtual bool Validate(CValidationCore* pCore);
	virtual const GUID& GetTypeID() const;
	static const GUID s_TypeID;	// (name ours)
	virtual CGDBEditAttrib& operator=(const CGDBEditAttrib& Other) { CGDBEditType::operator=(Other); return *this; }
	virtual const wchar_t* GetDisplayTypeName() const;
	virtual const wchar_t* GetClassTypeName() const;
	virtual void DeleteThis() { delete this; }
	virtual CGDBEditType* Clone(CGDBEditRecord* pRecord);
	virtual IGDBEditTypeView* CreateView(CGDBEditListViewList* pList);

	static IStringEditMgr* GetStringEditMgr();
	static HSTRINGEDIT GetStringDatabase();
	CGDBEditSchemaAttribDataStringID* GetStringIDAttribData() { return static_cast<CGDBEditSchemaAttribDataStringID*>(m_pAttribData); }
};

#endif
