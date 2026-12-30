//------------------------------------------------------------------
// WorldStreamDlg.h
//
// The window with the streaming regions of the level. It compiles them, and shows the resources that every region needs.
//------------------------------------------------------------------
#ifndef __WORLDSTREAMDLG_H__
#define __WORLDSTREAMDLG_H__

class CRegionDoc;
class CStreamingData;
class CStreamingRegion;
class CLinkingRegion;
class CStreamingDlgSource;

class CWorldStreamDlg : public CDialog
{
	DECLARE_DYNAMIC(CWorldStreamDlg)

public:

	CWorldStreamDlg(CWnd* pParent = NULL);
	virtual ~CWorldStreamDlg();

	enum { IDD = IDD_WORLD_STREAM_DLG };

	//lets the dialog drop its references into a document that is about to close
	void	NotifyDocumentClosed(CRegionDoc* pDoc);

protected:

	friend class CStreamingDlgSource;

	//how bad a value or a message is
	enum ESeverity
	{
		eSeverity_None,
		eSeverity_Warning,
		eSeverity_Error,
	};

	//the data of the items in the lists
	struct SRegionItem
	{
		SRegionItem(uint32 nSeverity, const char* pszName, uint32 nSize, CStreamingRegion* pRegion) :
			m_nSeverity(nSeverity), m_sName(pszName), m_nSize(nSize), m_pRegion(pRegion)	{}

		uint32				m_nSeverity;
		CString				m_sName;
		uint32				m_nSize;
		CStreamingRegion*	m_pRegion;
	};

	struct SLinkItem
	{
		SLinkItem(uint32 nSeverity, const char* pszName, uint32 nSize, CLinkingRegion* pLink) :
			m_nSeverity(nSeverity), m_sName(pszName), m_nSize(nSize), m_pLink(pLink)		{}

		uint32				m_nSeverity;
		CString				m_sName;
		uint32				m_nSize;
		CLinkingRegion*		m_pLink;
	};

	struct SResourceItem
	{
		SResourceItem(const char* pszName, uint32 nSize, uint32 nGeometryRefs, uint32 nAssetListRefs, uint32 nObjectRefs, bool bPromoted) :
			m_sName(pszName), m_nSize(nSize), m_nGeometryRefs(nGeometryRefs), m_nAssetListRefs(nAssetListRefs),
			m_nObjectRefs(nObjectRefs), m_bPromoted(bPromoted)								{}

		CString				m_sName;
		uint32				m_nSize;
		uint32				m_nGeometryRefs;
		uint32				m_nAssetListRefs;
		uint32				m_nObjectRefs;
		bool				m_bPromoted;
	};

	struct SCompilerItem
	{
		SCompilerItem(uint32 nSeverity, const char* pszObject, const char* pszIssue, uint32 nSourceID) :
			m_nSeverity(nSeverity), m_sObject(pszObject), m_sIssue(pszIssue), m_nSourceID(nSourceID)	{}

		uint32				m_nSeverity;
		CString				m_sObject;
		CString				m_sIssue;
		uint32				m_nSourceID;
	};

	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	OnInitDialog();

	//moves the controls
	void	UpdateLayout(int cx, int cy);
	void	LayoutRegions(const CRect& rcArea);
	void	LayoutInfo(const CRect& rcArea);
	void	LayoutCompiler(const CRect& rcArea);

	//the window and the columns in the registry
	void	Load();
	void	Save();

	//the region that is displayed
	CStreamingRegion*	GetRegion() const	{ return m_pRegion; }

	//compares a size with its limit
	uint32	GetSeverity(uint32 nValue, uint32 nLimit)
	{
		if(nValue > nLimit)
			return eSeverity_Error;

		return (nLimit - (uint32)(nLimit * 0.2f)) < nValue;
	}

	//selects the object in the level
	void	SelectObject(uint32 nID);

	//the lists
	bool	AddRegion(const char* pszName, uint32 nSize, CStreamingRegion* pRegion, uint32 nSeverity);
	bool	RemoveRegion(CStreamingRegion* pRegion);
	bool	AddLink(const char* pszName, uint32 nSize, CLinkingRegion* pLink, uint32 nSeverity);
	bool	RemoveLink(CLinkingRegion* pLink);
	bool	AddResource(const char* pszName, uint32 nSize, uint32 nGeometryRefs, uint32 nAssetListRefs, uint32 nObjectRefs, bool bPromoted);
	bool	AddCompilerMessage(const char* pszIssue, const char* pszObject, uint32 nSourceID, uint32 nSeverity);

	bool	ClearRegions()		{ return m_RegionList.DeleteAllItems() == TRUE; }
	bool	ClearLinks()		{ return m_LinkList.DeleteAllItems() == TRUE; }
	bool	ClearResources()	{ return m_ResourceList.DeleteAllItems() == TRUE; }
	bool	ClearCompiler()		{ return m_CompilerList.DeleteAllItems() == TRUE; }

