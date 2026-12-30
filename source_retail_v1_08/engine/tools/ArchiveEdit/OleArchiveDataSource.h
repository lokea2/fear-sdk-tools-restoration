// COleArchiveDataSource: files of an archive for the clipboard and for drag and drop. Other programs get them as
// virtual files (FileGroupDescriptorW, FileContents), this one gets the names.
#ifndef __OLEARCHIVEDATASOURCE_H__
#define __OLEARCHIVEDATASOURCE_H__

#include "OleAsyncDataSource.h"
#include <string>

class CArchiveEditDoc;

// what is in "ArchiveEditInProcInfo", the folder of the files follows
struct SInProcInfo
{
	DWORD	m_nProcessID;
	DWORD	m_nFiles;
};

// The class name and the names of the clipboard formats are from the exe, the other names are ours
class COleArchiveDataSource : public COleAsyncDataSource
{
	DECLARE_DYNAMIC(COleArchiveDataSource)

public:
	COleArchiveDataSource();
	virtual ~COleArchiveDataSource();

	virtual BOOL	OnRenderData(LPFORMATETC lpFormatEtc, LPSTGMEDIUM lpStgMedium);
	virtual BOOL	OnSetData(LPFORMATETC lpFormatEtc, LPSTGMEDIUM lpStgMedium, BOOL bRelease);

	virtual HRESULT	OnEndOperation(HRESULT hResult, DWORD dwEffects);
	virtual HRESULT	OnStartOperation();

	// CopyToClipboard is to be used
	virtual void	SetClipboard() {}

	virtual BOOL	RenderFileGroupDescriptor(LPFORMATETC lpFormatEtc, LPSTGMEDIUM lpStgMedium);
	virtual BOOL	RenderFileContents(LPFORMATETC lpFormatEtc, LPSTGMEDIUM lpStgMedium);
	virtual BOOL	RenderInProcInfo(LPFORMATETC lpFormatEtc, LPSTGMEDIUM lpStgMedium);
	virtual BOOL	RenderInProcData(LPFORMATETC lpFormatEtc, LPSTGMEDIUM lpStgMedium);
	virtual BOOL	RenderDropEffect(LPFORMATETC lpFormatEtc, LPSTGMEDIUM lpStgMedium);

	virtual void	CopyToClipboard(bool bCut);

	// the files are relative to the folder
	virtual bool	SetClipboardFileList(CArchiveEditDoc* pDoc, std::vector<CString>* pFiles, const wchar_t* pszFolder, bool bCut);

	// the picture that is dragged
	virtual bool	InitializeFromWindow(HWND hWnd, POINT* pPoint);
	virtual bool	InitializeFromBitmap(SHDRAGIMAGE* pImage);

	virtual DWORD	SetDropEffect(DWORD dwEffect) { return m_dwDropEffect = dwEffect; }

protected:
	UINT			m_nFileContents;
	UINT			m_nFileGroupDescriptor;
	UINT			m_nPreferredDropEffect;
	UINT			m_nPerformedDropEffect;
	UINT			m_nPasteSucceeded;
	UINT			m_nInProcInfo;
	UINT			m_nInProcData;

	CArchiveEditDoc*	m_pDocument;
	IDragSourceHelper*	m_pDragSourceHelper;
	std::wstring	m_sFolder;
	bool			m_bCut;
	bool			m_bPasteSucceeded;
	DWORD			m_dwDropEffect;

public:
	// what is deleted from the document after a move
	std::vector<std::wstring>	m_Files;
	std::vector<std::wstring>	m_Folders;

protected:
	// the name in the archive and the name relative to the folder
	std::vector<std::pair<std::wstring, std::wstring> >	m_Items;

	DECLARE_MESSAGE_MAP()
};

#endif
