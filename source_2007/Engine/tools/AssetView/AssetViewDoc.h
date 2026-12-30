// AssetViewDoc.h : interface of the CAssetViewDoc class
// (the names in assertions and in the type library are the authors', the others are ours)

#ifndef __ASSETVIEWDOC_H__
#define __ASSETVIEWDOC_H__

#include "StringTable.h"
#include "ToolsPlatform.h"
#include "object_bank.h"
#include "TokenStringUtils.h"
#include "AssetSourceConfig.h"
#include "AssetResource.h"
#include "AssetDependency.h"
#include "AssetProperty.h"
#include "AssetLibrarySource_ReadOnly.h"

struct CProgressEvents;

//what the views are told in UpdateAllViews
enum EUpdateHint
{
	eUpdate_All			= 0,
	eUpdate_Filter		= 1,
	eUpdate_Selection	= 2
};

//the column that a list is sorted by
struct SSortColumn
{
	int		m_nColumn;
	bool	m_bAscending;
};

//a time in seconds as text
inline void FormatTime(char* szBuffer, uint32 nBufferLen, __time64_t nTime, const char* szFormat)
{
	__time64_t nHours = nTime / 3600;
	nTime -= nHours * 3600;

	__time64_t nMinutes = nTime / 60;
	__time64_t nSeconds = nTime - nMinutes * 60;

	LTSNPrintF(szBuffer, nBufferLen, szFormat, (uint32)nHours, (uint32)nMinutes, (uint32)nSeconds);
}

//an item of the trees
class CTreeContainer
{
	DECLARE_DYNAMIC(CTreeContainer)

public:

	typedef std::vector<CAssetResource*>	TResourceList;
	typedef std::vector<CTreeContainer*>	TContainerList;

	CTreeContainer();
	~CTreeContainer();

	uint32			m_nName;		//string of the document
	CAssetResource*	m_pResource;
	bool			m_bPath;		//a part of the path of the resources, not a type

	TResourceList	m_ResourceList;
	TContainerList	m_FileList;		//files that contain resources
	TContainerList	m_FolderList;
};

class CAssetViewDoc : public CDocument
{
protected:
	CAssetViewDoc();
	DECLARE_DYNCREATE(CAssetViewDoc)

public:

	typedef CStringTableTemplate<char, CStringTableHashICompare<char> > TStringTable;

	typedef std::vector<CAssetResource*>	TResourceList;
	typedef std::vector<CAssetDependency*>	TDependencyList;
	typedef std::list<CAssetResource*>		THistoryList;

	//a file for the database
	struct SAssetFile
	{
		SAssetFile(const CString& sFile, const CString& sType) : m_sFile(sFile), m_sType(sType)	{}

		CString	m_sFile;
		CString	m_sType;
	};
	typedef std::vector<SAssetFile> TAssetFileList;

	//the icon of an extension, sorted by it
	struct SExtensionIcon
	{
		SExtensionIcon(LPCTSTR szExtension, int nIcon) : m_sExtension(szExtension), m_nIcon(nIcon)	{}

		bool operator<(LPCTSTR szExtension) const	{ return LTStrCmp(m_sExtension, szExtension) < 0; }

		CString	m_sExtension;
		int		m_nIcon;
	};
	typedef std::vector<SExtensionIcon> TIconList;

	//what the threads get
	struct SAssembleProgress
	{
		CAssetViewDoc*		m_pThis;
		CAssetSourceConfig*	m_pConfig;
		TAssetFileList*		m_pLibraryList;
		TAssetFileList*		m_pResourceList;
	};

	struct SMoveProgress
	{
		SMoveProgress(CAssetViewDoc* pThis, LPCTSTR szFolder) : m_pThis(pThis), m_szFolder(szFolder)	{}

		CAssetViewDoc*		m_pThis;
		LPCTSTR				m_szFolder;
	};

	struct SFilterProgress
	{
		CAssetViewDoc*		m_pThis;
		LPCTSTR				m_szFile;
		LPCOLESTR			m_szScript;
		LPCOLESTR			m_szEngine;
	};

	virtual ~CAssetViewDoc();

	virtual BOOL	OnNewDocument();
	virtual BOOL	OnOpenDocument(LPCTSTR lpszPathName);

	//writes the resources that pass the filter as a table
	virtual BOOL	ExportResults(LPCTSTR szFile);

