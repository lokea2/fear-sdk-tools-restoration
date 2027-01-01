// The manager of the open database. (Class, files and the asserted method names are the authors'; the others are ours.)
#ifndef __GDBEDITMGR_H__
#define __GDBEDITMGR_H__

#include "projectdirinfo.h"
#include "UnicodeFileParse.h"
#include "idatabasecreatormgr.h"
#include "idatabasecreatorunpackedmgr.h"
#include "GDBEditRecord.h"
#include "GDBEditSchema.h"
#include "GDBEditSourceControl.h"
#include "GDBEditSourceControlFile.h"

class CGDBEditCategory;

// The messages to the listeners of the manager
enum
{
	GDBEDIT_NOTIFY_OPENING				= 0,
	GDBEDIT_NOTIFY_OPENED				= 1,
	GDBEDIT_NOTIFY_CLOSING				= 2,
	GDBEDIT_NOTIFY_CLOSED				= 3,
	GDBEDIT_NOTIFY_REFRESHING			= 4,
	GDBEDIT_NOTIFY_REFRESHED			= 5,
	GDBEDIT_NOTIFY_SAVING				= 6,
	GDBEDIT_NOTIFY_SAVED				= 7,
	GDBEDIT_NOTIFY_PACKING				= 8,
	GDBEDIT_NOTIFY_PACKED				= 9,
	GDBEDIT_NOTIFY_LOADING_SCHEMAS		= 10,
	GDBEDIT_NOTIFY_LOADED_SCHEMAS		= 11,
	GDBEDIT_NOTIFY_LOADING_CATEGORIES	= 12,
	GDBEDIT_NOTIFY_LOADED_CATEGORIES	= 13,
	GDBEDIT_NOTIFY_LOADING_RECORDS		= 14,
	GDBEDIT_NOTIFY_LOADED_RECORDS		= 15,
	GDBEDIT_NOTIFY_SAVING_SCHEMAS		= 16,
	GDBEDIT_NOTIFY_SAVED_SCHEMAS		= 17,
	GDBEDIT_NOTIFY_SAVING_CATEGORIES	= 18,
	GDBEDIT_NOTIFY_SAVED_CATEGORIES		= 19,
	GDBEDIT_NOTIFY_PACKING_CATEGORIES	= 20,
	GDBEDIT_NOTIFY_PACKED_CATEGORIES	= 21,
	GDBEDIT_NOTIFY_PACKING_RECORDS		= 22,
	GDBEDIT_NOTIFY_PACKED_RECORDS		= 23,
	GDBEDIT_NOTIFY_PACKING_ATTRIBUTES	= 24,
	GDBEDIT_NOTIFY_PACKED_ATTRIBUTES	= 25,
	GDBEDIT_NOTIFY_CATEGORY_ADDED		= 26,
	GDBEDIT_NOTIFY_CATEGORY_DELETING	= 27,
	GDBEDIT_NOTIFY_CATEGORY_DELETED		= 28,
	GDBEDIT_NOTIFY_RECORD_ADDED			= 29,
	GDBEDIT_NOTIFY_RECORD_DELETING		= 30,
	GDBEDIT_NOTIFY_RECORD_DELETED		= 31,
	GDBEDIT_NOTIFY_CATEGORY_CREATED		= 32,
	GDBEDIT_NOTIFY_RECORD_CREATED		= 33,
	GDBEDIT_NOTIFY_RECORD_MOVING		= 34,
	GDBEDIT_NOTIFY_RECORD_MOVED			= 35,
	GDBEDIT_NOTIFY_RECORD_RENAMED		= 36,
	GDBEDIT_NOTIFY_CATEGORY_MOVING		= 37,
	GDBEDIT_NOTIFY_CATEGORY_MOVED		= 38,
	GDBEDIT_NOTIFY_CATEGORY_RENAMED		= 39,
	GDBEDIT_NOTIFY_RECORD_ADDED_TO_SOURCE_CONTROL = 40,
	GDBEDIT_NOTIFY_RECORD_CHECKED_OUT = 41,
	GDBEDIT_NOTIFY_RECORD_CHECKED_OUT_DELETE = 43,
	GDBEDIT_NOTIFY_RECORD_CHECKED_IN = 44,
	GDBEDIT_NOTIFY_RECORD_UNDO_CHECK_OUT = 45,
	GDBEDIT_NOTIFY_RECORD_GET_LATEST = 46,
	GDBEDIT_NOTIFY_CATEGORY_ADDED_TO_SOURCE_CONTROL = 47,
	GDBEDIT_NOTIFY_CATEGORY_CHECKED_OUT = 48,
	GDBEDIT_NOTIFY_CATEGORY_CHECKED_OUT_DELETE = 50,
	GDBEDIT_NOTIFY_CATEGORY_CHECKED_IN = 51,
	GDBEDIT_NOTIFY_CATEGORY_UNDO_CHECK_OUT = 52,
	GDBEDIT_NOTIFY_CATEGORY_GET_LATEST = 53,
	GDBEDIT_NOTIFY_SCHEMA_ADDED_TO_SOURCE_CONTROL = 54,
	GDBEDIT_NOTIFY_SCHEMA_CHECKED_OUT = 55,
	GDBEDIT_NOTIFY_SCHEMA_CHECKED_IN = 56,
	GDBEDIT_NOTIFY_SCHEMA_UNDO_CHECK_OUT = 57,
	GDBEDIT_NOTIFY_ATTRIB_DELETE_DEFERRED = 58,
	GDBEDIT_NOTIFY_ATTRIB_DEPRECATED	= 59,
	GDBEDIT_NOTIFY_RECORD_CHANGED		= 60,
	GDBEDIT_NOTIFY_ATTRIB_DELETED		= 62,
	GDBEDIT_NOTIFY_RECORD_REFRESHED		= 63,
	GDBEDIT_NOTIFY_SAVE_DONE			= 64,
	GDBEDIT_NOTIFY_SOURCE_CONTROL		= 65,
	GDBEDIT_NOTIFY_ENUMERATE_FILES		= 66,
	GDBEDIT_NOTIFY_CHECK_IN_FILES		= 67,
	GDBEDIT_NOTIFY_UNDO_FILES			= 68,
	GDBEDIT_NOTIFY_BUILD_CHANGED		= 69,
	GDBEDIT_NOTIFY_CHANGE_SET_SUBMITTED	= 70,
	GDBEDIT_NOTIFY_CHANGE_SET_UNDONE	= 71
};

