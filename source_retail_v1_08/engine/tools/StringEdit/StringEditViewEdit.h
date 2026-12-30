#ifndef __STRINGEDITVIEWEDIT_H__
#define __STRINGEDITVIEWEDIT_H__

#include <string>
#include "iltrefcount.h"

// Interface and methods without assert strings have reconstructed names.
class IStringEditViewEdit
{
public:
	typedef bool (*TEditCallback)(const wchar_t* wszText, ILTRefCount* pContext);

	virtual void AddOptions(const wchar_t* wszOptions, wchar_t nSeparator);
	virtual void AddOption(const wchar_t* wszOption) {}
	virtual bool Create(CWnd* pParent) = 0;
	virtual bool Show(RECT* pRect, const std::wstring& sText, TEditCallback pCallback, ILTRefCount* pContext) = 0;
	virtual bool Accept() = 0;
	virtual bool Cancel() = 0;
	virtual bool GetUnicodeText(CString& sText) = 0;
	virtual bool SetOptions(const wchar_t* wszOptions) { return true; }
};

class CStringEditViewEdit_EnumDlg : public CDialog, public IStringEditViewEdit
{
	DECLARE_DYNAMIC(CStringEditViewEdit_EnumDlg)
	DECLARE_MESSAGE_MAP()

public:
	CStringEditViewEdit_EnumDlg(CWnd* pParent);
	virtual ~CStringEditViewEdit_EnumDlg();
	virtual void AddOption(const wchar_t* wszOption);
	virtual bool Create(CWnd* pParent);
	virtual bool Show(RECT* pRect, const std::wstring& sText, TEditCallback pCallback, ILTRefCount* pContext);
	virtual bool Accept();
	virtual bool Cancel();
	virtual bool GetUnicodeText(CString& sText);
	virtual bool SetOptions(const wchar_t* wszOptions);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual BOOL PreTranslateMessage(MSG* pMessage);
	virtual void OnOK();
	virtual void OnCancel();
	virtual bool Hide();

	afx_msg void OnSize(UINT nType, int nWidth, int nHeight);
	afx_msg void OnActivate(UINT nState, CWnd* pOther, BOOL bMinimized);
	afx_msg void OnSelEndOK();
	afx_msg void OnSelEndCancel();

private:
	TEditCallback m_pCallback;
	ILTRefCount* m_pContext;
	std::wstring m_sOriginal;
	bool m_bCanAccept;
	CComboBox m_Values;
};

class CStringEditViewEdit_FileDlg : public CDialog, public IStringEditViewEdit
{
	DECLARE_DYNAMIC(CStringEditViewEdit_FileDlg)
	DECLARE_MESSAGE_MAP()

public:
	CStringEditViewEdit_FileDlg(CWnd* pParent);
	virtual ~CStringEditViewEdit_FileDlg();
	virtual bool Create(CWnd* pParent);
	virtual bool Show(RECT* pRect, const std::wstring& sText, TEditCallback pCallback, ILTRefCount* pContext);
	virtual bool Accept();
	virtual bool Cancel();
	virtual bool GetUnicodeText(CString& sText);
	virtual bool SetOptions(const wchar_t* wszOptions);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual BOOL PreTranslateMessage(MSG* pMessage);
	virtual void OnOK();
	virtual void OnCancel();
	virtual bool Hide();

	afx_msg void OnSize(UINT nType, int nWidth, int nHeight);
	afx_msg void OnActivate(UINT nState, CWnd* pOther, BOOL bMinimized);
	afx_msg void OnBrowse();
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nType);

private:
	void Resize(int nWidth, int nHeight);
	TEditCallback m_pCallback;
	ILTRefCount* m_pContext;
	std::wstring m_sOriginal;
	std::wstring m_sFilter;
	CRichEditCtrl m_Edit;
	CButton m_Browse;
	CToolTipCtrl m_ToolTip;
};

class CStringEditViewEdit_MultiDlg : public CDialog, public IStringEditViewEdit
{
	DECLARE_DYNAMIC(CStringEditViewEdit_MultiDlg)
	DECLARE_MESSAGE_MAP()

public:
	CStringEditViewEdit_MultiDlg(CWnd* pParent);
	virtual ~CStringEditViewEdit_MultiDlg();
	virtual bool Create(CWnd* pParent);
	virtual bool Show(RECT* pRect, const std::wstring& sText, TEditCallback pCallback, ILTRefCount* pContext);
	virtual bool Accept();
	virtual bool Cancel();
	virtual bool GetUnicodeText(CString& sText);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual bool Hide();

	afx_msg void OnSize(UINT nType, int nWidth, int nHeight);
	afx_msg void OnSizing(UINT nSide, LPRECT pRect);
	afx_msg UINT OnNcHitTest(CPoint Point);
	afx_msg void OnNcPaint();
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nType);
	afx_msg void OnActivate(UINT nState, CWnd* pOther, BOOL bMinimized);
	afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT nMessage);
	afx_msg void OnEditMessage(NMHDR* pHeader, LRESULT* pResult);

private:
	void Resize(int nWidth, int nHeight);
	TEditCallback m_pCallback;
	ILTRefCount* m_pContext;
	std::wstring m_sOriginal;
	RECT m_EditRect;
	CBrush m_Brush;
	CRichEditCtrl m_Edit;
	CScrollBar m_Grip;
};

class CStringEditViewEdit_TextDlg : public CDialog, public IStringEditViewEdit
{
	DECLARE_DYNAMIC(CStringEditViewEdit_TextDlg)
	DECLARE_MESSAGE_MAP()

public:
	CStringEditViewEdit_TextDlg(CWnd* pParent);
	virtual ~CStringEditViewEdit_TextDlg();
	virtual void AddOption(const wchar_t* wszOption);
	virtual bool Create(CWnd* pParent);
	virtual bool Show(RECT* pRect, const std::wstring& sText, TEditCallback pCallback, ILTRefCount* pContext);
	virtual bool Accept();
	virtual bool Cancel();
	virtual bool GetUnicodeText(CString& sText);
	virtual bool SetOptions(const wchar_t* wszOptions);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual BOOL PreTranslateMessage(MSG* pMessage);
	virtual void OnOK();
	virtual void OnCancel();
	virtual bool Hide();

	afx_msg void OnSize(UINT nType, int nWidth, int nHeight);
	afx_msg void OnActivate(UINT nState, CWnd* pOther, BOOL bMinimized);
	afx_msg void OnEditKillFocus();

private:
	TEditCallback m_pCallback;
	ILTRefCount* m_pContext;
	std::wstring m_sOriginal;
	bool m_bCanAccept;
	CRichEditCtrl m_Edit;
};

#endif
