// Packs the files and shows the progress and the messages. (Class name is the authors' own, member names reconstructed.)
#ifndef __ASSETBUILDERDLG_H__
#define __ASSETBUILDERDLG_H__

#include "resource.h"
#include "ProjectDirInfo.h"
#include "PackingInterface.h"
#include "AutoToolTipCtrl.h"
#include "ABRichEditCtrl.h"
#include "PathEdit.h"

class CSimpleSplitter;
class CAssetFileList;
class IAssetSourceControl;

class CAssetBuilderDlg : public CDialog
{
	DECLARE_DYNAMIC(CAssetBuilderDlg)

public:
	CAssetBuilderDlg(CWnd* pParent = NULL);
	virtual ~CAssetBuilderDlg();

	enum { IDD = IDD_ASSETBUILDER_DIALOG };

	// Set if a file could not be packed or the user cancelled
	bool		m_bFailed;
	bool		m_bPauseWhenDone;
	CString		m_sProjectFile;
	CString		m_sExtensions;
	CString		m_sPlatforms;
	bool		m_bFullRebuild;
	bool		m_bSourceControl;

	// Creates the source control object of the packing thread
	IAssetSourceControl*	CreateSourceControl();

protected:
	virtual void	DoDataExchange(CDataExchange* pDX);
	virtual BOOL	OnInitDialog();
	virtual void	OnOK();
	virtual void	OnCancel();

	// Messages of the whole build
	virtual bool	LogError(const char* pszFormat, ...);
	virtual bool	LogWarning(const char* pszFormat, ...);
	virtual bool	LogMessage(const char* pszFormat, ...);

	DECLARE_MESSAGE_MAP()

	afx_msg void	OnTimer(UINT nIDEvent);
	afx_msg void	OnSize(UINT nType, int cx, int cy);
	afx_msg void	OnTreeSelChanged(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg LRESULT	OnPackingMessage(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT	OnPackingFile(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT	OnPackingProgress(WPARAM wParam, LPARAM lParam);
	afx_msg void	OnDestroy();
	afx_msg void	OnSizing(UINT nSide, LPRECT pRect);

private:
	bool			IsPacking() const;

	void			UpdateNumErrors();
	void			UpdateNumWarnings();
	void			UpdateCurrentFile();
	void			UpdateNumFiles();
	void			UpdateTitle();

	CAssetFileList*	GatherFiles();
	HANDLE			StartPacking(CAssetFileList* pFileList);

	void			SetProgress(float fProgress);
	void			ShowMessage(EMessageSeverity eSeverity, const char* pszMessage);
	void			ShowSelectedMessages();
	void			AddItemMessage(HTREEITEM hItem, EMessageSeverity eSeverity, const char* pszMessage);
	void			AddMessage(HTREEITEM hItem, EMessageSeverity eSeverity, const char* pszMessage, const char* pszFilename, const char* pszPlatform);
	void			FreeTree();

	void			LayoutProgress(const CRect& rcArea);
	void			LayoutCurrentAsset(const CRect& rcArea);
	void			LayoutCounts(const CRect& rcArea);
	void			LayoutControls(int cx, int cy);

	void			LoadSettings();
	void			SaveSettings();

	CAutoToolTipCtrl	m_ToolTip;
	HICON				m_hIcon;
	HANDLE				m_hThread;
	uint32				m_nNumErrors;
	uint32				m_nNumWarnings;
	CString				m_sGame;
	CString				m_sCurrFile;
	CString				m_sCurrPlatform;
	HTREEITEM			m_hRootItem;
	HTREEITEM			m_hCurrItem;
	CProjectDirInfo		m_ProjectDir;
	uint32				m_nNumFiles;

	CTreeCtrl			m_ctrlTree;
	CABRichEditCtrl		m_ctrlMessages;
	CScrollBar			m_ctrlSizeGrip;
	CProgressCtrl		m_ctrlProgress;
	CButton				m_ctrlClose;
	CStatic				m_ctrlErrorsLabel;
	CStatic				m_ctrlWarningsLabel;
	CStatic				m_ctrlCurrentAsset;
	CStatic				m_ctrlFileLabel;
	CStatic				m_ctrlPlatformLabel;
	CStatic				m_ctrlProgressLabel;
	CStatic				m_ctrlFilesLabel;
	CStatic				m_ctrlNumErrors;
	CStatic				m_ctrlNumWarnings;
	CPathEdit			m_ctrlCurrFile;
	CEdit				m_ctrlCurrPlatform;
	CStatic				m_ctrlNumFiles;
	CSimpleSplitter*	m_pSplitter;
};

#endif
