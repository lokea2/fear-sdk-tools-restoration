// An attribute of a record: the base of all value types. (The names of the class, GetValue, IsValueSet, GetValueArray,
// LoadFromFile, SaveToOverride, GetChildBuildRange and SetDefaultRecord are the authors'; the others are ours.)
#ifndef __GDBEDITATTRIB_H__
#define __GDBEDITATTRIB_H__

#include <string>
#include <vector>
#include "idatabasecreatormgr.h"
#include "idatabasecreatorunpackedmgr.h"
#include "GDBEditRef.h"
#include "GDBEditValueArray.h"
#include "GDBEditSchemaAttribData.h"

class CAssetLibrarySource;
class CValidationCore;
class CGDBEditAttrib;
class CGDBEditRecord;
class CGDBEditListViewList;
class IGDBEditTypeView;
class IUnicodeFileParse;
class CUnicodeFileParse_ReadOnly;

class CGDBEditFindItem;
class CGDBEditListViewList;
typedef bool (*GDBEditFindFn)(CGDBEditFindItem Item, void* pUser);
typedef bool (*GDBEditFindValueFn)(CGDBEditAttrib* pAttrib, int nValue, void* pUser);

class CValidationCore;

class CGDBEditAttrib : public CGDBEditRef
{
public:
	CGDBEditAttrib();
	virtual ~CGDBEditAttrib() = 0;

	virtual bool			CheckOut();
	virtual void			Init(const wchar_t* szDefault, CGDBEditSchemaAttribData* pSchemaData);
	virtual void			GetSectionName(CString& sSection, const wchar_t* szPrefix)
	{
		if (m_nBuild == 0)
		{
			if (szPrefix && szPrefix[0])
				sSection.Format(L"%s.%s", szPrefix, GetName());
			else
				sSection.Format(L"Attrib.%s", GetName());
		}
		else
		{
			if (szPrefix && szPrefix[0])
				sSection.Format(L"%s.%s.%d", szPrefix, GetName(), m_nBuild);
			else
				sSection.Format(L"Attrib.%s.%d", GetName(), m_nBuild);
		}
	}
	virtual void			GetPathName(CString& sPath, const wchar_t* szPrefix)
	{
		if (szPrefix && szPrefix[0])
			sPath.Format(L"%s.%s", szPrefix, GetName());
		else
			sPath = GetName();
	}
	virtual void			Term();

	virtual const wchar_t*	GetName() const { return m_sName.c_str(); }
	virtual void			SetName(const wchar_t* szName) { m_sName = szName; }
	virtual const wchar_t*	GetComment() const { return m_sComment.c_str(); }
	virtual bool			SetComment(const wchar_t* szComment);
	virtual const wchar_t*	GetLockUser() const { return m_sLockUser.c_str(); }
	virtual void			SetLockUser(const wchar_t* szUser)
	{
		if (szUser)
		{
			m_sLockUser = szUser;
			m_bLocked = true;
		}
		else
		{
			m_sLockUser = L"";
			m_bLocked = false;
		}
	}
	virtual void			GetHelp(CGDBEditListViewList* pList, CString& sText);
	virtual bool			IsInherited() const { return m_bInherit; }
	virtual bool			IsOverride() const { return m_bOverride; }
	virtual void			SetInherited(bool bInherit, bool bInit) { m_bInherit = bInherit; }

	virtual bool			GetBuildRange(int& nFirst, int& nLast);
	virtual bool			GetChildBuildRange(CGDBEditAttrib* pAttrib, int& nFirst, int& nLast);
	virtual int				IsChildDeferred(CGDBEditAttrib* pChildAttrib) { return 0; }

	virtual bool			AddValue(const wchar_t* szValue);
	virtual bool			InsertValue(uint32 nValue, const wchar_t* szValue);
	virtual bool			SetValue(uint32 nValue, const wchar_t* szValue);
	virtual bool			DeleteValue(uint32 nValue);
	virtual const wchar_t*	GetValue(uint32 nValue);
	virtual bool			ValidateValue(const wchar_t* szValue) { return true; }
	virtual bool			MoveValueUp(int nValue);
	virtual bool			MoveValueDown(int nValue);
	virtual uint32			GetNumValues() { return GetValueArray().GetNumValues(); }