// The steps of a build of the packed database
enum
{
	BUILD_CHECK_OUT			= 0x01,		// also asks before showing the errors
	BUILD_SYNC				= 0x02,
	BUILD_SUBMIT			= 0x04,
	BUILD_SAVE				= 0x08,
	BUILD_SHOW_MODIFIED		= 0x10
};

// The flags of a text search
enum
{
	FIND_CATEGORIES	= 0x00001,
	FIND_RECORDS	= 0x00002,
	FIND_ATTRIBUTES	= 0x00004,
	FIND_VALUES		= 0x00008,
	FIND_COMMENTS	= 0x00010,
	FIND_HELP_TEXT	= 0x00020,
	FIND_MATCH_CASE	= 0x10000,
	FIND_WHOLE_WORD	= 0x20000
};

class CSaveProgressDlg;
class CProgressEvents;
struct SOverrideContext;
struct SDependencyContext;
class CAssetLibrarySource;
class CGDBEditSchemaAttribData;
class CGDBEditTypeStructData;

class CGDBEditMgr
{
public:
	typedef std::vector<CGDBEditCategory*>	TCategoryList;
	typedef std::vector<CGDBEditSchema*>	TSchemaList;
	typedef int (*NotifyFn)(uint32 nMsg, void* pData, void* pUser);
	typedef bool (*CategoryFn)(CGDBEditCategory* pCategory, void* pUser);
	typedef bool (*RecordFn)(CGDBEditRecord* pRecord, void* pUser);
	typedef bool (*SchemaFn)(CGDBEditSchema* pSchema, void* pUser);
	typedef bool (*AttributeFn)(CGDBEditAttrib* pAttrib, void* pUser);

	struct SNotify
	{
		SNotify(NotifyFn pFn, void* pUser) : m_pFn(pFn), m_pUser(pUser) {}
		bool operator==(const SNotify& Other) const { return m_pFn == Other.m_pFn && m_pUser == Other.m_pUser; }

		NotifyFn	m_pFn;
		void*		m_pUser;
	};

	// A category or record and its handle in the packed database
	struct SPackedRef
	{
		SPackedRef() : m_pRef(NULL), m_hPacked(NULL) {}
		SPackedRef(CGDBEditRef* pRef, void* hPacked) : m_pRef(pRef), m_hPacked(hPacked)
		{
			if (m_pRef)
				m_pRef->AddRef();
		}
		SPackedRef(const SPackedRef& Other) : m_pRef(NULL), m_hPacked(NULL)
		{
			m_pRef = Other.m_pRef;
			m_hPacked = Other.m_hPacked;
			if (m_pRef)
				m_pRef->AddRef();
		}
		~SPackedRef() { if (m_pRef) m_pRef->Release(); }

