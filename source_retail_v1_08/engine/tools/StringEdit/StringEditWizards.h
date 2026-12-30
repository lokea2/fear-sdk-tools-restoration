#ifndef __STRINGEDITWIZARDS_H__
#define __STRINGEDITWIZARDS_H__

#include "StringEditTransfer.h"
#include "CheckBoxListCtrl.h"

class CStringEditDoc;

// Wizard member names are reconstructed from the control handlers.
class CImportStringEditWizard : public CPropertySheet
{
	DECLARE_DYNAMIC(CImportStringEditWizard)
	DECLARE_MESSAGE_MAP()

public:
	CImportStringEditWizard(UINT nCaptionID, CWnd* pParent, UINT nPage = 0);
	~CImportStringEditWizard();
	virtual INT_PTR DoModal(CStringEditDoc* pDoc);
	CStringEditDoc* GetDocument() const { return m_pDoc; }

private:
	CStringEditDoc* m_pDoc;
};

class CImportStringEditPage1 : public CPropertyPage
{
	DECLARE_DYNAMIC(CImportStringEditPage1)
	DECLARE_MESSAGE_MAP()

public:
	CImportStringEditPage1(CStringEditImportCore* pImporter);
	~CImportStringEditPage1();
	const std::vector<bool>& GetSelection() const { return m_Selection; }
	bool IsReadOnly() const { return m_bReadOnly != FALSE; }

protected:
	virtual BOOL OnInitDialog();
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnSetActive();
	virtual BOOL OnWizardFinish();

private:
	CStringEditImportCore* m_pImporter;
	std::vector<bool> m_Selection;
	CCheckBoxListCtrl m_Files;
	CButton m_SaveDefaults;
	CButton m_ReadOnly;
	BOOL m_bReadOnly;
};

class CImportTextFilePage1 : public CPropertyPage
{
	DECLARE_DYNAMIC(CImportTextFilePage1)
	DECLARE_MESSAGE_MAP()

public:
private:
	CStringEditImportText* m_pImporter;

public:
	CImportTextFilePage1(CStringEditImportText* pImporter);
	~CImportTextFilePage1();
	CStringEditImportText::EEncoding m_eEncoding;
	uint32 m_nDelimiter;

protected:
	virtual BOOL OnInitDialog();
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnSetActive();
	virtual LRESULT OnWizardNext();

private:
	CComboBox m_Encoding;
	CComboBox m_Delimiter;
};

class CImportTextFilePage2 : public CPropertyPage
{
	DECLARE_DYNAMIC(CImportTextFilePage2)
	DECLARE_MESSAGE_MAP()

public:
	CImportTextFilePage2(CStringEditImportText* pImporter);
	~CImportTextFilePage2();
	std::vector<bool>& GetSelection() { return m_Selection; }

protected:
	virtual BOOL OnInitDialog();
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnSetActive();
	virtual BOOL OnWizardFinish();

private:
	CStringEditImportText* m_pImporter;
	std::vector<bool> m_Selection;
	CCheckBoxListCtrl m_Columns;
};

class CExportStringEditPage1 : public CPropertyPage
{
	DECLARE_DYNAMIC(CExportStringEditPage1)
	DECLARE_MESSAGE_MAP()

public:
	CExportStringEditPage1(CStringEditExportCore* pExporter);
	~CExportStringEditPage1();
	const std::vector<bool>& GetSelection() const { return m_Selection; }

protected:
	virtual BOOL OnInitDialog();
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnSetActive();
	virtual BOOL OnWizardFinish();

private:
	CStringEditExportCore* m_pExporter;
	std::vector<bool> m_Selection;
	CCheckBoxListCtrl m_Columns;
};

class CExportTextFilePage1 : public CPropertyPage
{
	DECLARE_DYNAMIC(CExportTextFilePage1)
	DECLARE_MESSAGE_MAP()

public:
	CExportTextFilePage1(CStringEditExportText* pExporter);
	~CExportTextFilePage1();
	const std::vector<bool>& GetSelection() const { return m_Selection; }

protected:
	virtual BOOL OnInitDialog();
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnSetActive();
	virtual BOOL OnWizardFinish();

private:
	CStringEditExportText* m_pExporter;
	std::vector<bool> m_Selection;
	CCheckBoxListCtrl m_Columns;
};

#endif