	virtual int				FindChild(CGDBEditAttrib* pChild, int* pValue) { return -1; }
	virtual CGDBEditAttrib*	GetChildByID(int nValue, GUID id) { return NULL; }
	virtual CGDBEditAttrib*	GetChild(int nValue, int nChild) { return NULL; }
	virtual void			SetParentRecord(CGDBEditRecord* pRecord);
	virtual bool			LoadFromFile(CGDBEditRecord* pRecord, CGDBEditAttrib* pParent, CUnicodeFileParse_ReadOnly* pFile, const wchar_t* szSection);
	virtual bool			LoadFromFile(CGDBEditRecord* pRecord, CGDBEditAttrib* pParent, CUnicodeFileParse_ReadOnly* pFile);
	virtual bool			SaveToFile(IUnicodeFileParse* pFile, const wchar_t* szPrefix);
	virtual bool			SaveToPacked(IDatabaseCreatorMgr* pDatabaseMgr, HRECORDCREATOR hRecord, uint32 nBuild, HATTRIBUTECREATOR* phAttribute, const wchar_t* szPrefix) = 0;
	virtual bool			SaveToOverride(IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, const wchar_t* szParentPath, const wchar_t* szPrefix) = 0;
	virtual bool			SaveToDependency(CAssetLibrarySource& Library, uint32 nBuild, const wchar_t* szParentPath) { return true; }
	virtual bool			Validate(CValidationCore* pCore) { return true; }
	virtual const GUID&		GetTypeID() const = 0;
	virtual bool			Find(const wchar_t* szText, uint32 dwFlags, GDBEditFindFn pFn, void* pUser);
	virtual CGDBEditAttrib&	operator=(const CGDBEditAttrib& Other);
	virtual bool			IsSame(const CGDBEditAttrib* pOther) { return m_nBuild == pOther->m_nBuild && m_ID == pOther->m_ID; }
	virtual bool			DeferDeprecateAttribute(CGDBEditAttrib* pAttribChild, int nBuild) { return false; }
	virtual bool			DeferDeleteAttribute(CGDBEditAttrib* pAttribChild, int nBuild) { return false; }
	virtual bool			EnumerateChildren(bool (*pFn)(CGDBEditAttrib* pAttrib, void* pUser), void* pUser) { return true; }
	virtual void			OnNotify(uint32 n1, uint32 n2, uint32 n3, uint32 n4, uint32 n5) {}

	bool					IsValueSet(uint32 nValue);
	bool					IsDefaultValue(uint32 nValue);
	CGDBEditValueArray&		GetValueArray();
	CGDBEditRecord*			GetOwnerRecord();
	void					GetFullName(CString& sName, const wchar_t* szSeparator);	// with the structs around it (our name)

	GUID	GetID() const { return m_ID; }
	bool	IsLocked() const { return m_bLocked; }
	bool	IsReadOnly() const { return m_bLocked || IsInherited(); }
	bool	IsPlaceHolder() const { return m_bPlaceHolder; }
	bool	IsTodo() const { return m_bTodo; }
	bool	IsModified() const { return m_bModified; }

	bool	SetModified(bool bModified);
	bool	SetPlaceHolder(bool bSet);
	bool	SetOverride(bool bSet);
	bool	SetTodo(bool bSet);

	CGDBEditRecord* GetParentRecord() const { return m_pParentRecord; }
	CGDBEditAttrib* GetParentAttrib() const { return m_pParentAttrib; }	// this one, GetDefault and GetBuild: our names
	CGDBEditAttrib* GetDefault() const { return m_pDefault; }
	int GetBuild() const { return m_nBuild; }
	CGDBEditSchemaAttribData* GetAttribData() const { return m_pAttribData; }	// the authors' name (assert)
	void	SetSchemaData(CGDBEditSchemaAttribData* pSchemaData);

	void	SetParentAttrib(CGDBEditAttrib* pParent);

	void	SetDefaultRecord(CGDBEditAttrib* pDefault)
	{
#line 239
		LTASSERT(pDefault, "CGDBEditAttrib::SetDefaultRecord");
		if (!pDefault)
			return;
		pDefault->AddRef();
		if (m_pDefault && m_pDefault != this)
			m_pDefault->Release();
		m_pDefault = pDefault;
		if (m_pDefault != this)
			m_pDefault->AddRef();
		pDefault->Release();
	}

public:
	uint32							m_dwFlags;
	std::wstring					m_sName;
	std::wstring					m_sComment;
	std::wstring					m_sLockUser;
	std::vector<CGDBEditRef*>		m_aUnknown96;
	CGDBEditValueArray				m_Values;
	CGDBEditRecord*					m_pParentRecord;
	CGDBEditAttrib*					m_pParentAttrib;
	int								m_nBuild;
	bool							m_bInherit;
	bool							m_bLocked;
	bool							m_bOverride;
	bool							m_bPlaceHolder;
	bool							m_bTodo;
	bool							m_bModified;
	CGDBEditAttrib*					m_pDefault;
	GUID							m_ID;
	CGDBEditSchemaAttribData*		m_pAttribData;
};

#endif
