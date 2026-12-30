#ifndef __BASEIMGDLG_H__
#define __BASEIMGDLG_H__

#include "baserezdlg.h"
#include "gdisurface.h"
#include "previewctrl.h"
#include "simplesplitter.h"
#include "SimpleSplitterMgr.h"

/////////////////////////////////////////////////////////////////////////////
// CBaseImgDlg dialog

class CBaseImgDlg : public CBaseRezDlg
{
public:
	CBaseImgDlg();
	virtual ~CBaseImgDlg();

	void DoShowThumbnails(bool bShow);
	bool UpdateThumbnails();
	static bool UpdateNextThumbnail();

	void InitBaseImgDlg(CListCtrl* pItemList, CTreeCtrl* pTree, CWnd* pPreview,
		uint32 nDefaultIcon);
	void InitBaseImgDlg(CListCtrl* pItemList, CTreeCtrl* pTree, uint32 nDefaultIcon)
	{
		InitBaseImgDlg(pItemList, pTree, NULL, nDefaultIcon);
	}

	virtual void PopulateList();

protected:
	virtual bool RenderIcon(HDC BlitTo, uint32 nXOff, uint32 nImgSize, uint32 nItem) = 0;
	virtual void SaveLayout() {}
	virtual void LoadLayout() {}

	float m_fTreeTop, m_fTreeHeight;
	float m_fListTop, m_fListHeight;
	float m_fPreviewTop, m_fPreviewHeight;
	CRect m_ImageRect;
	bool m_bShowThumbnails;
	uint32 m_nDefaultIcon;
	CListCtrl* m_pListCtrl;
	HWND m_hList;
	CImageList* m_pTreeIcons;
	CImageList* m_pListIcons;
	CImageList* m_pStateIcons;
	HIMAGELIST m_hListIcons;
	CSimpleSplitter* m_pTreeSplitter;
	CSimpleSplitter* m_pPreviewSplitter;
	CSimpleSplitterMgr m_Layout;
	HFONT m_hFont;
	CGDISurface m_Thumbnail;
	int m_nNextThumbnail;

	virtual void RepositionControls();
	bool UpdateThumbnail();

	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnPaint();
	afx_msg void OnDestroy();
	DECLARE_MESSAGE_MAP()
};

// Adds a splitter between the bitmap preview and its description.
class CBasePreviewDlg : public CBaseImgDlg
{
public:
	CBasePreviewDlg();
	virtual ~CBasePreviewDlg();

protected:
	void InitPreviewDlg(CListCtrl* pList, CTreeCtrl* pTree, CPreviewCtrl* pPreview,
		CEdit* pDescription, uint32 nDefaultIcon);

	// The files next to the resource
	CString GetPreviewFilename(const char* pszFilename);
	CString GetDescriptionFilename(const char* pszFilename);

	bool LoadDescription(const char* pszFilename, CString& sText);
	bool SaveDescription(const char* pszFilename, const char* pszText);
	bool CopyPreview(const char* pszSource, const char* pszDest);

	void ShowDescription(const char* pszFilename, CEdit* pEdit);
	void ShowPreview(const char* pszFilename, CPreviewCtrl* pPreview);
	bool RenderPreviewIcon(const char* pszFilename, HDC hDC, uint32 nXOff, uint32 nImgSize);

	// Lets the user change the picture and the description. Returns false if nothing was changed
	bool EditDescription(const char* pszFilename, const char* pszName);

	virtual void GetSourceControlFiles(const char* pszFile, CSourceControlMgr::TFileList& Files);

	DECLARE_MESSAGE_MAP()

private:
	CSimpleSplitter* m_pDescriptionSplitter;
};

#endif
