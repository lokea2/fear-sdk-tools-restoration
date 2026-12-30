//------------------------------------------------------------------
// MPFrameMgr.cpp
// Creates the frames, and stores the positions of the splitters
//------------------------------------------------------------------
#include "bdefs.h"
#include "mpframemgr.h"
#include "mpframecontainer.h"
#include "simplesplitter.h"
#include "thememgr.h"
#include "sys/win/mpstrconv.h"

//the text of the windows in the tabs
#define TABITEM_TEXT		"TabItemContainer"

static BOOL WriteProfileFloat(CWinApp* pApp, LPCTSTR pszSection, LPCTSTR pszEntry, float fValue)
{
	return pApp->WriteProfileBinary(pszSection, pszEntry, (LPBYTE)&fValue, sizeof(fValue));
}

static float GetProfileFloat(CWinApp* pApp, LPCTSTR pszSection, LPCTSTR pszEntry, float fDefault)
{
	BYTE* pData = NULL;
	UINT nSize = 0;
	if(!pApp->GetProfileBinary(pszSection, pszEntry, &pData, &nSize))
		return fDefault;
	if(!pData)
		return fDefault;

	if(nSize != sizeof(float))
	{
		delete [] pData;
		return fDefault;
	}

	float fValue = *(float*)pData;
	free(pData);
	return fValue;
}

CMPFrameMgr& CMPFrameMgr::GetSingleton()
{
	static CMPFrameMgr s_FrameMgr;
	return s_FrameMgr;
}

//the containers are dialogs without a template in the resources
CMPFrameMgr::CMPFrameMgr() :
	m_pTemplate(NULL)
{
	m_sWndClass = AfxRegisterWndClass(0, LoadCursor(NULL, IDC_ARROW), GetSysColorBrush(COLOR_3DFACE), NULL);
	NONCLIENTMETRICS Metrics = { 0 };
	Metrics.cbSize = sizeof(Metrics);
	SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof(Metrics), &Metrics, 0);
	m_Font.CreateFontIndirect(&Metrics.lfStatusFont);
	MPA2W wsFaceName(Metrics.lfStatusFont.lfFaceName);
	HDC hDC = ::GetDC(NULL);
	uint32 nSize = LTStrLen(wsFaceName) * sizeof(wchar_t) + 40;
	m_pTemplate = (SDialogTemplate*)new BYTE [nSize];
	memset(m_pTemplate, 0, nSize);
	m_pTemplate->nVersion	= 1;
	m_pTemplate->nSignature	= 0xFFFF;
	m_pTemplate->dwStyle	= WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | DS_CONTROL | DS_SETFONT | DS_FIXEDSYS;
	m_pTemplate->nPointSize	= MulDiv(Metrics.lfStatusFont.lfHeight, 72, GetDeviceCaps(hDC, LOGPIXELSY));
	m_pTemplate->nWeight	= (WORD)Metrics.lfStatusFont.lfWeight;
	m_pTemplate->nItalic	= Metrics.lfStatusFont.lfItalic;
	ReleaseDC(NULL, hDC);
	wchar_t* pszFaceName = m_pTemplate->wszFaceName;
	LTStrCpy(pszFaceName, wsFaceName, LTStrLen(wsFaceName) + 1);
}
CMPFrameMgr::~CMPFrameMgr()
{
	if(m_pTemplate)
	{
		delete [] m_pTemplate;
		m_pTemplate = NULL;
	}
}

bool CMPFrameMgr::CreateContainer(CMPFrameContainer* pRootContainer, CWnd* pParent, const RECT& rcContainer, CMPFrameLayout::ELayoutType eLayout,
								  CMPFrameContainer** ppContainer)
{
	LTASSERT(ppContainer, "Invalid pointer to container pointer object");
	if(!ppContainer)
		return false;

	CMPFrameContainer* pContainer = new CMPFrameContainer;
	if(!pContainer)
		return false;

	m_pTemplate->x	= (short)rcContainer.left;
	m_pTemplate->y	= (short)rcContainer.top;
	m_pTemplate->cx	= (short)rcContainer.right - (short)rcContainer.left;
	m_pTemplate->cy	= (short)rcContainer.bottom - (short)rcContainer.top;

	if(!pContainer->CreateIndirect((HGLOBAL)m_pTemplate, pParent))
		return false;

	//see if we are in a tab
	CString sText;
	CWnd* pWnd = pParent;
	while(pWnd)
	{
		pWnd->GetWindowText(sText);
		LPCTSTR pszText = sText;
		if(LTStrICmp(pszText, TABITEM_TEXT) == 0)
			break;
		pWnd = pWnd->GetParent();
	}
	if(pWnd)
		pContainer->SetTabItem(pWnd);

	CMPFrameLayout* pLayout = NULL;
	if(!CreateLayout(eLayout, pContainer, &pLayout))
		return false;
	pContainer->SetLayout(pLayout);

	*ppContainer = pContainer;
	return true;
}






