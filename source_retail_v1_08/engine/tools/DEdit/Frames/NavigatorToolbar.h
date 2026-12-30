// The toolbar with the list of the stored navigator positions. (Class name reconstructed.)
#ifndef __NAVIGATORTOOLBAR_H__
#define __NAVIGATORTOOLBAR_H__

#include "dedittoolbar.h"

class CNavigatorPosArray;

class CNavToolbar : public CDEditToolbar
{
	DECLARE_DYNAMIC(CNavToolbar)

public:
	CNavToolbar();
	virtual ~CNavToolbar();

	// Creates the list in place of the button that holds its space
	bool	Init();

	void	SetCurSel(int nIndex);
	int		GetCurSel()				{ return m_PositionList.GetCurSel(); }

	// Empties the list when the world is closed
	void	ClearList()				{ m_PositionList.ResetContent(); m_PositionList.EnableWindow(FALSE); }

	// Shows the names of the positions
	void	UpdateList(CNavigatorPosArray* pPositions);

protected:
	bool	CreateList(CComboBox* pList, UINT nListID, UINT nSpaceID, UINT nAfterID, int nWidth);

	// The positions that are shown
	CNavigatorPosArray	*m_pPositions;

	CComboBox			m_PositionList;

	DECLARE_MESSAGE_MAP()
};

#endif // __NAVIGATORTOOLBAR_H__