	bool			Clear();

	//moves the files of the resources that pass the filter
	bool			MoveResultsToFolder(LPCTSTR szFolder);

	//the filter
	bool			FilterByFile(LPCTSTR szFile);
	bool			FilterByScript(LPCOLESTR szScript, LPCOLESTR szEngine);
	void			ClearFilter();

	//the history of the selection
	void			GoBack(CView* pSender);
	void			GoForward(CView* pSender);

	CAssetResource*	GetSelectedResource() const	{ return m_pSelected; }
	CTreeContainer*	GetRootItem() const			{ return m_pRootItem; }
	CTreeContainer*	GetTypeRootItem() const		{ return m_pTypeRootItem; }

	void SelectResource(CAssetResource* pResource, CView* pSender, bool bHistory)
	{
		if(m_pSelected == pResource)
			return;

		m_pSelected = pResource;

		if(bHistory)
		{
			m_nHistoryPos = 0;
			if(m_HistoryList.size() > m_nHistoryMax)
				m_HistoryList.pop_back();
			m_HistoryList.push_front(pResource);
		}

		UpdateAllViews(pSender, eUpdate_Selection);
	}

	//strings
	LPCTSTR GetString(uint32 nString) const
	{
		if(!m_pStringTable)
			return "";

		return m_pStringTable->GetString(nString);
	}

	uint32 AddString(LPCTSTR szString)
	{
		if(!m_pStringTable)
			return (uint32)-1;

		return m_pStringTable->AddString(szString);
	}

	uint32 GetResourceCountInternal() const		{ return (uint32)m_ResourceList.size(); }

	CAssetResource* GetResourceInternal(uint32 nResource)
	{
#line 390
		LTASSERT(nResource < m_ResourceList.size(), "Invalid resource index");
		if(nResource >= m_ResourceList.size())
			return NULL;

		return m_ResourceList[nResource];
	}

	//is the resource a file, not something inside one?
	bool IsResourceDiskFile(CAssetResource* pResource) const
	{
#line 428
		LTASSERT(pResource, "Invalid resource pointer");
		if(!pResource)
			return false;

		return ((pResource->m_nType != m_nRecordType) && (pResource->m_nType != m_nFXType) &&
				(pResource->m_nType != m_nAnimationType) && (pResource->m_nType != m_nStringIDType)) ? true : false;
	}

	bool IsResourceAnimation(CAssetResource* pResource) const
	{
#line 445
		LTASSERT(pResource, "Invalid resource pointer");
		if(!pResource)
			return false;

		return (pResource->m_nType == m_nAnimationType) ? true : false;
	}

	bool IsResourceRecord(CAssetResource* pResource) const
	{
#line 457
		LTASSERT(pResource, "Invalid resource pointer");
		if(!pResource)
			return false;

		return (pResource->m_nType == m_nRecordType) ? true : false;
	}

	bool IsResourceFX(CAssetResource* pResource) const
	{
#line 469
		LTASSERT(pResource, "Invalid resource pointer");
		if(!pResource)
			return false;

		return (pResource->m_nType == m_nFXType) ? true : false;
	}

	bool IsResourceStringID(CAssetResource* pResource) const
	{
#line 481
		LTASSERT(pResource, "Invalid resource pointer");
		if(!pResource)
			return false;

		return (pResource->m_nType == m_nStringIDType) ? true : false;
	}

	//can the file have resources in it?
	bool			IsContainerFile(LPCTSTR szFile);

	//finds a resource in a tree and the items that lead to it
	bool			FindResourceInTree(CAssetResource* pResource, CTreeContainer::TContainerList& Path, CTreeContainer* pTreeItem);

	//the icons of the trees and lists
	int				GetIconIndexForResource(CAssetResource* pResource);
	int				GetIconIndexForType(CAssetResource* pResource);
	void			GetIconIndexForFile(uint32 nFile, int& nIcon, int& nSelectedIcon);

protected:

	static HRESULT	ProgressCancelCallback(bool bCancel, void* pProgressBase);
	static HRESULT	ProgressAssembleCallback(CProgressEvents* pEvents, void* pProgressBase);
	static HRESULT	ProgressMoveCallback(CProgressEvents* pEvents, void* pProgressBase);
	static HRESULT	ProgressFilterCallback(CProgressEvents* pEvents, void* pProgressBase);