bool CMPFrameMgr::CreateSplitContainer(CMPFrameContainer* pRootContainer, CWnd* pParent, const RECT& rcContainer,
									   CMPFrameLayout::ELayoutType eLayoutA, CMPFrameLayout::ELayoutType eLayoutB, DWORD dwSplitterStyle, int nID,
									   CMPFrameSplitContainer** ppSplitContainer)
{
	LTASSERT(ppSplitContainer, "Invalid pointer to container pointer object");
	if(!ppSplitContainer)
		return false;


	if(IsSplitterID(pRootContainer, nID))
	{
		LTERROR_PARAM1("A splitter ID of '%d' already exists!", nID);
	}

	CMPFrameSplitContainer* pContainer = new CMPFrameSplitContainer(nID);
	if(!pContainer)
		return false;

	m_pTemplate->x	= (short)rcContainer.left;
	m_pTemplate->y	= (short)rcContainer.top;
	m_pTemplate->cx	= (short)rcContainer.right - (short)rcContainer.left;
	m_pTemplate->cy	= (short)rcContainer.bottom - (short)rcContainer.top;

	if(!pContainer->CreateIndirect((HGLOBAL)m_pTemplate, pParent))
		return false;

	CMPFrameLayout* pLayout = NULL;
	if(!CreateLayout(CMPFrameLayout::eLayout_Border, pContainer, &pLayout))
		return false;
	pContainer->SetLayout(pLayout);

	CRect rcClient(rcContainer);
	::OffsetRect(&rcClient, -rcClient.left, -rcClient.top);

	if(!CreateContainer(pRootContainer, pContainer, rcClient, eLayoutA, &pContainer->m_pContainerA))
		return false;
	if(!CreateContainer(pRootContainer, pContainer, rcClient, eLayoutB, &pContainer->m_pContainerB))
		return false;

	pContainer->m_pSplitter = CreateSimpleSplitter(pContainer->m_pContainerA, pContainer->m_pContainerB, dwSplitterStyle);
	if(!pContainer->m_pSplitter)
		return false;

	pContainer->m_pSplitter->SetSize(4);
	pContainer->m_pSplitter->RecalcLayout(&rcClient, NULL);

	*ppSplitContainer = pContainer;
	return true;
}








bool CMPFrameMgr::CreateTabContainer(CMPFrameContainer* pRootContainer, CWnd* pParent, const RECT& rcContainer, DWORD dwStyle, UINT nID,
									 CMPFrameTabContainer** ppTabContainer)
{
	LTASSERT(ppTabContainer, "Invalid pointer to container pointer object");
	if(!ppTabContainer)
		return false;

	LTASSERT(nID, "Invalid ID.  Tab controls have issues when using an ID of 0");

	CMPFrameTabContainer* pContainer = new CMPFrameTabContainer(nID);
	if(!pContainer)
		return false;

	m_pTemplate->x	= (short)rcContainer.left;
	m_pTemplate->y	= (short)rcContainer.top;
	m_pTemplate->cx	= (short)rcContainer.right - (short)rcContainer.left;
	m_pTemplate->cy	= (short)rcContainer.bottom - (short)rcContainer.top;

	if(!pContainer->CreateIndirect((HGLOBAL)m_pTemplate, pParent))
		return false;

	CMPFrameLayout* pLayout = NULL;
	if(!CreateLayout(CMPFrameLayout::eLayout_Border, pContainer, &pLayout))
		return false;
	pContainer->SetLayout(pLayout);

	CRect rcClient(rcContainer);
	rcClient.OffsetRect(-rcClient.left, -rcClient.top);

	if(!pContainer->m_TabCtrl.CreateEx(0, dwStyle | WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, rcClient, pContainer, nID))
		return false;

	pContainer->m_TabCtrl.SetFont(&m_Font);
	CThemeMgr::DisableTheme(&pContainer->m_TabCtrl);

	pContainer->AddControl(new CMPFrameControlWnd(pContainer->m_TabCtrl.GetSafeHwnd()));

	*ppTabContainer = pContainer;
	return true;
}