		SPackedRef& operator=(const SPackedRef& Other)
		{
			if (m_pRef)
				m_pRef->Release();
			m_pRef = Other.m_pRef;
			m_hPacked = Other.m_hPacked;
			if (m_pRef)
				m_pRef->AddRef();
			return *this;
		}
		bool operator==(const CGDBEditRef* pRef) const { return m_pRef == pRef; }

		CGDBEditRef*	m_pRef;
		void*			m_hPacked;
	};
	typedef std::vector<SPackedRef>	TPackedList;

	// A new name of a category or record
	struct SRenameCategory
	{
		SRenameCategory(CGDBEditCategory* pCategory, const wchar_t* szOldName, const wchar_t* szNewName) : m_pCategory(pCategory)
		{
			m_sOldName = szOldName;
			m_sNewName = szNewName;
		}

		std::wstring		m_sOldName;
		std::wstring		m_sNewName;
		CGDBEditCategory*	m_pCategory;
	};

	struct SRenameRecord
	{
		SRenameRecord(CGDBEditRecord* pRecord, const wchar_t* szOldPath, const wchar_t* szNewPath) : m_pRecord(pRecord)
		{
			m_sOldPath = szOldPath;
			m_sNewPath = szNewPath;
		}

		std::wstring	m_sOldPath;
		std::wstring	m_sNewPath;
		CGDBEditRecord*	m_pRecord;
	};

	struct SErrorText
	{
		SErrorText(uint32 nType, const wchar_t* szName, const wchar_t* szText) : m_nType(nType)
		{
			m_sName = szName;
			m_sText = szText;
		}

		uint32			m_nType;
		std::wstring	m_sName;
		std::wstring	m_sText;
	};

	CGDBEditMgr();
	~CGDBEditMgr();

	CGDBEditSourceControl&	GetSourceControl() { return m_SourceControl; }
	CUnicodeFileParse_ReadWrite&	GetSettings() { return m_Settings; }

	bool				MatchText(const wchar_t* szText, const wchar_t* szFind, uint32 dwFlags);
	uint32				GetBuildNumber(const wchar_t* szGameServer);
	int					SetBuild(uint32 nBuild);
	bool				LoadBuild();
	bool				GetSettingsFileName(std::wstring& sFileName);
	bool				LoadSettings();
	bool				SaveSettings();

	bool				GetVirtualRecordPath(CGDBEditRecord* pRecord, std::wstring& sPath);
	bool				GetRecordPath(CGDBEditRecord* pRecord, std::wstring& sPath);
	bool				GetCategoryPath(CGDBEditCategory* pCategory, std::wstring& sPath);
	bool				IsAttributeAvailableForBuild(CGDBEditAttrib* pAttrib, uint32 nBuild);
	bool				IsAttributeModifiedForBuild(CGDBEditAttrib* pAttrib, uint32 nBuild);
	CGDBEditRecord*		FindRecordInCategory(const wchar_t* szName, CGDBEditCategory* pCategory);
	CGDBEditRecord*		FindRecord(const wchar_t* szPath, CGDBEditCategory* pParent);
	CGDBEditCategory*	FindCategory(const wchar_t* szPath, CGDBEditCategory* pParent);
	CGDBEditCategory*	FindCategoryByFile(const wchar_t* szFileName);
	CGDBEditSchema*		FindSchema(const wchar_t* szName);

	// The same search once more, inline and with a functor: categories and schemas use this one. (Both names are ours.)
	struct SSchemaName
	{
		SSchemaName(const wchar_t* szName) { m_sName = szName; }
		bool operator()(const CGDBEditSchema* pSchema) const { return LTStrIEquals(m_sName.c_str(), pSchema->GetName()); }

		std::wstring	m_sName;
	};