	bool			MoveResource(uint32 nName, LPCTSTR szFolder, HWND hWnd);

	//reads the database
	bool			LocateAssetFiles(SAssembleProgress* pProgressData, LPCTSTR szPath);
	bool			ShouldIncludeAssetFile(const CAssetSourceConfig::TFileTypeList& TypeList, LPCTSTR szFile, CString& sType);
	bool			AddAssetFile(TAssetFileList* pFileList, LPCTSTR szFile, LPCTSTR szType);
	bool			ParseAssetFile(CProgressEvents* pEvents, SAssembleProgress* pProgressData, LPCTSTR szFile);
	bool			ImportLibrary(LPCTSTR szFile, CAssetLibrarySourceReadOnly& Library);
	bool			ImportResourceFile(CProgressEvents* pEvents, LPCTSTR szFile, LPCTSTR szType);
	CAssetResource*	AddResource(LPCTSTR szSource, uint32 nSource, uint32 nName, uint32 nType, const CAssetLibrarySourceReadOnly::TParameterList* pParamList, bool bExists);
	bool			FindResources(uint32 nName, uint32 nType, TResourceList& ResourceList);
	bool			ConnectDependency(CAssetDependency* pDependency);
	void			CalculateEntireSize(CAssetResource* pResource, CAssetResource::SPlatformSize* pPlatformSize, CAssetResource::TResourceSet& VisitedList);

	//the trees
	bool			AddResourceToTree(CAssetResource* pResource);
	bool			AddResourceToTree(CAssetResource* pResource, CTreeContainer* pTreeItem, const TStringTokens& Tokens);
	CTreeContainer*	AddResourceTypeToTree(CAssetResource* pResource, CTreeContainer* pTreeItem);

	//the icons
	int				LoadExtensionIcon(LPCTSTR szExtension, TIconList::iterator& itPos);
	int				AddExtensionIcon(LPCTSTR szExtension, TIconList::iterator& itPos, LPCTSTR szFile, int nIndex);
	int				ExtractShellIcon(LPCTSTR szExtension, TIconList::iterator& itPos, LPCTSTR szFile, int nIndex);

	DECLARE_MESSAGE_MAP()
	DECLARE_DISPATCH_MAP()
	DECLARE_INTERFACE_MAP()

	//the methods of IAssetViewDoc
	afx_msg ULONG		GetResourceCount();
	afx_msg IDispatch*	GetResource(ULONG nResource);
	afx_msg ULONG		GetDependencyCount();
	afx_msg IDispatch*	GetDependency(ULONG nDependency);
	afx_msg ULONG		GetActivePlatform();
	afx_msg void		SetActivePlatform(ULONG nPlatform);
	afx_msg void		Back();
	afx_msg void		Forward();
	enum
	{
		dispidGetResourceCount = 1L,
		dispidGetResource = 2L,
		dispidGetDependencyCount = 3L,
		dispidGetDependency = 4L,
		dispidGetActivePlatform = 5L,
		dispidSetActivePlatform = 6L,
		dispidBack = 7L,
		dispidForward = 8L
	};

public:

	TStringTable*	m_pStringTable;

	ObjectBank<CAssetProperty, LT_MEM_TYPE_MISC>	m_PropertyBank;
	ObjectBank<CAssetResource, LT_MEM_TYPE_MISC>	m_ResourceBank;
	ObjectBank<CAssetDependency, LT_MEM_TYPE_MISC>	m_DependencyBank;
	ObjectBank<SAssetLink, LT_MEM_TYPE_MISC>		m_LinkBank;

	TResourceList	m_ResourceList;			//sorted by name
	TDependencyList	m_DependencyList;

	CTreeContainer*	m_pRootItem;
	CTreeContainer*	m_pTypeRootItem;		//with a level for the types

	//the types that are not files, strings of the document
	uint32			m_nRecordType;
	uint32			m_nFXType;
	uint32			m_nAnimationType;
	uint32			m_nStringIDType;

	bool			m_bCancel;

	CImageList		m_ImageList;
	TIconList		m_IconList;

	CAssetResource*	m_pSelected;
	uint32			m_nVisibleCount;		//the resources that pass the filter
	uint32			m_nActivePlatform;

	THistoryList	m_HistoryList;			//the newest is the first
	uint32			m_nHistoryPos;
	uint32			m_nHistoryMax;
};

#endif  // __ASSETVIEWDOC_H__
