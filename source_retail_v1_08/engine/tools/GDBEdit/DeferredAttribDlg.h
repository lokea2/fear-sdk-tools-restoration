// Lists the attributes that the schemas and structs have for other builds, and deletes them. (The class name and AddStruct are
// the authors'; the other members are reconstructed.)
#ifndef __DEFERREDATTRIBDLG_H__
#define __DEFERREDATTRIBDLG_H__

#include "GDBEditAttrib.h"

class CGDBEditSchema;
class CGDBEditTypeStructData;

class CDeferredAttribDlg : public CDialog
{
	DECLARE_DYNAMIC(CDeferredAttribDlg)
	DECLARE_MESSAGE_MAP()
public:
	// What the list of the records is sorted by
	enum
	{
		SORT_NONE,
		SORT_RECORD,
		SORT_RECORD_DESCENDING,
		SORT_TYPE,
		SORT_TYPE_DESCENDING,
		SORT_BUILD,
		SORT_BUILD_DESCENDING,
		SORT_NAME,
		SORT_NAME_DESCENDING,
		SORT_MODIFIED,
		SORT_MODIFIED_DESCENDING
	};

	// What the list of the schemas is sorted by
	enum
	{
		SORT_SCHEMA_NONE,
		SORT_SCHEMA_OWNER,
		SORT_SCHEMA_OWNER_DESCENDING,
		SORT_SCHEMA_OBJECT,
		SORT_SCHEMA_OBJECT_DESCENDING,
		SORT_SCHEMA_TYPE,
		SORT_SCHEMA_TYPE_DESCENDING,
		SORT_SCHEMA_BUILD,
		SORT_SCHEMA_BUILD_DESCENDING,
		SORT_SCHEMA_NAME,
		SORT_SCHEMA_NAME_DESCENDING
	};

	// A line of the list of the schemas
	class CItem
	{
	public:
		enum EType { TYPE_SCHEMA, TYPE_STRUCT };

		CItem(CGDBEditRef* pOwner, int nIndex, EType eType) : m_pOwner(pOwner), m_nIndex(nIndex), m_eType(eType) { m_pOwner->AddRef(); }
		virtual ~CItem() { if (m_pOwner) { m_pOwner->Release(); m_pOwner = NULL; } }

		CGDBEditSchema*			GetSchema() const { return (CGDBEditSchema*)m_pOwner; }
		CGDBEditTypeStructData*	GetStruct() const { return (CGDBEditTypeStructData*)m_pOwner; }

		CGDBEditRef*	m_pOwner;	// the schema or the data of the struct
		int				m_nIndex;	// of the attribute
		EType			m_eType;
	};

	CDeferredAttribDlg(CWnd* pParent = NULL);
	virtual ~CDeferredAttribDlg();

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	void MoveLine(CWnd* pControl, int nWidth, int nHeight);
	void MoveButton(CWnd* pControl, int nWidth, int nHeight);
	void ResizeCombo(CWnd* pControl, int nWidth, int nHeight);
	void RepositionControls(int cx, int cy);
	void SaveWindowPosition();
	void RestoreWindowPosition();
	void AddBuild(const wchar_t* szBuild);
	bool AddRecord(CGDBEditAttrib* pAttrib);
	bool AddStruct(CGDBEditTypeStructData* pStruct, CGDBEditAttrib* pAttrib, int nIndex);
	bool AddSchema(CGDBEditSchema* pSchema, uint32 nAttrib);
	void ClearRecordSort(CListCtrl& List, int& nSort);
	void ClearSchemaSort(CListCtrl& List, int& nSort);
	LRESULT SortRecords(CListCtrl& List, int& nSort, NMHEADER* pHeader);
	LRESULT SortSchemas(CListCtrl& List, int& nSort, NMHEADER* pHeader);
	void UpdateDelete();
	static int CALLBACK CompareRecords(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);
	static int CALLBACK CompareSchemas(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);
	static bool FindAttribute(CGDBEditAttrib* pAttrib, void* pUser);
	static bool FindSchema(CGDBEditSchema* pSchema, void* pUser);

	afx_msg LRESULT OnSelectRecord(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnSelectSchema(WPARAM wParam, LPARAM lParam);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnSizing(UINT nSide, LPRECT pRect);
	afx_msg void OnDestroy();
	afx_msg void OnFind();
	afx_msg void OnDelete();
	afx_msg void OnRecordActivate(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnHeaderClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDeleteSchemaItem(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDeleteRecordItem(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnSchemaClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnRecordClick(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnSchemaKey(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnRecordKey(NMHDR* pNMHDR, LRESULT* pResult);

	CSize			m_MinSize;	// the smallest size
	uint32			m_nBuild;
	int			m_nRecordSort;
	int			m_nSchemaSort;
	CComboBox	m_Build;
	CComboBox	m_Operation;
	CComboBox	m_Criteria;
	CButton		m_Find;
	CButton		m_Delete;
	CButton		m_Close;
	CScrollBar	m_Grip;
	CStatic		m_SchemaLine;
	CStatic		m_RecordLine;
	CStatic		m_RecordLabel;
	CListCtrl	m_Schemas;
	CListCtrl	m_Records;
};

#endif