	//the texts
	bool	SetIcon(CStatic& Icon, uint32 nSeverity);
	bool	SetResourceSize(uint32 nSize, uint32 nSeverity);
	bool	SetMaximumSize(uint32 nSize, uint32 nSeverity);
	bool	SetLargestLinked(uint32 nSize, uint32 nSeverity);
	bool	SetConvexRegions(uint32 nCount, uint32 nSeverity);
	bool	SetMaximumLinked(uint32 nSize);
	bool	SetMaximumGlobal(uint32 nSize);
	bool	SetTotalResources(uint32 nSize);
	bool	SetNumErrors(uint32 nCount);
	bool	SetNumWarnings(uint32 nCount);

	//empties the lists
	bool	ClearRegionList();
	bool	ClearLinkList();
	bool	ClearResourceList();
	bool	ClearCompilerList();

	//shows a region
	void	SetRegion(CStreamingRegion* pRegion);
	bool	SetRegionData(SRegionItem* pStream);
	void	UpdateResources();
	void	Clear();

	//sorting
	void	ClearRegionSort(CListCtrl* pList, uint32 nSort);
	void	ClearResourceSort(CListCtrl* pList, uint32 nSort);
	void	ClearCompilerSort(CListCtrl* pList, uint32 nSort);
	static int CALLBACK	SortRegionList(LPARAM lParam1, LPARAM lParam2, LPARAM lSort);
	static int CALLBACK	SortResourceList(LPARAM lParam1, LPARAM lParam2, LPARAM lSort);
	static int CALLBACK	SortCompilerList(LPARAM lParam1, LPARAM lParam2, LPARAM lSort);

	afx_msg void	OnSize(UINT nType, int cx, int cy);
	afx_msg void	OnSizing(UINT nSide, LPRECT pRect);
	afx_msg void	OnActivateRegion(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnSortRegions(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnChangeRegion(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnDeleteRegion(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnActivateLink(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnSortLinks(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnDeleteLink(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnSortResources(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnActivateResource(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnDeleteResource(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnChangeFilter();
	afx_msg void	OnSortCompiler(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnDeleteCompiler(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnActivateCompiler(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnButtonSpreadsheet();
	afx_msg void	OnButtonSelect();
	afx_msg void	OnButtonRebuild();
	afx_msg void	OnBeginTrack(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void	OnDestroy();

	DECLARE_MESSAGE_MAP()

	HICON				m_hErrorIcon;
	HICON				m_hWarningIcon;
	CImageList			m_ImageList;

	CListCtrl           m_RegionList;
	CListCtrl           m_ResourceList;
	CListCtrl           m_LinkList;
	CListCtrl           m_CompilerList;
	CComboBox           m_FilterCombo;
	CStatic             m_RegionTitle;
	CStatic             m_ResourceTitle;
	CStatic             m_LinkTitle;
	CStatic             m_InfoTitle;
	CStatic             m_LimitTitle;
	CStatic             m_CompilerTitle;
	CStatic             m_FilterLabel;
	CButton             m_SpreadsheetButton;
	CButton             m_SelectButton;
	CButton             m_RebuildButton;
	CScrollBar          m_SizeGrip;
	CStatic             m_ResourceSizeLabel;
	CStatic             m_MaximumSizeLabel;
	CStatic             m_LargestLinkedLabel;
	CStatic             m_ConvexRegionsLabel;
	CStatic             m_MaximumLinkedLabel;
	CStatic             m_MaximumGlobalLabel;
	CStatic             m_TotalResourcesLabel;
	CStatic             m_ResourceSize;
	CStatic             m_MaximumSize;
	CStatic             m_LargestLinked;
	CStatic             m_ConvexRegions;
	CStatic             m_MaximumLinked;
	CStatic             m_MaximumGlobal;
	CStatic             m_TotalResources;
	CStatic             m_ErrorsLabel;
	CStatic             m_WarningsLabel;
	CStatic             m_StatusText;
	CStatic             m_NumErrors;
	CStatic             m_NumWarnings;
	CStatic             m_ResourceSizeIcon;
	CStatic             m_MaximumSizeIcon;
	CStatic             m_LargestLinkedIcon;
	CStatic             m_ConvexRegionsIcon;
	CStatic             m_ErrorIcon;
	CStatic             m_WarningIcon;

	uint32				m_nRegionSort;
	uint32				m_nLinkSort;
	uint32				m_nResourceSort;
	uint32				m_nCompilerSort;

	CRegionDoc*			m_pDoc;
	CStreamingData*		m_pData;
	CStreamingRegion*	m_pRegion;
};

CWorldStreamDlg* GetWorldStreamDlg();

#endif // __WORLDSTREAMDLG_H__
