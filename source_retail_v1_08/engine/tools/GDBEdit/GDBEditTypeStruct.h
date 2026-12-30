// The value type Struct: each value is a list of attributes. (File, class, GetAttributePointerList, GetStructAttribData and the
// names in the asserts are the authors'; the rest is ours.)
#ifndef __GDBEDITTYPESTRUCT_H__
#define __GDBEDITTYPESTRUCT_H__

#include "GDBEditType.h"
#include "GDBEditTypeStructData.h"

#define TYPENAME_STRUCT	L"Struct"

class CGDBEditTypeStruct : public CGDBEditType
{
public:
	typedef std::vector<CGDBEditType*>		TAttributeList;
	typedef std::vector<TAttributeList*>	TAttributePointerList;

	CGDBEditTypeStruct() {}
	virtual ~CGDBEditTypeStruct();

	static CGDBEditType*		Create(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData, CGDBEditRecord* pRecord);

	virtual void				Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData);
	virtual void				GetSectionName(CString& sSection, const wchar_t* szPrefix)
	{
		if (szPrefix && szPrefix[0])
		{
			int nBuild = m_nBuild;
			sSection.Format(L"%s.%s.%d", szPrefix, GetName(), nBuild);
			return;
		}
		int nBuild = m_nBuild;
		sSection.Format(L"Attrib.%s.%d", GetName(), nBuild);
	}
	virtual void				GetHelp(CGDBEditListViewList* pList, CString& sText);
	virtual bool				IsOverride() const;
	virtual void				SetInherited(bool bInherit, bool bInit);
	virtual bool				GetChildBuildRange(CGDBEditAttrib* pAttrib, int& nFirst, int& nLast);
	virtual int					IsChildDeferred(CGDBEditAttrib* pChildAttrib);
	virtual bool				AddValue(const wchar_t* szValue);
	virtual bool				InsertValue(uint32 nValue, const wchar_t* szValue);
	virtual bool				SetValue(uint32 nValue, const wchar_t* szValue);
	virtual bool				DeleteValue(uint32 nValue);
	virtual const wchar_t*		GetValue(uint32 nValue) { return L""; }
	virtual bool				MoveValueUp(int nValue);
	virtual bool				MoveValueDown(int nValue);
	virtual uint32				GetNumValues() { return GetAttributePointerList().size(); }
	virtual int					FindChild(CGDBEditAttrib* pChild, int* pValue);
	virtual CGDBEditAttrib*		GetChildByID(int nValue, GUID id);
	virtual CGDBEditAttrib*		GetChild(int nValue, int nChild);
	virtual void				SetParentRecord(CGDBEditRecord* pRecord);
	virtual bool				LoadFromFile(CGDBEditRecord* pRecord, CGDBEditAttrib* pParent, CUnicodeFileParse_ReadOnly* pFile, const wchar_t* szSection);
	virtual bool				SaveToFile(IUnicodeFileParse* pFile, const wchar_t* szPrefix);
	virtual bool				SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nBuild, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix);
	virtual bool				SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix);
	virtual bool				SaveToDependency(CAssetLibrarySource& Library, uint32 nBuild, const wchar_t* szParentPath);
	virtual bool				Validate(CValidationCore* pCore);
	virtual const GUID&			GetTypeID() const;
	static const GUID s_TypeID;	// (name ours)
	virtual bool				Find(const wchar_t* szText, uint32 dwFlags, GDBEditFindFn pFn, void* pUser);
	virtual CGDBEditAttrib&		operator=(const CGDBEditAttrib& Other)
	{
		CGDBEditType::operator=(Other);
		return *this;
	}
	virtual bool				DeferDeprecateAttribute(CGDBEditAttrib* pAttribChild, int nBuild);
	virtual bool				DeferDeleteAttribute(CGDBEditAttrib* pAttribChild, int nBuild);
	virtual bool				EnumerateChildren(bool (*pFn)(CGDBEditAttrib* pAttrib, void* pUser), void* pUser);
	virtual void				OnNotify(uint32 n1, uint32 n2, uint32 n3, uint32 n4, uint32 n5);
	virtual const wchar_t*		GetDisplayTypeName() const { return TYPENAME_STRUCT; }
	virtual const wchar_t*		GetClassTypeName() const { return TYPENAME_STRUCT; }
	virtual void DeleteThis() { delete this; }
	virtual CGDBEditType*		Clone(CGDBEditRecord* pRecord);
	virtual IGDBEditTypeView*	CreateView(CGDBEditListViewList* pList);

	virtual TAttributePointerList&	GetAttributePointerList() { return IsInherited() ? m_aInherited : m_aValues; }
	virtual bool				InsertAttributeList(int nValue, TAttributeList* pList);

	CGDBEditTypeStructData*		GetStructAttribData() const { return (CGDBEditTypeStructData*)m_pAttribData; }

private:
	bool	ComputeDeferAttributeLocation(CGDBEditStructFile* pStructFile, const wchar_t* szName, uint32 nBuild, uint32* piDeferIndex);
	void	RecreateViews();
	void	DeleteInherited();
	void	CreateInherited(CGDBEditRecord* pRecord, uint32 nValues);
	void	UpdateInherited(CGDBEditRecord* pRecord, uint32 nValues);

	TAttributePointerList	m_aValues;
	TAttributePointerList	m_aInherited;	// while the values come from the parent record
};

#endif