	CGDBEditSchema*		FindSchemaByName(const wchar_t* szName)
	{
		std::vector<CGDBEditSchema*>::iterator it = std::find_if(m_aSchemas.begin(), m_aSchemas.end(), SSchemaName(szName));
		if (it == m_aSchemas.end())
			return NULL;
		return *it;
	}
	bool				IsUniqueRecordNameInCategory(CGDBEditCategory* pCategory, const wchar_t* szName, CGDBEditRecord* pIgnore);
	bool				IsUniqueRecordName(CGDBEditCategory* pParent, const wchar_t* szName, CGDBEditRecord* pIgnore);
	bool				IsUniqueCategoryName(CGDBEditCategory* pParent, const wchar_t* szName);
	void				GetUniqueCategoryName(CGDBEditCategory* pParent, std::wstring& sName);
	void				GetUniqueRecordName(CGDBEditCategory* pParent, std::wstring& sName, CGDBEditRecord* pIgnore);
	bool				FindInCategory(CGDBEditCategory* pCategory, const wchar_t* szText, uint32 dwFlags, GDBEditFindFn pFn, void* pUser);
	bool				FindAll(const wchar_t* szText, uint32 dwFlags, GDBEditFindFn pFn, void* pUser);
	bool				ChangeAttributeBuild(CGDBEditCategory* pCategory, CGDBEditSchema* pSchema, CGDBEditAttrib* pAttrib, int nOldBuild, int nNewBuild);
	bool				ChangeAttributeBuild(CGDBEditSchema* pSchema, CGDBEditAttrib* pAttrib, int nOldBuild, int nNewBuild);
	bool				MarkAttributeAsModified(CGDBEditAttrib* pAttrib);
	bool				FindSymmetricAttribute(CGDBEditRecord* pRecordFrom, CGDBEditAttrib* pAttribFrom, CGDBEditRecord* pRecordTo, CGDBEditAttrib** ppAttribTo);
	bool				AddNewAttribute(CGDBEditAttrib* pAttrib);
	bool				UpdateSchemaRecords(CGDBEditCategory* pCategory, CGDBEditSchema* pSchema, bool bSave);
	bool				UpdateSchemaRecords(CGDBEditSchema* pSchema, bool bSave);

	// GDBEditMgr_Enumerate.cpp
	bool				EnumerateCustomFiles(GDBEditSourceControlFileFn pfnCallback, void* pUser);
	bool				EnumerateCategories(CGDBEditCategory* pCategory, CategoryFn pfnCallback, void* pUser);
	bool				EnumerateCategories(CategoryFn pfnCallback, void* pUser);
	bool				EnumerateRecords(CGDBEditCategory* pCategory, RecordFn pfnCallback, void* pUser);
	bool				EnumerateRecords(RecordFn pfnCallback, void* pUser);
	bool				EnumerateSchemas(SchemaFn pfnCallback, void* pUser);
	bool				EnumerateAttributes(CGDBEditCategory* pCategory, AttributeFn pfnCallback, void* pUser);
	bool				EnumerateAttributes(AttributeFn pfnCallback, void* pUser);
	int					Notify(uint32 nMsg, void* pData);
	bool				AddNotify(NotifyFn pFn, void* pUser);
	bool				RemoveNotify(NotifyFn pFn, void* pUser);

	// GDBEditMgr_Category.cpp
	bool				MarkChildRecordsAsModified(CGDBEditCategory* pCategory);
	bool				SaveChildRecordsAsModified(CGDBEditCategory* pCategory);
	CGDBEditCategory*	GetCategoryForRecord(CGDBEditRecord* pRecord);
	bool				DeleteCategory(CGDBEditCategory* pCategory, bool bAsk);
	bool				RenameCategory(CGDBEditCategory* pCategory, const wchar_t* szName);
	bool				RestoreCategory(CGDBEditCategory* pCategory);
	CGDBEditCategory*	LoadCategory(const wchar_t* szFileName, CGDBEditCategory* pParent);
	CGDBEditCategory*	InsertCategory(CGDBEditCategory* pParent, CGDBEditSchema* pSchema);
	bool				MoveCategory(CGDBEditCategory* pDest, CGDBEditCategory* pCategory);
	CGDBEditCategory*	CopyCategory_Clone(CGDBEditCategory* pParent, CGDBEditCategory* pSource, bool bRename);
	CGDBEditCategory*	CopyCategory_Reference(CGDBEditCategory* pParent, CGDBEditCategory* pSource, bool bRename);

