// RecentMenuMgr.h: the recently used file menus of the application
//
//////////////////////////////////////////////////////////////////////

#ifndef __RECENTMENUMGR_H__
#define __RECENTMENUMGR_H__

#include <afxadv.h>

class CModelEditApp;

//tells if a file belongs into the list
typedef bool (*TRecentFileFilterFn)(LPCTSTR lpszPathName);

//a recent file list that only takes the files its filter accepts, and that knows the first
//command of its menu items
class CRecentMenuList : public CRecentFileList
{
public:

	CRecentMenuList(UINT nIDStart, LPCTSTR lpszSection, LPCTSTR lpszEntryFormat, TRecentFileFilterFn pFilterFn,
					int nSize, int nMaxDispLen, UINT nStart) :
		CRecentFileList(nStart, lpszSection, lpszEntryFormat, nSize),
		m_nIDStart(nIDStart),
		m_pFilterFn(pFilterFn)
	{
	}

	//the list can also sit in a sub menu
	virtual void	UpdateMenu(CCmdUI* pCmdUI);

	//see if this file belongs into this list
	virtual bool	IsMyFile(LPCTSTR lpszPathName)		{ return m_pFilterFn && m_pFilterFn(lpszPathName); }

	UINT			GetIDStart() const					{ return m_nIDStart; }

private:

	UINT				m_nIDStart;
	TRecentFileFilterFn	m_pFilterFn;
};

class CRecentMenuMgr : public CCmdTarget
{
	DECLARE_DYNAMIC(CRecentMenuMgr)

public:

	CRecentMenuMgr() : m_pApp(NULL)				{ }
	virtual ~CRecentMenuMgr();

	void				SetApp(CModelEditApp* pApp)		{ m_pApp = pApp; }

	//adds a list, the items of its menu start at the specified command
	CRecentMenuList*	AddList(UINT nIDStart, LPCTSTR lpszSection, LPCTSTR lpszEntryFormat, TRecentFileFilterFn pFilterFn,
								int nSize, bool bDelayRead = false, int nMaxDispLen = AFX_ABBREV_FILENAME_LEN, UINT nStart = 0);

	//removes a list from the manager, the list itself is not deleted
	bool				RemoveList(CRecentMenuList* pList);

	//opens the file that belongs to the menu command
	afx_msg BOOL		OnOpenRecentFile(UINT nID);

	//adds a file to the list that accepts it
	bool				AddFile(LPCTSTR lpszPathName);

private:

	CRecentMenuList*	FindList(UINT nID);

	CPtrList			m_Lists;		// of CRecentMenuList*
	CModelEditApp*			m_pApp;

	afx_msg void OnUpdateRecentFile(CCmdUI* pCmdUI);
	DECLARE_MESSAGE_MAP()
};

#endif  // __RECENTMENUMGR_H__
