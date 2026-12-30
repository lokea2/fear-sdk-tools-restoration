#ifndef __VISCOMPILERDLG_H__
#define __VISCOMPILERDLG_H__

#include "resource.h"

class CRegionDoc;
class CSector;

//builds the sector visibility of the active level, and lists everything that was wrong with it.
//(File name and names of the members reconstructed, except the ones of CVisCompilerDlg and SVisError.)
class CVisCompilerDlg : public CDialog
{
public:

	CVisCompilerDlg();
	~CVisCompilerDlg();

	//this should be called when a region document is closed so that the dialog can
	//potentially clear out its list
	void			NotifyDocumentClosed(CRegionDoc* pDoc);

	//message handlers
	afx_msg void	OnCompile();
	afx_msg void	OnSelect();
	afx_msg void	OnOK();
	afx_msg void	OnCancel();
	afx_msg void	OnSelectionChanged(NMHDR * pNotifyStruct, LRESULT * pResult);
	afx_msg void	OnActivateItem(NMHDR * pNotifyStruct, LRESULT * pResult);

	//notification when the dialog needs to be set up
	BOOL OnInitDialog();

private:

	//how bad an error is
	enum EVisSeverity
	{
		VISSEV_INFO,
		VISSEV_WARNING,
		VISSEV_ERROR,
		VISSEV_CRITICAL
	};

	//a message of the visibility builder
	struct SVisError
	{
		uint32		m_nSeverity;
		CString		m_sSector;
		uint32		m_nNodeID;
		CString		m_sMessage;
	};

	//retreives the list control
	CListCtrl*		GetList();

	//updates the list with all the items
	void	UpdateList();

	//adds an error to the list
	void	AddError(uint32 nSeverity, const char* pszSector, uint32 nNodeID, const char* pszMessage);

	//called by the builder for each message
	static void	VisMessage(uint32 nSeverity, const CSector* pSector, const char* pszMessage, void* pUserData);

	//the document that the error list pertains to
	CRegionDoc*				m_pSrcDoc;

	//everything that was found
	CMoArray<SVisError>		m_Errors;

	//windows message map
	DECLARE_MESSAGE_MAP()
};

#endif
