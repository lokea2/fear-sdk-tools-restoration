//------------------------------------------------------------------
// MPFrameMgr.h
//
// Creates the frames, and stores the positions of the splitters
//------------------------------------------------------------------
#ifndef __MPFRAMEMGR_H__
#define __MPFRAMEMGR_H__

#include "mpframecontainer.h"

class CMPFrameMgr
{
public:

	~CMPFrameMgr();

	static CMPFrameMgr&	GetSingleton();

	bool	CreateContainer(CMPFrameContainer* pRootContainer, CWnd* pParent, const RECT& rcContainer, CMPFrameLayout::ELayoutType eLayout,
							CMPFrameContainer** ppContainer);
	bool	CreateSplitContainer(CMPFrameContainer* pRootContainer, CWnd* pParent, const RECT& rcContainer,
							CMPFrameLayout::ELayoutType eLayoutA, CMPFrameLayout::ELayoutType eLayoutB, DWORD dwSplitterStyle, int nID,
							CMPFrameSplitContainer** ppSplitContainer);
	bool	CreateTabContainer(CMPFrameContainer* pRootContainer, CWnd* pParent, const RECT& rcContainer, DWORD dwStyle, UINT nID,
							CMPFrameTabContainer** ppTabContainer);
	bool	CreateTabItemContainer(CMPFrameContainer* pRootContainer, CMPFrameTabContainer* pTabContainer, LPCTSTR pszText, int nImage,
							CMPFrameLayout::ELayoutType eLayout, CMPFrameContainer** ppContainer);

	bool	CreateLayout(CMPFrameLayout::ELayoutType eLayout, CMPFrameContainer* pContainer, CMPFrameLayout** ppLayout);

	//the position of the window and of its splitters in the registry
	bool	Load(CMPFrameContainer* pRootContainer, CWnd* pParent, LPCTSTR pszName);
	bool	Save(CMPFrameContainer* pRootContainer, CWnd* pParent, LPCTSTR pszName);

private:

	CMPFrameMgr();

	bool	IsSplitterID(CMPFrameContainer* pContainer, int nID);
	bool	LoadContainer(CWinApp* pApp, LPCTSTR pszSection, CMPFrameContainer* pContainer);
	bool	SaveContainer(CWinApp* pApp, LPCTSTR pszSection, CMPFrameContainer* pContainer);

	//an extended dialog template without controls, that is not in the headers of Windows
	struct SDialogTemplate
	{
		WORD	nVersion;
		WORD	nSignature;
		DWORD	dwHelpID;
		DWORD	dwExStyle;
		DWORD	dwStyle;
		WORD	nNumItems;
		short	x;
		short	y;
		short	cx;
		short	cy;
		WORD	nMenu;
		WORD	nWndClass;
		WORD	nTitle;
		WORD	nPointSize;
		WORD	nWeight;
		WORD	nItalic;
		wchar_t	wszFaceName[1];
	};

	CString				m_sWndClass;
	SDialogTemplate*	m_pTemplate;
	CFont				m_Font;
};

#endif
