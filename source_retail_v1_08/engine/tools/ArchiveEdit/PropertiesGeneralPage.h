// CPropertiesGeneralPage: name, sizes and compression of the selected files or of a folder
#ifndef __PROPERTIESGENERALPAGE_H__
#define __PROPERTIESGENERALPAGE_H__

class CArchiveEditDoc;

class CPropertiesGeneralPage : public CPropertyPage
{
	DECLARE_DYNAMIC(CPropertiesGeneralPage)

public:
	// pszFolder: the folder the files are all of; NULL for a selection of files
	CPropertiesGeneralPage(CArchiveEditDoc* pDoc, const std::vector<CString>* pFiles, LPCTSTR pszDirectory, int nFolders, LPCTSTR pszFolder = NULL, UINT nIDTemplate = IDD_PROPERTIES_GENERAL);
	virtual ~CPropertiesGeneralPage();

	enum { IDD = IDD_PROPERTIES_GENERAL };

	virtual BOOL	OnApply();
	virtual BOOL	OnSetActive();

protected:
	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	OnInitDialog();
	afx_msg void	OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	afx_msg void	OnCompression();
	DECLARE_MESSAGE_MAP()

	bool			LoadSingleFile();
	bool			InitFiles();
	bool			InitFolder();

	CArchiveEditDoc*			m_pDocument;
	const std::vector<CString>*	m_pFiles;
	std::wstring				m_sDirectory;
	std::wstring				m_sFolder;
	int							m_nFolders;
	HICON						m_hIcon;
	bool						m_bFolder;
	int							m_nCompression;
	int							m_nLevel;
	CEdit						m_NameEdit;
	CEdit						m_LocationEdit;
	CStatic						m_IconStatic;
	CStatic						m_TypeStatic;
	CStatic						m_PackedSizeStatic;
	CStatic						m_SizeStatic;
	CStatic						m_RatioStatic;
	CStatic						m_CompressionStatic;
	CButton						m_CompressionCheck;
	CSliderCtrl					m_LevelSlider;
	CStatic						m_ContentsStatic;
};

#endif
