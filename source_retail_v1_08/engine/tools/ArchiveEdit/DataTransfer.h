// CDataTransfer: files and folders of the archive to the clipboard and as drag and drop.
// The names of the clipboard formats are from the exe, all other names are ours
#ifndef __DATATRANSFER_H__
#define __DATATRANSFER_H__

#include <string>

class CArchiveEditDoc;
class COleDropSource;

// result of DoDragDrop when the target copies in the background
#define DROPEFFECT_ASYNC	40000

class CDataTransfer
{
public:
	static CDataTransfer& Get();

	// tells the source of the clipboard that its files were pasted, and empties the clipboard after a cut
	bool		PasteSucceeded();
	// DROPEFFECT_MOVE for files that were cut
	DROPEFFECT	GetPreferredDropEffect();

	// the files are relative to the folder, the folders are full paths
	bool		CopyToClipboard(CArchiveEditDoc* pDoc, std::vector<CString>& Files, std::vector<std::wstring>& Folders, LPCTSTR pszFolder, bool bCut);
	DROPEFFECT	DoDragDrop(CArchiveEditDoc* pDoc, std::vector<CString>& Files, std::vector<std::wstring>& Folders, LPCTSTR pszFolder, COleDropSource* pDropSource, HWND hWnd, POINT* pPoint);

protected:
	CDataTransfer();
	~CDataTransfer() {}

	UINT	m_nPasteSucceeded;
	UINT	m_nPreferredDropEffect;
	UINT	m_nPerformedDropEffect;
};

#endif