	// GDBEditMgr_Defer.cpp
	bool				UpdateAttributeBuild_Schema(CGDBEditAttrib* pAttrib, int nOldBuild, int nNewBuild, int nDeleted, CGDBEditSchema* pSchema, CGDBEditSchema* pSchemaToFix, CGDBEditAttrib** ppUnused);
	static bool			ComputeDeferAttributeLocation(CGDBEditRecord* pRecord, const wchar_t* szName, uint32 nBuild, uint32* piDeferIndex);
	bool				DeleteDeferredAttribute(CGDBEditSchema* pSchema, uint32 nAttrib);
	bool				DeleteDeferredAttribute(CGDBEditTypeStructData* pStructData, uint32 nAttrib);
	bool				UpdateAttributeBuild(CGDBEditAttrib* pAttrib, int nNewBuild, int nDeleted);
	bool				DeferDeprecateAttribute_Schema(CGDBEditAttrib* pAttrib, int nBuild, CGDBEditSchema* pSchema, CGDBEditSchema* pSchemaToFix, CGDBEditSchemaAttribData** ppAttribDataToCreate);
	bool				DeferDeleteAttribute_Schema(CGDBEditAttrib* pAttrib, int nBuild, CGDBEditSchema* pSchema, CGDBEditSchema* pSchemaToFix, CGDBEditSchemaAttribData** ppAttribDataToCreate);
	bool				DeferDeprecateAttribute(CGDBEditAttrib* pAttrib, int nBuild);
	bool				DeferDeleteAttribute(CGDBEditAttrib* pAttrib, int nBuild);

	// GDBEditMgr_Dependencies.cpp
	HRESULT				SaveResources(CAssetLibrarySource& Library, CProgressEvents* pEvents, SDependencyContext* pContext, CGDBEditCategory* pCategory, uint32 nBuild);
	HRESULT				SaveDependencies(CAssetLibrarySource& Library, CProgressEvents* pEvents, SDependencyContext* pContext, CGDBEditCategory* pCategory, uint32 nBuild);
	static HRESULT		SaveDependenciesThread(CProgressEvents* pEvents, void* pUser);
	bool				SaveDependencies(const wchar_t* szFileName);

	// GDBEditMgr_Load.cpp
	void				DeleteCategoryRecords(CGDBEditCategory* pCategory);
	bool				Close();
	bool				Open(const wchar_t* szFileName);
	const wchar_t*		GetOverrideDatabasePath() const { return m_sOverridesFile.c_str(); }
	const wchar_t*		GetOverrideConstraintsPath() const { return m_sConstraintsFile.c_str(); }
	const wchar_t*		GetDatabaseName() const { return m_sName.c_str(); }
	bool				OnOpening1();	// both only return true
	bool				OnOpening2();
	bool				LocateProjectDir(const wchar_t* szFileName);
	bool				ReadDatabaseFile(const wchar_t* szFileName);
	bool				ReplaceMacros();
	bool				ResolvePath(const wchar_t* szPath, std::wstring& sResult);
	void				LoadCategoryTree(CString sPath, CGDBEditCategory* pParent);
	void				LoadCategories(CString sPath, CGDBEditCategory* pParent);
	void				LoadSchemas(CString sPath);
	void				LoadRecords(CGDBEditCategory* pCategory);
	void				ResolveSchemas();
	void				ConnectHierarchalData(CGDBEditCategory* pParent);
	void				UpdateHierarchalData(CGDBEditCategory* pParent);

	// GDBEditMgr_Pack.cpp
	bool				PackAttributes(IDatabaseCreatorMgr* pDatabaseMgr, HDATABASECREATOR hDatabase, CGDBEditCategory* pCategory, CSaveProgressDlg* pProgress, uint32 nBuild);
	bool				PackRecords(IDatabaseCreatorMgr* pDatabaseMgr, HDATABASECREATOR hDatabase, CGDBEditCategory* pCategory, CSaveProgressDlg* pProgress, uint32 nBuild);
	bool				PackCategories(IDatabaseCreatorMgr* pDatabaseMgr, HDATABASECREATOR hDatabase, CGDBEditCategory* pCategory, CSaveProgressDlg* pProgress, uint32 nBuild);
	HRECORDCREATOR		GetPackedRecord(CGDBEditRecord* pRecord);
	HRESULT				SaveOverrides(CProgressEvents* pEvents, SOverrideContext* pContext, IDatabaseCreatorUnpackedMgr* pDatabaseMgr, HDATABASECREATORUNPACKED hDatabase, CGDBEditCategory* pCategory, uint32 nBuild);
	bool				SaveOverrides(const wchar_t* szDatabase, const wchar_t* szConstraints, uint32 nBuild);
	bool				Pack(const wchar_t* szFileName, uint32 nBuild, uint32 nFlags);
	bool				Build(uint32 nFlags, const wchar_t* szFileName, uint32 nBuild);