bool CMPFrameMgr::CreateTabItemContainer(CMPFrameContainer* pRootContainer, CMPFrameTabContainer* pTabContainer, LPCTSTR pszText, int nImage,
										 CMPFrameLayout::ELayoutType eLayout, CMPFrameContainer** ppContainer)
{
	LTASSERT(ppContainer, "Invalid pointer to container pointer object");
	if(!ppContainer)
		return false;

	LTASSERT(pTabContainer, "Invalid tab container");
	if(!pTabContainer)
		return false;

	LTASSERT(pRootContainer, "Invalid root container");
	if(!pRootContainer)
		return false;

	if(pTabContainer->m_TabCtrl.InsertItem(pTabContainer->m_TabCtrl.GetItemCount(), pszText, nImage) == -1)
		return false;

	RECT rcTab;
	pTabContainer->m_TabCtrl.GetWindowRect(&rcTab);
	pTabContainer->m_TabCtrl.ScreenToClient(&rcTab);
	pTabContainer->m_TabCtrl.AdjustRect(FALSE, &rcTab);

	CMPFrameContainer* pContainer = NULL;
	if(!CreateContainer(pRootContainer, pTabContainer, rcTab, eLayout, &pContainer))
		return false;

	pTabContainer->m_Tabs.push_back(pContainer);
	pTabContainer->SetWindowText(TABITEM_TEXT);
	*ppContainer = pContainer;

	if(pTabContainer->m_TabCtrl.GetCurSel() != pTabContainer->m_TabCtrl.GetItemCount() - 1)
		pContainer->ShowWindow(SW_HIDE);

	pTabContainer->m_TabCtrl.SetWindowPos(&CWnd::wndBottom, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
	return true;
}









bool CMPFrameMgr::CreateLayout(CMPFrameLayout::ELayoutType eLayout, CMPFrameContainer* pContainer, CMPFrameLayout** ppLayout)
{
	LTASSERT(ppLayout, "Invalid pointer to layout pointer object");
	if(!ppLayout)
		return false;
	CMPFrameLayout* pLayout;
	switch(eLayout)
	{
	case CMPFrameLayout::eLayout_Absolute:
		pLayout = new CMPFrameLayoutAbsolute(pContainer);
		break;
	case CMPFrameLayout::eLayout_Border:
		pLayout = new CMPFrameLayoutBorder(pContainer);
		break;
	default:
		return false;
	}
	if(!pLayout)
		return false;
	*ppLayout = pLayout;
	return true;
}
//sees if a splitter with this ID exists already
bool CMPFrameMgr::IsSplitterID(CMPFrameContainer* pContainer, int nID)
{
	if(!pContainer)
		return false;
	uint32 nNumControls = pContainer->GetNumControls();
	for(uint32 nControl = 0; nControl < nNumControls; nControl++)
	{
		CMPFrameControl* pControl = pContainer->GetControl(nControl);
		if(pControl)
		{
			switch(pControl->GetControlType())
			{
			case CMPFrameControl::eControl_SplitContainer:
				{
					CMPFrameSplitContainer* pSplitContainer = (CMPFrameSplitContainer*)pControl;
					if(pSplitContainer->GetID() == nID)
						return true;
					if(IsSplitterID(pSplitContainer->GetContainerA(), nID))
						return true;
					if(IsSplitterID(pSplitContainer->GetContainerB(), nID))
						return true;
				}
				break;
			case CMPFrameControl::eControl_Container:
				if(IsSplitterID((CMPFrameContainer*)pControl, nID))
					return true;
				break;
			}
		}
	}
	return false;
}
bool CMPFrameMgr::LoadContainer(CWinApp* pApp, LPCTSTR pszSection, CMPFrameContainer* pContainer)
{
	if(!pContainer)
		return true;
	uint32 nNumControls = pContainer->GetNumControls();
	for(uint32 nControl = 0; nControl < nNumControls; nControl++)
	{
		CMPFrameControl* pControl = pContainer->GetControl(nControl);
		if(pControl)
		{
			switch(pControl->GetControlType())
			{
			case CMPFrameControl::eControl_TabContainer:
				{
					CMPFrameTabContainer* pTabContainer = (CMPFrameTabContainer*)pControl;
					uint32 nNumTabs = pTabContainer->GetNumTabs();
					for(uint32 nTab = 0; nTab < nNumTabs; nTab++)
						LoadContainer(pApp, pszSection, pTabContainer->GetTab(nTab));
				}
				break;
			case CMPFrameControl::eControl_SplitContainer:
				{
					CMPFrameSplitContainer* pSplitContainer = (CMPFrameSplitContainer*)pControl;
					CString sEntry;
					sEntry.Format("SplitContainer.%d", pSplitContainer->GetID());
					float fRatio = GetProfileFloat(pApp, pszSection, sEntry, 0.5f);
					pSplitContainer->GetSplitter()->SetRatio(fRatio);
					LoadContainer(pApp, pszSection, pSplitContainer->GetContainerA());
					LoadContainer(pApp, pszSection, pSplitContainer->GetContainerB());
				}
				break;
			case CMPFrameControl::eControl_Container:
				LoadContainer(pApp, pszSection, (CMPFrameContainer*)pControl);
				break;
			}
		}
	}
	return true;
}
bool CMPFrameMgr::Load(CMPFrameContainer* pRootContainer, CWnd* pParent, LPCTSTR pszName)
{

	LTASSERT(pParent, "Invalid parent window");
	if(!pParent)
		return false;
	CWinApp* pApp = AfxGetApp();

	LTASSERT(pApp, "CMPFrameMgr::Load");
	if(!pApp)
		return false;

	CString sSection("Dialogs\\");
	sSection += pszName;

	if(!pParent->GetParent() || (pParent->GetStyle() & WS_POPUP))
	{
		RECT rcWindow;
		::GetWindowRect(pParent->m_hWnd, &rcWindow);

		rcWindow.left	= pApp->GetProfileInt(sSection, "Window.Left", rcWindow.left);
		rcWindow.right	= pApp->GetProfileInt(sSection, "Window.Right", rcWindow.right);
		rcWindow.top	= pApp->GetProfileInt(sSection, "Window.Top", rcWindow.top);
		rcWindow.bottom	= pApp->GetProfileInt(sSection, "Window.Bottom", rcWindow.bottom);
		pParent->SetWindowPos(NULL, rcWindow.left, rcWindow.top, rcWindow.right - rcWindow.left, rcWindow.bottom - rcWindow.top, SWP_NOZORDER);

		if(pApp->GetProfileInt(sSection, "Zoomed", 0) && pParent->IsWindowVisible())
			pParent->ShowWindow(SW_SHOWMAXIMIZED);
	}

	LoadContainer(pApp, sSection, pRootContainer);
	return true;
}

bool CMPFrameMgr::SaveContainer(CWinApp* pApp, LPCTSTR pszSection, CMPFrameContainer* pContainer)
{
	if(!pContainer)
		return true;

	uint32 nNumControls = pContainer->GetNumControls();
	for(uint32 nControl = 0; nControl < nNumControls; nControl++)
	{
		CMPFrameControl* pControl = pContainer->GetControl(nControl);
		if(pControl)
		{
			switch(pControl->GetControlType())
			{
			case CMPFrameControl::eControl_TabContainer:
				{
					CMPFrameTabContainer* pTabContainer = (CMPFrameTabContainer*)pControl;
					uint32 nNumTabs = pTabContainer->GetNumTabs();
					for(uint32 nTab = 0; nTab < nNumTabs; nTab++)
					{
						SaveContainer(pApp, pszSection, pTabContainer->GetTab(nTab));
					}
				}
				break;

			case CMPFrameControl::eControl_SplitContainer:
				{
					CMPFrameSplitContainer* pSplitContainer = (CMPFrameSplitContainer*)pControl;

					float fRatio = pSplitContainer->GetSplitter()->GetRatio();

					CString sEntry;
					sEntry.Format("SplitContainer.%d", pSplitContainer->GetID());
					WriteProfileFloat(pApp, pszSection, sEntry, fRatio);

					SaveContainer(pApp, pszSection, pSplitContainer->GetContainerA());
					SaveContainer(pApp, pszSection, pSplitContainer->GetContainerB());
				}
				break;

			case CMPFrameControl::eControl_Container:
				SaveContainer(pApp, pszSection, (CMPFrameContainer*)pControl);
				break;
			}
		}
	}
	return true;
}
bool CMPFrameMgr::Save(CMPFrameContainer* pRootContainer, CWnd* pParent, LPCTSTR pszName)
{
	LTASSERT(pParent, "Invalid parent window");
	if(!pParent)
		return false;

	CWinApp* pApp = AfxGetApp();
	LTASSERT(pApp, "CMPFrameMgr::Save");
	if(!pApp)
		return false;

	CString sSection("Dialogs\\");
	sSection += pszName;

	if(!pParent->GetParent() || (pParent->GetStyle() & WS_POPUP))
	{
		RECT rcWindow;
		::GetWindowRect(pParent->m_hWnd, &rcWindow);

		if(!pParent->IsZoomed() && !pParent->IsIconic())
		{
			pApp->WriteProfileInt(sSection, "Window.Left", rcWindow.left);
			pApp->WriteProfileInt(sSection, "Window.Right", rcWindow.right);
			pApp->WriteProfileInt(sSection, "Window.Top", rcWindow.top);
			pApp->WriteProfileInt(sSection, "Window.Bottom", rcWindow.bottom);
		}

		if(!pParent->IsIconic())
			pApp->WriteProfileInt(sSection, "Zoomed", pParent->IsZoomed() == TRUE);
	}

	SaveContainer(pApp, sSection, pRootContainer);
	return true;
}