	// GDBEditMgr_Record.cpp
	bool				RenameRecord(CGDBEditRecord* pRecord, const wchar_t* szName);
	CGDBEditRecord*		FindRecordByFile(const wchar_t* szFileName);
	bool				RestoreRecord(CGDBEditRecord* pRecord);
	CGDBEditRecord*		LoadRecord(const wchar_t* szFileName, CGDBEditCategory* pParent);
	CGDBEditRecord*		InsertRecord(CGDBEditCategory* pParent);
	bool				DeleteRecord(CGDBEditRecord* pRecord, bool bAsk);
	bool				MoveRecordVirtual(CGDBEditCategory* pDest, CGDBEditRecord* pRecord, bool bNoCheckOut);
	bool				MoveRecordToCategory(CGDBEditCategory* pDest, CGDBEditRecord* pRecord, bool bNoCheckOut);
	CGDBEditRecord*		CopyRecord_Reference(CGDBEditCategory* pParent, CGDBEditRecord* pSource, bool bRename);
	CGDBEditRecord*		CopyRecord_Clone(CGDBEditCategory* pParent, CGDBEditRecord* pSource, bool bRename);
	bool				MoveRecord(CGDBEditCategory* pDest, CGDBEditRecord* pRecord, bool bNoCheckOut);

	// GDBEditMgr_Refresh.cpp
	bool				RefreshRecord(CGDBEditRecord* pRecord);
	bool				RefreshCategory(CGDBEditCategory* pCategory, const wchar_t* szUnused);
	bool				NotifyRecordsRefreshed(CGDBEditCategory* pCategory);
	bool				Refresh();

	// GDBEditMgr_Save.cpp
	bool				SaveSchema(CGDBEditSchema* pSchema);
	bool				SaveCategory(CGDBEditCategory* pCategory, std::wstring* pPath);
	bool				SaveRecord(CGDBEditRecord* pRecord, bool bNoCheckOut);
	bool				SaveRecordTree(std::wstring sPath, CGDBEditRecord* pRecord, CSaveProgressDlg* pProgress, bool bForce);
	bool				SaveCategoryTree(std::wstring sPath, CGDBEditCategory* pCategory, CSaveProgressDlg* pProgress, bool bForce);
	void				CountCategoryTree(CGDBEditCategory* pCategory, uint32& nCategories, uint32& nRecords, uint32& nAttributes);
	bool				Save(const wchar_t* szFileName, bool bForce);
	CGDBEditSchema*		LoadSchema(const wchar_t* szFileName);

	// GDBEditMgr_Special.cpp
	void				TermSpecialCategories();
	static bool			AddSpecialCategory(CGDBEditCategory* pCategory);
	CGDBEditCategory*	FindSpecialCategory(uint32 nID);

	// GDBEditMgr_VirtualRelativeCategory.cpp
	CGDBEditCategory*	GetSystemCategory(CGDBEditCategory* pCategory);
	CGDBEditCategory*	CreateVirtualRelativeCategory(CGDBEditCategory* pParent, const wchar_t* szName);
	bool				GetVirtualRelativeCategoryOffset(CGDBEditRecord* pRecord, std::wstring& sPath);
	bool				DeleteVirtualRelativeCategory(CGDBEditCategory* pCategory, bool bAsk);
	CGDBEditCategory*	GetVirtualRelativeCategory(CGDBEditCategory* pParent, const wchar_t* szPath);

public:
	TCategoryList				m_aCategories;
	TSchemaList					m_aSchemas;
	TPackedList					m_aPackedCategories;
	TPackedList					m_aPackedRecords;
	std::vector<SNotify>		m_aNotify;
	std::wstring				m_sDirectory;
	std::wstring				m_sFileName;
	std::wstring				m_sName;
	std::wstring				m_sPackedFile;
	std::wstring				m_sStringDatabase;
	std::wstring				m_sToolsDir;
	std::wstring				m_sPostBuildStep;
	std::wstring				m_sOverridesFile;
	std::wstring				m_sConstraintsFile;
	std::wstring				m_sDatabaseID;
	GUID						m_DatabaseID;
	uint32						m_nVersion;
	uint32						m_nBuild;		// the build whose attributes are shown
	bool						m_bModified;
	bool						m_bCancelPacking;
	CUnicodeFileParse_ReadWrite	m_Settings;
	std::vector<SErrorText>		m_aErrors;
	CProjectDirInfo				m_ProjectDirInfo;
	CGDBEditSourceControl		m_SourceControl;
};

class CUnicodeFileParse_ReadWrite;

#endif
