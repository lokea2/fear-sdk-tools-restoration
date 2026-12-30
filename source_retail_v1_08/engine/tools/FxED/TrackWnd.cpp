// TrackWnd.cpp : implementation file
//

#include "stdafx.h"
#include "SpellEd.h"
#include "TrackWnd.h"
#include "MainFrm.h"
#include "FxDlg.h"
#include "FxPropDlg.h"
#include "StringDlg.h"
#include "IntDlg.h"
#include "ltassert.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

//helper function that determines if a key is pressed or not
static bool IsKeyDown(DWORD nKey)
{
	return (GetAsyncKeyState(nKey) & 0x8000) ? true : false;
}

//the prefab that is marked as active in the list of the prefabs (the name is ours)
static CEffectPropertySet* GetActivePrefab()
{
	CMainFrame *pMainFrame = (CMainFrame *)AfxGetMainWnd();
	if (!pMainFrame) return NULL;

	return pMainFrame->GetPrefabListDlg()->GetActivePrefab();
}

/////////////////////////////////////////////////////////////////////////////
// CTrackWnd

CTrackWnd::CTrackWnd()
{
	m_pMemDC	       = NULL;
	m_pBitmap	       = NULL;
	m_pOldBitmap       = NULL;
	m_nTrackHeight     = 36;
	m_pSelTrack	       = NULL;
	m_pSelKey	       = NULL;
	m_bTracking	       = FALSE;
	m_pCopyKey	       = NULL;
	m_yOffset	       = 0;
	m_bTrackingLinkKey = FALSE;
}

CTrackWnd::~CTrackWnd()
{
}


BEGIN_MESSAGE_MAP(CTrackWnd, CWnd)
	//{{AFX_MSG_MAP(CTrackWnd)
	ON_WM_SHOWWINDOW()
	ON_WM_PAINT()
	ON_WM_CREATE()
	ON_WM_SIZE()
	ON_WM_ERASEBKGND()
	ON_WM_RBUTTONUP()
	ON_COMMAND(ID_TRACK_INSERTTRACK, OnTrackInsertTrack)
	ON_COMMAND(ID_TRACK_ADDKEY, OnTrackAddKey)
	ON_COMMAND(ID_TRACK_ADDPREFABKEY, OnTrackAddPrefabKey)
	ON_COMMAND(ID_TRACK_NAMEKEY, OnTrackNameKey)
	ON_COMMAND(ID_TRACK_DELETEKEY, OnTrackDeleteKey)
	ON_COMMAND(ID_TRACK_CREATEPREFABFROMKEY, OnTrackCreatePrefabFromKey)
	ON_COMMAND(ID_TRACK_ASSIGNPREFABTOKEY, OnTrackAssignPrefabToKey)
	ON_WM_LBUTTONDOWN()
	ON_WM_SETCURSOR()
	ON_WM_MOUSEMOVE()
	ON_COMMAND(ID_TRACK_EXPANDKEY, OnTrackExpandKey)
	ON_WM_LBUTTONDBLCLK()
	ON_COMMAND(ID_TRACK_EDITKEY, OnTrackEditKey)
	ON_WM_RBUTTONDOWN()
	ON_WM_VSCROLL()
	ON_COMMAND(ID_TRACK_DELETETRACK, OnTrackDeleteTrack)
	ON_COMMAND(ID_TRACK_LINKKEY, OnTrackLinkKey)
	ON_COMMAND(ID_TRACK_UNLINKKEY, OnTrackUnlinkkey)
	ON_COMMAND(ID_TRACK_SETKEYLENGTH, OnTrackSetKeyLength)
	ON_COMMAND(ID_TRACK_PASTEKEY, OnTrackPasteKey)
	ON_COMMAND(ID_TRACK_PASTEKEYATMOUSE, OnTrackPasteKeyAtMouse)
	ON_COMMAND(ID_TRACK_COPYKEY, OnTrackCopyKey)
	ON_COMMAND(ID_TRACK_CUTKEY, OnTrackCutKey)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()


/////////////////////////////////////////////////////////////////////////////
// CTrackWnd message handlers

//------------------------------------------------------------------
//
//   FUNCTION : OnShowWindow()
//
//   PURPOSE  : Handles WM_SHOWWINDOW
//
//------------------------------------------------------------------

void CTrackWnd::OnShowWindow(BOOL bShow, UINT nStatus) 
{
	CWnd::OnShowWindow(bShow, nStatus);	
}

//------------------------------------------------------------------
//
//   FUNCTION : DrawKey()
//
//   PURPOSE  : Draws a key
//
//------------------------------------------------------------------

void CTrackWnd::DrawKey(CDC *pDC, CKey *pKey, CRect &rcKey)
{
	m_pMemDC->DrawFrameControl(&rcKey, DFC_BUTTON, DFCS_BUTTONPUSH);

	// Draw the name of the key

	CString sKey = pKey->GetDisplayName();

	CSize szText = m_pMemDC->GetTextExtent(sKey);
	
	if (szText.cx < rcKey.Width() - 5)
	{
		CRect rcTxt = rcKey;
		m_pMemDC->DrawText(sKey, rcTxt, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
	}

	if (pKey->m_bSelected)
	{
		// Draw focus rect

		int xRad = 4;
		int yRad = 4;

		CPen pnDash(PS_DOT, 1, RGB(0, 0, 0));

		CPen *pOldPen = m_pMemDC->SelectObject(&pnDash);
		CRect rcFocus = rcKey;

		rcFocus.left += xRad;
		rcFocus.top += yRad;
		rcFocus.right -= xRad;
		rcFocus.bottom -= yRad;

		if ((rcFocus.left < rcFocus.right) && (rcFocus.top < rcFocus.bottom))
		{
			m_pMemDC->MoveTo(rcFocus.left, rcFocus.top);
			m_pMemDC->LineTo(rcFocus.right, rcFocus.top);
			m_pMemDC->LineTo(rcFocus.right, rcFocus.bottom);
			m_pMemDC->LineTo(rcFocus.left, rcFocus.bottom);
			m_pMemDC->LineTo(rcFocus.left, rcFocus.top);
		}
		m_pMemDC->SelectObject(pOldPen);
	}
}

//------------------------------------------------------------------
//
//   FUNCTION : DrawTracks()
//
//   PURPOSE  : Draws the tracks
//
//------------------------------------------------------------------

void CTrackWnd::DrawTracks(CDC *pDC)
{
	CBrush brBlack(RGB(0, 0, 0));

	m_pMemDC->FillSolidRect(0, 0, 1000, 1000, RGB(100, 100, 100));

	// Draw the tracks....

	int i = 0;

	CLinkListNode<CTrack *> *pNode = m_pPhase->GetTracks()->GetHead();
	
	while (pNode)
	{
		int yStart = m_nTrackHeight * i;
		int yEnd   = yStart + m_nTrackHeight;

		CRect rcTrack(-100, yStart - m_yOffset, m_rcTrackClient.Width() + 100, yEnd - m_yOffset);
		
		m_pMemDC->DrawFrameControl(&rcTrack, DFC_BUTTON, DFCS_PUSHED | DFCS_BUTTONPUSH);

		// Draw the keys....

		CLinkListNode<CKey *> *pKeyNode = pNode->m_Data->GetKeys()->GetHead();

		while (pKeyNode)
		{
			CKey *pKey = pKeyNode->m_Data;

			int nStartPos = m_timeBarDlg.TimeToPos(pKey->GetStartTime());
			int nEndPos   = m_timeBarDlg.TimeToPos(pKey->GetEndTime());

			CRect rcKey(nStartPos, rcTrack.top, nEndPos, rcTrack.bottom);

			// Draw the key

			DrawKey(m_pMemDC, pKey, rcKey);


			pKeyNode = pKeyNode->m_pNext;
		}

		pNode = pNode->m_pNext;
		
		i ++;
	}


	CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

	while (pTrackNode)
	{
		CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

		while (pKeyNode)
		{	
			if (pKeyNode->m_Data->IsSelected())
			{
				CBrush brGreen(RGB(255, 0, 0));
				CBrush *pOldBrush = m_pMemDC->SelectObject(&brGreen);

				// Draw the time lines down to the bottom of the screen

				CRect rcSel = GetKeyRect(pKeyNode->m_Data);

				m_pMemDC->MoveTo(rcSel.left, rcSel.top - m_rcTrack.top);
				m_pMemDC->LineTo(rcSel.left, m_rcTrack.Height());

				m_pMemDC->MoveTo(rcSel.right, rcSel.top - m_rcTrack.top);
				m_pMemDC->LineTo(rcSel.right, m_rcTrack.Height());

				int nTriSize = 5;
				
				POINT ptTri[3];
				ptTri[0].x = rcSel.left - nTriSize;
				ptTri[0].y = m_rcTrack.Height() - nTriSize;

				ptTri[1].x = rcSel.left + nTriSize;
				ptTri[1].y = m_rcTrack.Height() - nTriSize;

				ptTri[2].x = rcSel.left;
				ptTri[2].y = m_rcTrack.Height();

				m_pMemDC->Polygon(ptTri, 3);

				ptTri[0].x = rcSel.right - nTriSize;
				ptTri[0].y = m_rcTrack.Height() - nTriSize;

				ptTri[1].x = rcSel.right + nTriSize;
				ptTri[1].y = m_rcTrack.Height() - nTriSize;

				ptTri[2].x = rcSel.right;
				ptTri[2].y = m_rcTrack.Height();

				m_pMemDC->Polygon(ptTri, 3);

				m_pMemDC->SelectObject(pOldBrush);
			}

			pKeyNode = pKeyNode->m_pNext;
		}

		pTrackNode = pTrackNode->m_pNext;
	}

	// Draw the copy key if neccessary

	if (m_pCopyKey)
	{
		CRect rcKey = m_rcCopyKey;

		rcKey.left   += m_ptLast.x;
		rcKey.right  += m_ptLast.x;
		rcKey.top    += m_ptLast.y - m_rcTrack.top;
		rcKey.bottom += m_ptLast.y - m_rcTrack.top;

		DrawKey(m_pMemDC, m_pCopyKey, rcKey);
	}

	// Draw any links....

	pTrackNode = m_pPhase->GetTracks()->GetHead();

	while (pTrackNode)
	{
		CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

		while (pKeyNode)
		{
			if (pKeyNode->m_Data->IsLinked())
			{
				// Draw the link

				CKey *pLinkedKey = m_pPhase->GetKeyByID(pKeyNode->m_Data->GetLinkedID());

				if (pLinkedKey)
				{
					CRect rcSrc = GetKeyRect(pKeyNode->m_Data);
					CRect rcDst = GetKeyRect(pLinkedKey);

					rcSrc.top -= m_rcTrack.top;
					rcSrc.bottom -= m_rcTrack.top;

					rcDst.top -= m_rcTrack.top;
					rcDst.bottom -= m_rcTrack.top;
					
					m_pMemDC->MoveTo((rcSrc.left + rcSrc.right) >> 1,
									 (rcSrc.top + rcSrc.bottom) >> 1);

					m_pMemDC->LineTo((rcDst.left + rcDst.right) >> 1,
									 (rcDst.top + rcDst.bottom) >> 1);

					int nSize = 5;
					CPoint ptDst = CPoint((rcDst.left + rcDst.right) >> 1,
										  (rcDst.top + rcDst.bottom) >> 1);
					m_pMemDC->Ellipse(CRect(ptDst.x - nSize, ptDst.y - nSize, ptDst.x + nSize + 1, ptDst.y + nSize + 1));
				}
			}

			pKeyNode = pKeyNode->m_pNext;
		}

		pTrackNode = pTrackNode->m_pNext;
	}

	// Draw the linked tracking line

	if (m_bTrackingLinkKey)
	{
		m_pMemDC->MoveTo(m_ptAnchorLink);
		m_pMemDC->LineTo(m_ptAnchorCur);
		int nSize = 5;
		m_pMemDC->Ellipse(CRect(m_ptAnchorCur.x - nSize, m_ptAnchorCur.y - nSize, m_ptAnchorCur.x + nSize + 1, m_ptAnchorCur.y + nSize + 1));
	}

	// Blit the offscreen.....

	pDC->BitBlt(0, m_rcTrack.top, m_rcTrack.Width(), m_rcTrack.Height(), m_pMemDC, 0, 0, SRCCOPY);
}

//------------------------------------------------------------------
//
//   FUNCTION : OnPaint()
//
//   PURPOSE  : Handles WM_PAINT
//
//------------------------------------------------------------------

void CTrackWnd::OnPaint() 
{
	CPaintDC dc(this); // device context for painting

	DrawTracks(&dc);
}

//------------------------------------------------------------------
//
//   FUNCTION : OnCreate()
//
//   PURPOSE  : Handles WM_CREATE
//
//------------------------------------------------------------------

int CTrackWnd::OnCreate(LPCREATESTRUCT lpCreateStruct) 
{
	if (CWnd::OnCreate(lpCreateStruct) == -1)
		return -1;
	
	// Create the time bar dialog

	m_timeBarDlg.Create(IDD_TIMEBAR, this);
	m_timeBarDlg.ShowWindow(SW_SHOW);

	// Create the phase info dialog

	m_phaseInfoDlg.SetTimeBar(&m_timeBarDlg);
	m_phaseInfoDlg.Create(IDD_PHASEINFO, this);
	m_phaseInfoDlg.ShowWindow(SW_SHOW);

	// Get the width of a scroll bar
	
	m_nScrollWidth = GetSystemMetrics(SM_CXVSCROLL);

	// Create the scroll bar

	m_scrollBar.Create(WS_VISIBLE | SBS_VERT, CRect(0, 0, 0, 0), this, 5678);
	m_scrollBar.SetScrollRange(0, 200);
	
	m_hAccel = LoadAccelerators(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDR_TRACKACCEL));

	return 0;
}

//------------------------------------------------------------------
//
//   FUNCTION : PreCreateWindow()
//
//   PURPOSE  : Called before window creation
//
//------------------------------------------------------------------

BOOL CTrackWnd::PreCreateWindow(CREATESTRUCT& cs) 
{
	cs.style |= WS_CLIPCHILDREN;

	return CWnd::PreCreateWindow(cs);
}

//------------------------------------------------------------------
//
//   FUNCTION : PreTranslateMessage()
//
//   PURPOSE  : Handles the shortcut keys
//
//------------------------------------------------------------------

BOOL CTrackWnd::PreTranslateMessage(MSG* pMsg)
{
	if (m_hAccel && (pMsg->message >= WM_KEYFIRST) && (pMsg->message <= WM_KEYLAST))
		return TranslateAccelerator(GetSafeHwnd(), m_hAccel, pMsg);

	return CWnd::PreTranslateMessage(pMsg);
}

//------------------------------------------------------------------
//
//   FUNCTION : OnSize()
//
//   PURPOSE  : Handles WM_SIZE
//
//------------------------------------------------------------------

void CTrackWnd::OnSize(UINT nType, int cx, int cy) 
{
	CRect rcWnd;
	CRect rcClient;
	CRect rcPhaseInfo;
	CRect rcTimeBar;

	CWnd::OnSize(nType, cx, cy);

	if ((!cx) && (!cy)) return;
	
	GetClientRect(&rcClient);

	m_phaseInfoDlg.GetWindowRect(&rcPhaseInfo);
	m_timeBarDlg.GetWindowRect(&rcTimeBar);

	// Resize the phase info dialog

	m_phaseInfoDlg.MoveWindow(0, 0, rcClient.Width(), rcPhaseInfo.Height());

	// Resize the time bar dialog

	m_timeBarDlg.MoveWindow(0, rcClient.Height() - rcTimeBar.Height(), rcClient.Width() - m_nScrollWidth, rcTimeBar.Height());

	// Resize the scroll bar

	m_scrollBar.MoveWindow(rcClient.Width() - m_nScrollWidth, rcPhaseInfo.Height(), m_nScrollWidth, rcClient.Height() - rcPhaseInfo.Height());

	// Compute the track window rect

	m_phaseInfoDlg.GetWindowRect(&rcPhaseInfo);
	m_timeBarDlg.GetWindowRect(&rcTimeBar);

	ScreenToClient(&rcPhaseInfo);
	ScreenToClient(&rcTimeBar);

	m_rcTrack.left   = 0;
	m_rcTrack.top    = rcPhaseInfo.bottom;
	m_rcTrack.right  = rcClient.right;
	m_rcTrack.bottom = rcClient.Height() - rcTimeBar.Height();

	m_rcTrackClient = m_rcTrack;

	m_rcTrackClient.top = 0;
	m_rcTrackClient.bottom -= m_rcTrack.Height();

	// Setup the memory dc

	if (m_pMemDC)
	{
		m_pMemDC->SelectObject(m_pOldBitmap);
		delete m_pMemDC;
		delete m_pBitmap;
	}

	m_pMemDC = new CDC;
	m_pMemDC->CreateCompatibleDC(NULL);

	m_pMemDC->SetBkMode(TRANSPARENT);

	// Set up the initial coordinate mappings of the DC

	m_pMemDC->SetMapMode(MM_TEXT);
	m_pMemDC->SetViewportExt(m_rcTrack.Width(), m_rcTrack.Height());

	CDC *pDC = GetDC();

	m_pBitmap = new CBitmap;
	m_pBitmap->CreateCompatibleBitmap(pDC, m_rcTrack.Width(), m_rcTrack.Height());

	m_pOldBitmap = m_pMemDC->SelectObject(m_pBitmap);
}

//------------------------------------------------------------------
//
//   FUNCTION : OnEraseBkgnd()
//
//   PURPOSE  : Handles WM_ERASEBKGND
//
//------------------------------------------------------------------

BOOL CTrackWnd::OnEraseBkgnd(CDC* pDC) 
{
	return TRUE;
}

//------------------------------------------------------------------
//
//   FUNCTION : OnRButtonUp()
//
//   PURPOSE  : Handles right mouse clicking
//
//------------------------------------------------------------------

void CTrackWnd::OnRButtonUp(UINT nFlags, CPoint point) 
{		
	CMenu rbMenu;
	rbMenu.CreatePopupMenu();

	CMenu rbKeyMenu;
	rbKeyMenu.CreatePopupMenu();

	CMenu rbTrackMenu;
	rbTrackMenu.CreatePopupMenu();

	m_pSelTrack = GetTrackByPos(point.y);
	SelectKey(GetKeyByPos(point));

	CDC *pDC = GetDC();
	DrawTracks(pDC);
	ReleaseDC(pDC);

	if (!IsKeyDown(VK_CONTROL)) DeselectAllKeys();

	m_ptRbClick	= point;

	if (m_pSelTrack)
	{
		CKey *pKey = GetKeyByPos(point);

		if (pKey)
		{		
			// Key menu options

			SelectKey(pKey);

			// Redraw

			InvalidateRect(NULL, TRUE);

			rbMenu.AppendMenu(MF_POPUP, (DWORD)rbKeyMenu.GetSafeHmenu(), "&Key");

			rbKeyMenu.AppendMenu(MF_STRING, ID_TRACK_NAMEKEY, "&Name Key");
			rbKeyMenu.AppendMenu(MF_STRING, ID_TRACK_LINKKEY, "&Motion Link To Key");
			
			if (!pKey->IsLinked())
			{
				rbKeyMenu.AppendMenu(MF_STRING, ID_TRACK_EXPANDKEY, "E&xpand Key");
				rbKeyMenu.AppendMenu(MF_STRING, ID_TRACK_SETKEYLENGTH, "&Set Key Length");
			}

			if ((pKey->IsLinked()) || (IsLinkedTo(pKey))) rbKeyMenu.AppendMenu(MF_STRING, ID_TRACK_UNLINKKEY, "&Unlink Key");

			if (NumSelected() == 1) 
			{
				rbKeyMenu.AppendMenu(MF_STRING, ID_TRACK_COPYKEY, "&Copy Key");
				rbKeyMenu.AppendMenu(MF_STRING, ID_TRACK_CUTKEY, "&Cut Key");
				rbKeyMenu.AppendMenu(MF_STRING, ID_TRACK_CREATEPREFABFROMKEY, "Create &Prefab From Key");

				if (GetActivePrefab() && (GetActivePrefab()->GetTypeDesc() == pKey->GetTypeDesc()))
					rbKeyMenu.AppendMenu(MF_STRING, ID_TRACK_ASSIGNPREFABTOKEY, "&Assign Prefab To Key");

				if (pKey->GetTypeDesc()) rbKeyMenu.AppendMenu(MF_STRING, ID_TRACK_EDITKEY, "Edit &Key");
			}
			
			rbKeyMenu.AppendMenu(MF_SEPARATOR, 0, "");
			rbKeyMenu.AppendMenu(MF_STRING, ID_TRACK_DELETEKEY, "&Delete Key");
		}
		else
		{
			rbTrackMenu.AppendMenu(MF_STRING, ID_TRACK_ADDKEY, "&Add Key");

			if (GetActivePrefab())
			{
				CString sText;
				sText.Format("Add &Prefab %s", GetActivePrefab()->GetDisplayName());
				rbTrackMenu.AppendMenu(MF_STRING, ID_TRACK_ADDPREFABKEY, sText);
			}

			if (((CSpellEdApp *)AfxGetApp())->GetClipboard()->GetKey())
				rbTrackMenu.AppendMenu(MF_STRING, ID_TRACK_PASTEKEY, "&Paste Key");
		}
	}

	// Track menu options

	rbMenu.AppendMenu(MF_POPUP, (DWORD)rbTrackMenu.GetSafeHmenu(), "&Track");

	if (m_pSelTrack) rbTrackMenu.AppendMenu(MF_STRING, ID_TRACK_DELETETRACK, "&Delete Track");

	rbTrackMenu.AppendMenu(MF_STRING, ID_TRACK_INSERTTRACK, "&Insert Track");

	CPoint ptCursor = point;
	ClientToScreen(&ptCursor);
	rbMenu.TrackPopupMenu(TPM_CENTERALIGN | TPM_RIGHTBUTTON, ptCursor.x, ptCursor.y, this, NULL);		

	pDC = GetDC();
	DrawTracks(pDC);
	ReleaseDC(pDC);
	
	CWnd::OnRButtonUp(nFlags, point);
}

//------------------------------------------------------------------
//
//   FUNCTION : GetTrackByPos()
//
//   PURPOSE  : Returns the track for a given pos
//
//------------------------------------------------------------------

CTrack* CTrackWnd::GetTrackByPos(int pos)
{
	pos -= m_rcTrack.top;
	pos += m_yOffset;
	pos /= m_nTrackHeight;

	if ((pos < 0) || (pos >= (int)m_pPhase->GetTracks()->GetSize())) return NULL;

	return m_pPhase->GetTracks()->Get(pos);
}

//------------------------------------------------------------------
//
//   FUNCTION : GetKeyByPos()
//
//   PURPOSE  : Returns a key for a given position
//
//------------------------------------------------------------------

CKey* CTrackWnd::GetKeyByPos(const CPoint &pt)
{
	CTrack *pTrack = GetTrackByPos(pt.y);
	if (!pTrack) return NULL;

	int nTime = m_timeBarDlg.PosToTime(pt.x);

	CLinkListNode<CKey *> *pNode = pTrack->GetKeys()->GetHead();

	while (pNode)
	{
		int tmStart = pNode->m_Data->GetStartTime();
		int tmEnd   = pNode->m_Data->GetEndTime();

		if (nTime >= tmStart && nTime < tmEnd) return pNode->m_Data;

		pNode = pNode->m_pNext;
	}

	// Failure

	return NULL;
}

//------------------------------------------------------------------
//
//   FUNCTION : OnTrackInsertTrack()
//
//   PURPOSE  : Inserts a track, or adds one if none is selected
//
//------------------------------------------------------------------

void CTrackWnd::OnTrackInsertTrack() 
{
	if (!m_pSelTrack)
	{
		m_pPhase->AddTrack();
	}
	else
	{
		CTrack *pTrack = new CTrack;

		CLinkListNode<CTrack *> *pNode = m_pPhase->GetTracks()->GetHead();

		while (pNode)
		{
			if (pNode->m_Data == m_pSelTrack)
			{
				m_pPhase->GetTracks()->InsertAfter(pNode, pTrack);

				// Get the track after the new track, if it exists...

				pNode = pNode->m_pNext->m_pNext;

				while (pNode)
				{
					CLinkListNode<CKey *> *pKeyNode = pNode->GetData()->GetKeys()->GetHead();
					while (pKeyNode)
					{
						CKey *pKey = pKeyNode->m_Data;
						pKey->SetTrack(pKey->GetTrack() + 1);

						pKeyNode = pKeyNode->m_pNext;
					}

					pNode = pNode->m_pNext;
				}

				break;
			}

			pNode = pNode->m_pNext;
		}
	}

	// Redraw

	InvalidateRect(NULL, TRUE);

	// Refresh the phase info dialog

	m_phaseInfoDlg.Refresh();
}

//------------------------------------------------------------------
//
//   FUNCTION : AddKey()
//
//   PURPOSE  : Adds a key of the given type at the clicked point
//
//------------------------------------------------------------------

bool CTrackWnd::AddKey(const CEffectTypeDesc *pTypeDesc, CEffectPropertySet *pBase)
{
	if (!pTypeDesc || !m_pSelTrack) return false;

	CKey *pKey = new CKey(pTypeDesc);
	if (!pKey) return false;

	pKey->SetBase(pBase);
	CreateDefaultProperties(pKey);

	// Setup the parameters

	int nTimeClick = m_timeBarDlg.PosToTime(m_ptRbClick.x);
	int nTrack	   = m_pPhase->GetTracks()->GetIndex(m_pSelTrack);

	pKey->SetTrack(nTrack);
	pKey->SetStartTime(nTimeClick - 1000);
	pKey->SetEndTime(nTimeClick + 1000);

	// Get a unique ID for the key

	pKey->SetID(m_pPhase->GetUniqueID());

	// Add it to the list

	m_pSelTrack->GetKeys()->AddTail(pKey);

	// And arrange correctly

	m_pSelTrack->ArrangeKeys(pKey);

	// Redraw

	InvalidateRect(NULL, TRUE);

	// Refresh the phase info dialog

	m_phaseInfoDlg.Refresh();

	return true;
}

//------------------------------------------------------------------
//
//   FUNCTION : OnTrackAddKey()
//
//   PURPOSE  : Adds a key
//
//------------------------------------------------------------------

void CTrackWnd::OnTrackAddKey() 
{
	if (!m_pSelTrack) return;

	CFxDlg dlg;

	if (dlg.DoModal() == IDOK)
	{
		if (dlg.m_pFxRef) AddKey(dlg.m_pFxRef, NULL);
	}
}

//------------------------------------------------------------------
//
//   FUNCTION : OnTrackAddPrefabKey()
//
//   PURPOSE  : Adds a key that is based on the active prefab
//
//------------------------------------------------------------------

void CTrackWnd::OnTrackAddPrefabKey()
{
	CEffectPropertySet *pPrefab = GetActivePrefab();

	if (pPrefab) AddKey(pPrefab->GetTypeDesc(), pPrefab);
}

//------------------------------------------------------------------
//
//   FUNCTION : PasteKey()
//
//   PURPOSE  : Adds the key of the clipboard at the given point
//
//------------------------------------------------------------------

void CTrackWnd::PasteKey(const CPoint &pt)
{
	CTrack *pTrack = GetTrackByPos(pt.y);
	if (!pTrack) return;

	CSpellEdApp *pApp = (CSpellEdApp *)AfxGetApp();
	if (!pApp->GetClipboard()->GetKey()) return;

	if (GetKeyByPos(pt)) return;

	CKey *pKey = pApp->GetClipboard()->GetKey()->Clone();
	if (!pKey) return;

	// Setup the parameters

	int nTimeClick = m_timeBarDlg.PosToTime(pt.x);
	int nTrack	   = m_pPhase->GetTracks()->GetIndex(pTrack);

	pKey->SetTrack(nTrack);
	pKey->SetStartTime(nTimeClick - 1000);
	pKey->SetEndTime(nTimeClick + 1000);

	// Get a unique ID for the key

	pKey->SetID(m_pPhase->GetUniqueID());

	// Add it to the list

	pTrack->GetKeys()->AddTail(pKey);

	// And arrange correctly

	pTrack->ArrangeKeys(pKey);

	// Redraw

	InvalidateRect(NULL, TRUE);

	// Refresh the phase info dialog

	m_phaseInfoDlg.Refresh();
}

//------------------------------------------------------------------
//
//   FUNCTION : OnTrackCopyKey()
//
//   PURPOSE  : Copies the selected key to the clipboard
//
//------------------------------------------------------------------

void CTrackWnd::OnTrackCopyKey()
{
	if (m_pSelKey) ((CSpellEdApp *)AfxGetApp())->GetClipboard()->SetKey(m_pSelKey);
}

//------------------------------------------------------------------
//
//   FUNCTION : OnTrackCutKey()
//
//   PURPOSE  : Moves the selected key to the clipboard
//
//------------------------------------------------------------------

void CTrackWnd::OnTrackCutKey()
{
	OnTrackCopyKey();
	OnTrackDeleteKey();
}

//------------------------------------------------------------------
//
//   FUNCTION : OnTrackPasteKey()
//
//   PURPOSE  : Pastes a key at the point of the menu
//
//------------------------------------------------------------------

void CTrackWnd::OnTrackPasteKey()
{
	PasteKey(m_ptRbClick);
}

//------------------------------------------------------------------
//
//   FUNCTION : OnTrackPasteKeyAtMouse()
//
//   PURPOSE  : Pastes a key at the cursor
//
//------------------------------------------------------------------

void CTrackWnd::OnTrackPasteKeyAtMouse()
{
	CPoint ptCursor;
	GetCursorPos(&ptCursor);
	ScreenToClient(&ptCursor);

	PasteKey(ptCursor);
}

//------------------------------------------------------------------
//
//   FUNCTION : OnTrackCreatePrefabFromKey()
//
//   PURPOSE  : Makes a prefab with the properties of the selected key
//
//------------------------------------------------------------------

void CTrackWnd::OnTrackCreatePrefabFromKey()
{
	if (!m_pSelKey) return;

	CStringDlg dlg("Enter the name of the prefab", FALSE, this);

	if (dlg.DoModal() == IDOK)
	{
		CEffectPropertySet *pPrefab = ((CSpellEdApp *)AfxGetApp())->GetSpellMgr()->AddPrefab(m_pSelKey->GetTypeDesc());

		if (pPrefab)
		{
			*pPrefab = *m_pSelKey;
			pPrefab->Disconnect();

			CMainFrame *pMainFrame = (CMainFrame *)AfxGetMainWnd();

			CString sName;
			((CSpellEdApp *)AfxGetApp())->GetSpellMgr()->GetUniquePrefabName(dlg.m_sText, sName);
			pPrefab->SetName(sName);

			CMultiSelTreeCtrl &Tree = pMainFrame->GetPrefabListDlg()->m_tree;
			HTREEITEM hItem = Tree.InsertItem(pPrefab->GetName(), 2, 2, Tree.GetRootItem());
			Tree.SetItemData(hItem, (DWORD)pPrefab);
		}
	}
}

//------------------------------------------------------------------
//
//   FUNCTION : OnTrackAssignPrefabToKey()
//
//   PURPOSE  : Makes the active prefab the base of the selected key
//
//------------------------------------------------------------------

void CTrackWnd::OnTrackAssignPrefabToKey()
{
	if (!m_pSelKey) return;

	if (GetActivePrefab() && (GetActivePrefab()->GetTypeDesc() == m_pSelKey->GetTypeDesc()))
		m_pSelKey->SetBase(GetActivePrefab());
}

//------------------------------------------------------------------
//
//   FUNCTION : OnTrackNameKey()
//
//   PURPOSE  : Gives a name to all the selected keys
//
//------------------------------------------------------------------

void CTrackWnd::OnTrackNameKey()
{
	int nNumSelected = NumSelected();
	if (!nNumSelected) return;

	CKey *pFirstSel = GetFirstSelectedKey();
#line 972 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\TrackWnd.cpp"
	LTASSERT(pFirstSel, "Error: Selection out of sync some how");
#line 1016 "TrackWnd.cpp"

	CString sTitle("Enter Name For Keys");

	if (nNumSelected == 1)
	{
		sTitle.Format("Enter Name For %s", pFirstSel->GetTypeDesc() ? pFirstSel->GetTypeDesc()->m_pszName : "Key");
	}

	CStringDlg dlg(sTitle);
	dlg.m_sText = (nNumSelected == 1) ? pFirstSel->GetName() : "";

	if (dlg.DoModal() == IDOK)
	{
		CString sName = dlg.m_sText;
		sName.TrimLeft();
		sName.TrimRight();

		// Quotes would break the text files

		sName.Replace('\"', '\'');

		CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

		while (pTrackNode)
		{
			CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

			while (pKeyNode)
			{
				CLinkListNode<CKey *> *pNextNode = pKeyNode->m_pNext;
				CKey *pKey = pKeyNode->m_Data;

				if (pKey->IsSelected()) pKey->SetName(sName);

				pKeyNode = pNextNode;
			}

			pTrackNode = pTrackNode->m_pNext;
		}
	}

	InvalidateRect(NULL, TRUE);
}

//------------------------------------------------------------------
//
//   FUNCTION : OnTrackDeleteKey()
//
//   PURPOSE  : Deletes the selected keys
//
//------------------------------------------------------------------

void CTrackWnd::OnTrackDeleteKey() 
{
	CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

	while (pTrackNode)
	{
		CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

		while (pKeyNode)
		{
			CLinkListNode<CKey *> *pNextNode = pKeyNode->m_pNext;
			if (pKeyNode->m_Data->IsSelected())
			{
				CKey *pKey = pKeyNode->m_Data;

				// Break any links

				UnlinkKey(pKey);

				// Delete the key

				pTrackNode->m_Data->GetKeys()->Remove(pKey);
				delete pKey;
			}

			pKeyNode = pNextNode;
		}

		pTrackNode = pTrackNode->m_pNext;
	}

	SelectKey(NULL);

	// Redraw

	InvalidateRect(NULL, TRUE);

	// Refresh the phase info dialog

	m_phaseInfoDlg.Refresh();
}

//------------------------------------------------------------------
//
//   FUNCTION : OnLButtonDown()
//
//   PURPOSE  : Handles WM_LBUTTONDOWN
//
//------------------------------------------------------------------

void CTrackWnd::OnLButtonDown(UINT nFlags, CPoint point) 
{
	SetFocus();

	BOOL bCtrl = IsKeyDown(VK_CONTROL) ? TRUE : FALSE;
	BOOL bShift = IsKeyDown(VK_SHIFT) ? TRUE : FALSE;

	if (!bCtrl)
	{
		// Deselect all tracks

		CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

		while (pTrackNode)
		{
			CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

			// Deselect all keys

			while (pKeyNode)
			{
				pKeyNode->m_Data->Select(FALSE);

				pKeyNode = pKeyNode->m_pNext;
			}

			pTrackNode = pTrackNode->m_pNext;
		}
	}

	m_pSelTrack = GetTrackByPos(point.y);
	if (!m_pSelTrack) return;

	SelectKey(GetKeyByPos(point));
	if (!m_pSelKey) return;

	// Redraw !!

	InvalidateRect(NULL, TRUE);

	// Save the anchor point

	m_ptAnchor = point;

	// Check the cursor before we track....

	HCURSOR hCursor = ::GetCursor();
	HCURSOR hSizeWE = ::LoadCursor(NULL, IDC_SIZEWE);

	if ((m_pSelKey) && (m_pSelTrack))
	{
		if (!bShift)
		{
			int nRet = HitTestKey(m_pSelKey, point);

			switch (nRet)
			{
				case HT_INSIDE :
				{
					TrackMoveKey();
				}
				break;

				case HT_LEFT :
				{
					TrackMoveLeftSideKey();
				}
				break;

				case HT_RIGHT :
				{
					TrackMoveRightSideKey();
				}
				break;
			}
		}
		else if (NumSelected() == 1)
		{
			TrackCopyKey(bCtrl);
		}
	}

	CWnd::OnLButtonDown(nFlags, point);
}

//------------------------------------------------------------------
//
//   FUNCTION : TrackMoveKey()
//
//   PURPOSE  : Moves a key
//
//------------------------------------------------------------------

void CTrackWnd::TrackMoveKey()
{
	if (!m_pSelKey) return;

	if (IsLinkedTo(m_pSelKey))
	{
		int ret = AfxMessageBox("This key has been linked to, you cannot move it, Unlink ?", MB_YESNO);

		if (ret == IDYES) UnlinkKey(m_pSelKey);

		return;
	}

	HCURSOR hCursor = ::LoadCursor(NULL, IDC_SIZEWE);
	::SetCursor(hCursor);

	ShowCursor(TRUE);

	CPoint ptCursor;
	GetCursorPos(&ptCursor);

	m_ptAnchor = ptCursor;
	ScreenToClient(&m_ptAnchor);

	m_ptLast = m_ptAnchor;

	int tmStart  = m_pSelKey->GetStartTime();
	int tmEnd    = m_pSelKey->GetEndTime();
	int tmLen    = tmEnd - tmStart;
	int tmAnchor = m_timeBarDlg.PosToTime(m_ptAnchor.x);
	int tmTotal  = m_timeBarDlg.GetTotalTime();

	CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

	// Setup the anchors
	while (pTrackNode)
	{
		CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

		while (pKeyNode)
		{
			CKey *pKey = pKeyNode->m_Data;

			if (pKey->IsSelected())
			{
				pKey->SetAnchorOffset(tmAnchor - pKey->GetStartTime());
				pKey->SetAnchorLength(pKey->GetEndTime() - pKey->GetStartTime());
			}

			pKeyNode = pKeyNode->m_pNext;
		}

		pTrackNode = pTrackNode->m_pNext;
	}

	m_bTracking = TRUE;

	while (IsKeyDown(VK_LBUTTON))
	{
		// Pump messages

		MSG msg;

		while (PeekMessage(&msg, NULL, NULL, NULL, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}

		CPoint ptCursor;
		GetCursorPos(&ptCursor);
		ScreenToClient(&ptCursor);

		int nTime = m_timeBarDlg.PosToTime(ptCursor.x);
		if (ptCursor.x != m_ptLast.x)
		{
			CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

			while (pTrackNode)
			{
				CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

				while (pKeyNode)
				{
					CKey *pKey = pKeyNode->m_Data;

					if (pKey->IsSelected())
					{
						CKey *pPrev = NULL;
						CKey *pNext = NULL;
						
						CLinkListNode<CKey *> *pPrevNode = pKeyNode->m_pPrev;
						CLinkListNode<CKey *> *pNextNode = pKeyNode->m_pNext;
						
						if (pPrevNode) pPrev = pPrevNode->m_Data;
						if (pNextNode) pNext = pNextNode->m_Data;
					
						int tmNewStart = nTime - pKey->GetAnchorOffset();
						int tmNewEnd   = tmNewStart + pKey->GetAnchorLength();
						tmLen   = tmNewEnd - tmNewStart;
												
						BOOL bOkay = TRUE;
						
						// Clamp checks

						if ((!pPrev) && (tmNewStart < 0))
						{			
							pKey->SetStartTime(0);
							pKey->SetEndTime(tmLen);
							bOkay = FALSE;
						}

						if (tmNewEnd > tmTotal)
						{
							pKey->SetStartTime(tmTotal - tmLen);
							pKey->SetEndTime(tmTotal);
							bOkay = FALSE;
						}

						if ((pPrev) && (tmNewStart < pPrev->GetEndTime()))
						{
							pKey->SetStartTime(pPrev->GetEndTime());
							pKey->SetEndTime(pPrev->GetEndTime() + tmLen);
							bOkay = FALSE;
						}

						if ((pNext) && (tmNewEnd >= pNext->GetStartTime()))
						{
							pKey->SetStartTime(pNext->GetStartTime() - tmLen);
							pKey->SetEndTime(pNext->GetStartTime());
							bOkay = FALSE;
						}

						// Check for links

						CKey *pLinkedKey = NULL;
						
						if (pKey->IsLinked()) pLinkedKey = m_pPhase->GetKeyByID(pKey->GetLinkedID());

						if (pLinkedKey)
						{
							if (tmNewStart < pLinkedKey->GetStartTime() + 50)
							{
								pKey->SetStartTime(pLinkedKey->GetStartTime() + 50);
								pKey->SetEndTime(pLinkedKey->GetStartTime() + 50 + pKey->GetAnchorLength());

								bOkay = FALSE;
							}

							if (tmNewEnd >= pLinkedKey->GetEndTime() - 50)
							{
								pKey->SetStartTime(pLinkedKey->GetEndTime() - 50 - pKey->GetAnchorLength());
								pKey->SetEndTime(pLinkedKey->GetEndTime() - 50);

								bOkay = FALSE;
							}
						}

						if (bOkay)
						{
							pKey->SetStartTime(tmNewStart);
							pKey->SetEndTime(tmNewEnd);
						}
					}

					pKeyNode = pKeyNode->m_pNext;
				}

				pTrackNode = pTrackNode->m_pNext;
			}

			// Redraw !!

			CDC *pDC = GetDC();
			DrawTracks(pDC);
			ReleaseDC(pDC);
			m_ptLast = ptCursor;

			// Refresh the phase info dialog

			m_phaseInfoDlg.Refresh();
		}
	}

	m_bTracking = FALSE;


	hCursor = ::LoadCursor(NULL, IDC_ARROW);
	::SetCursor(hCursor);
}

//------------------------------------------------------------------
//
//   FUNCTION : TrackMoveLeftSideKey()
//
//   PURPOSE  : Moves a key
//
//------------------------------------------------------------------

void CTrackWnd::TrackMoveLeftSideKey()
{
	if (!m_pSelKey) return;

	if (IsLinkedTo(m_pSelKey))
	{
		int ret = AfxMessageBox("This key has been linked to, you cannot move it, Unlink ?", MB_YESNO);

		if (ret == IDYES) UnlinkKey(m_pSelKey);

		return;
	}

	HCURSOR hCursor = ::LoadCursor(NULL, IDC_SIZEWE);
	::SetCursor(hCursor);

	ShowCursor(TRUE);

	CPoint ptCursor;
	GetCursorPos(&ptCursor);

	m_ptAnchor = ptCursor;
	ScreenToClient(&m_ptAnchor);

	m_ptLast = m_ptAnchor;

	int tmStart  = m_pSelKey->GetStartTime();
	int tmEnd    = m_pSelKey->GetEndTime();
	int tmLen    = tmEnd - tmStart;
	int tmAnchor = m_timeBarDlg.PosToTime(m_ptAnchor.x);

	CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

	// Setup the anchors
	
	while (pTrackNode)
	{
		CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

		while (pKeyNode)
		{
			CKey *pKey = pKeyNode->m_Data;

			if (pKey->IsSelected())
			{
				pKey->SetAnchorOffset(tmAnchor - pKey->GetStartTime());
				pKey->SetAnchorLength(pKey->GetEndTime() - pKey->GetStartTime());
			}

			pKeyNode = pKeyNode->m_pNext;
		}

		pTrackNode = pTrackNode->m_pNext;
	}
	
	m_bTracking = TRUE;

	while (IsKeyDown(VK_LBUTTON))
	{
		// Pump messages

		MSG msg;

		while (PeekMessage(&msg, NULL, NULL, NULL, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		
		CPoint ptCursor;
		GetCursorPos(&ptCursor);
		ScreenToClient(&ptCursor);

		if (ptCursor.x != m_ptLast.x)
		{
			CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

			while (pTrackNode)
			{
				CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

				while (pKeyNode)
				{
					CKey *pKey = pKeyNode->m_Data;

					if (pKey->IsSelected())
					{
						CKey *pPrev = NULL;
						CKey *pNext = NULL;
						
						CLinkListNode<CKey *> *pPrevNode = pKeyNode->m_pPrev;
						CLinkListNode<CKey *> *pNextNode = pKeyNode->m_pNext;
						
						if (pPrevNode) pPrev = pPrevNode->m_Data;
						if (pNextNode) pNext = pNextNode->m_Data;

						int nTime = m_timeBarDlg.PosToTime(ptCursor.x);

						int tmNewStart = nTime - pKey->GetAnchorOffset();
						int tmNewEnd   = tmNewStart + pKey->GetAnchorLength();
						tmLen   = tmNewEnd - tmNewStart;

						BOOL bOkay = TRUE;
						
						// Clamp checks
									
						if ((!pPrev) && (tmNewStart < 0))
						{			
							pKey->SetStartTime(0);
							bOkay = FALSE;
						}

						if ((pPrev) && (tmNewStart < pPrev->GetEndTime()))
						{
							pKey->SetStartTime(pPrev->GetEndTime());
							bOkay = FALSE;
						}

						if (tmNewStart >= pKey->GetEndTime() - 100)
						{
							tmNewStart = pKey->GetEndTime() - 100;
						}

						// Check for links

						CKey *pLinkedKey = NULL;
						
						if (pKey->IsLinked()) pLinkedKey = m_pPhase->GetKeyByID(pKey->GetLinkedID());

						if (pLinkedKey)
						{
							if (tmNewStart < pLinkedKey->GetStartTime() + 50)
							{
								pKey->SetStartTime(pLinkedKey->GetStartTime() + 50);

								bOkay = FALSE;
							}
						}

						if (bOkay)
						{
							pKey->SetStartTime(tmNewStart);
						}
					}

					pKeyNode = pKeyNode->m_pNext;
				}

				pTrackNode = pTrackNode->m_pNext;
			}

			// Refresh the phase info dialog

			m_phaseInfoDlg.Refresh();

			// Redraw !!

			CDC *pDC = GetDC();
			DrawTracks(pDC);
			ReleaseDC(pDC);
			m_ptLast = ptCursor;
		}
	}

	m_bTracking = FALSE;


	hCursor = ::LoadCursor(NULL, IDC_ARROW);
	::SetCursor(hCursor);
}

//------------------------------------------------------------------
//
//   FUNCTION : TrackMoveRightSideKey()
//
//   PURPOSE  : Moves a key
//
//------------------------------------------------------------------

void CTrackWnd::TrackMoveRightSideKey()
{
	if (!m_pSelKey) return;

	if (IsLinkedTo(m_pSelKey))
	{
		int ret = AfxMessageBox("This key has been linked to, you cannot move it, Unlink ?", MB_YESNO);

		if (ret == IDYES) UnlinkKey(m_pSelKey);

		return;
	}

	HCURSOR hCursor = ::LoadCursor(NULL, IDC_SIZEWE);
	::SetCursor(hCursor);

	ShowCursor(TRUE);

	CPoint ptCursor;
	GetCursorPos(&ptCursor);

	m_ptAnchor = ptCursor;
	ScreenToClient(&m_ptAnchor);

	m_ptLast = m_ptAnchor;

	int tmStart  = m_pSelKey->GetStartTime();
	int tmEnd    = m_pSelKey->GetEndTime();
	int tmLen    = tmEnd - tmStart;
	int tmAnchor = m_timeBarDlg.PosToTime(m_ptAnchor.x);
	int tmTotal	 = m_timeBarDlg.GetTotalTime();
	
	m_bTracking = TRUE;

	CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

	// Setup the anchors
	
	while (pTrackNode)
	{
		CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

		while (pKeyNode)
		{
			CKey *pKey = pKeyNode->m_Data;

			if (pKey->IsSelected())
			{
				pKey->SetAnchorOffset(tmAnchor - pKey->GetStartTime());
				pKey->SetAnchorLength(pKey->GetEndTime() - pKey->GetStartTime());
			}

			pKeyNode = pKeyNode->m_pNext;
		}

		pTrackNode = pTrackNode->m_pNext;
	}

	while (IsKeyDown(VK_LBUTTON))
	{
		// Pump messages

		MSG msg;

		while (PeekMessage(&msg, NULL, NULL, NULL, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		
		CPoint ptCursor;
		GetCursorPos(&ptCursor);
		ScreenToClient(&ptCursor);

		if (ptCursor.x != m_ptLast.x)
		{
			CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

			while (pTrackNode)
			{
				CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

				while (pKeyNode)
				{
					CKey *pKey = pKeyNode->m_Data;

					if (pKey->IsSelected())
					{
						CKey *pPrev = NULL;
						CKey *pNext = NULL;
						
						CLinkListNode<CKey *> *pPrevNode = pKeyNode->m_pPrev;
						CLinkListNode<CKey *> *pNextNode = pKeyNode->m_pNext;
						
						if (pPrevNode) pPrev = pPrevNode->m_Data;
						if (pNextNode) pNext = pNextNode->m_Data;

						int nTime = m_timeBarDlg.PosToTime(ptCursor.x);
					
						int tmNewEnd = nTime - pKey->GetAnchorOffset() + pKey->GetAnchorLength();

						BOOL bOkay = TRUE;
						
						// Clamp checks
									
						if ((pNext) && (tmNewEnd >= pNext->GetStartTime()))
						{
							pKey->SetEndTime(pNext->GetStartTime());
							bOkay = FALSE;
						}

						if (tmNewEnd > tmTotal)
						{
							pKey->SetEndTime(tmTotal);
							bOkay = FALSE;
						}

						if (tmNewEnd <= pKey->GetStartTime() + 100)
						{
							tmNewEnd = pKey->GetStartTime() +  100;
						}

						// Check for links

						CKey *pLinkedKey = NULL;
						
						if (pKey->IsLinked()) pLinkedKey = m_pPhase->GetKeyByID(pKey->GetLinkedID());

						if (pLinkedKey)
						{
							if (tmNewEnd >= pLinkedKey->GetEndTime() - 50)
							{
								pKey->SetEndTime(pLinkedKey->GetEndTime() - 50);

								bOkay = FALSE;
							}
						}
						
						if (bOkay)
						{
							pKey->SetEndTime(tmNewEnd);
						}
					}

					pKeyNode = pKeyNode->m_pNext;
				}

				pTrackNode = pTrackNode->m_pNext;
			}

			// Redraw !!

			CDC *pDC = GetDC();
			DrawTracks(pDC);
			ReleaseDC(pDC);
			m_ptLast = ptCursor;

			// Refresh the phase info dialog

			m_phaseInfoDlg.Refresh();
		}
	}

	m_bTracking = FALSE;


	hCursor = ::LoadCursor(NULL, IDC_ARROW);
	::SetCursor(hCursor);
}

//------------------------------------------------------------------
//
//   FUNCTION : TrackCopyKey()
//
//   PURPOSE  : Copies a key
//
//------------------------------------------------------------------

void CTrackWnd::TrackCopyKey(BOOL bRemoveOriginal)
{
	if (!m_pSelKey) return;

	if (bRemoveOriginal)
	{
		if ((IsLinkedTo(m_pSelKey)) || (m_pSelKey->IsLinked()))
		{
			if (MessageBox("You must unlink this key first, would you like to unlink it?", "Move Key", MB_YESNO | MB_ICONQUESTION) == IDNO)
				return;

			UnlinkKey(m_pSelKey);
		}
	}

	m_bTracking = TRUE;

	// Clone the selected key

	if (bRemoveOriginal)
	{
		m_pCopyKey = m_pSelKey;
		m_pSelTrack->GetKeys()->Remove(m_pSelKey);
	}
	else
	{
		m_pCopyKey = m_pSelKey->Clone();
		m_pCopyKey->SetID(m_pPhase->GetUniqueID());
	}

	// Save the key rect

	m_rcCopyKey = GetKeyRect(m_pSelKey);
	m_rcCopyKey.left   -= m_ptAnchor.x;
	m_rcCopyKey.top    -= m_ptAnchor.y;
	m_rcCopyKey.right  -= m_ptAnchor.x;
	m_rcCopyKey.bottom -= m_ptAnchor.y;

	m_ptLast = m_ptAnchor;

	while (IsKeyDown(VK_LBUTTON))
	{
		// Pump messages

		MSG msg;

		while (PeekMessage(&msg, NULL, NULL, NULL, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		
		CPoint ptCursor;
		GetCursorPos(&ptCursor);
		ScreenToClient(&ptCursor);

		if (ptCursor != m_ptLast)
		{
			m_ptLast = ptCursor;

			// Redraw !!

			InvalidateRect(NULL, TRUE);
		}
	}

	// Lets see if we can add it....

	CTrack *pTrack = GetTrackByPos(m_ptLast.y);

	if (!pTrack)
		pTrack = m_pPhase->AddTrack();

	if (pTrack)
	{
		// Valid track, calculate the new times for the key

		int nStart = m_timeBarDlg.PosToTime(m_ptLast.x + m_rcCopyKey.left);
		int nEnd   = m_timeBarDlg.PosToTime(m_ptLast.x + m_rcCopyKey.right);

		if (GetKeyByPos(m_ptLast))
		{
			// There is a key already, so this one goes back

			if (bRemoveOriginal)
			{
				m_pSelTrack->GetKeys()->AddTail(m_pCopyKey);
				m_pSelTrack->ArrangeKeys(m_pCopyKey);
			}
			else
			{
				delete m_pCopyKey;
			}
		}
		else
		{
			m_pCopyKey->SetStartTime(nStart);
			m_pCopyKey->SetEndTime(nEnd);

			// No key here so go ahead and add it

			m_pCopyKey->SetTrack(m_pPhase->GetTracks()->GetIndex(pTrack));

			pTrack->GetKeys()->AddTail(m_pCopyKey);
			pTrack->ArrangeKeys(m_pCopyKey);
		}
	}

	// Redraw

	InvalidateRect(NULL, TRUE);

	// Reset copy key

	m_pCopyKey = NULL;

	// Stop tracking

	m_bTracking = FALSE;
}

//------------------------------------------------------------------
//
//   FUNCTION : OnSetCursor()
//
//   PURPOSE  : Handles WM_SETCURSOR
//
//------------------------------------------------------------------

BOOL CTrackWnd::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message) 
{
	return FALSE;
}

//------------------------------------------------------------------
//
//   FUNCTION : OnMouseMove()
//
//   PURPOSE  : Handles WM_MOUSEMOVE
//
//------------------------------------------------------------------

void CTrackWnd::OnMouseMove(UINT nFlags, CPoint point) 	
{
	if (m_bTracking) return;

	// Check to see if we need to change the cursor....

	BOOL bSetLeftRight = FALSE;

	CRect rcKey;

	CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

	while (pTrackNode)
	{
		CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

		// Deselect all keys

		while (pKeyNode)
		{
			CRect rcKey = GetKeyRect(pKeyNode->m_Data);

			if (rcKey.PtInRect(point))
			{
				// We have a winner

				int left  = abs(point.x - rcKey.left);
				int right = abs(rcKey.right - point.x);

				if ((left < 4) || (right < 4))
				{
					bSetLeftRight = TRUE;
				}
			}

			pKeyNode = pKeyNode->m_pNext;
		}

		pTrackNode = pTrackNode->m_pNext;
	}

	if (bSetLeftRight)
	{
		HCURSOR hCursor = ::LoadCursor(NULL, IDC_SIZEWE);
		::SetCursor(hCursor);
	}
	else
	{
		HCURSOR hCursor = ::LoadCursor(NULL, IDC_ARROW);
		::SetCursor(hCursor);
	}

	CWnd::OnMouseMove(nFlags, point);
}

//------------------------------------------------------------------
//
//   FUNCTION : GetKeyRect()
//
//   PURPOSE  : Returns rectangle for a key
//
//------------------------------------------------------------------

CRect CTrackWnd::GetKeyRect(CKey *pKey)
{
#line 1898 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\TrackWnd.cpp"
	LTASSERT(pKey, "Error: Unexpected NULL key passed into GetKeyRect");
#line 1978 "TrackWnd.cpp"

	CRect rcKey;

	rcKey.left   = m_timeBarDlg.TimeToPos(pKey->GetStartTime());
	rcKey.right  = m_timeBarDlg.TimeToPos(pKey->GetEndTime());
	rcKey.top	 = m_rcTrack.top + (pKey->GetTrack() * m_nTrackHeight) - m_yOffset;
	rcKey.bottom = rcKey.top + m_nTrackHeight;

	return rcKey;
}

//------------------------------------------------------------------
//
//   FUNCTION : HitTestKey()
//
//   PURPOSE  : Performs hit testing on a specific key
//
//------------------------------------------------------------------

int CTrackWnd::HitTestKey(CKey *pKey, const CPoint &ptTest)
{
	CRect rcKey = GetKeyRect(pKey);

	if (rcKey.PtInRect(ptTest))
	{
		int left  = abs(ptTest.x - rcKey.left);
		int right = abs(rcKey.right - ptTest.x);

		if (left < 4) return HT_LEFT;
		if (right < 4) return HT_RIGHT;
		
		return HT_INSIDE;
	}
	else
	{
		return HT_OUTSIDE;
	}
}

//------------------------------------------------------------------
//
//   FUNCTION : OnTrackExpandKey()
//
//   PURPOSE  : Expands the selected keys
//
//------------------------------------------------------------------

void CTrackWnd::OnTrackExpandKey() 
{
	CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

	while (pTrackNode)
	{
		CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

		while (pKeyNode)
		{
			if (pKeyNode->m_Data->IsSelected())
			{
				if (pKeyNode->m_pPrev)
				{
					pKeyNode->m_Data->SetStartTime(pKeyNode->m_pPrev->m_Data->GetEndTime());
				}
				else
				{
					pKeyNode->m_Data->SetStartTime(0);
				}

				if (pKeyNode->m_pNext)
				{
					pKeyNode->m_Data->SetEndTime(pKeyNode->m_pNext->m_Data->GetStartTime());
				}
				else
				{
					pKeyNode->m_Data->SetEndTime(m_timeBarDlg.GetTotalTime());
				}
			}

			pKeyNode = pKeyNode->m_pNext;
		}

		pTrackNode = pTrackNode->m_pNext;
	}

	// Redraw....

	InvalidateRect(NULL, TRUE);
}

//------------------------------------------------------------------
//
//   FUNCTION : GetKeyByPt()
//
//   PURPOSE  : Returns a given key under a point or NULL
//
//------------------------------------------------------------------

CKey* CTrackWnd::GetKeyByPt(const CPoint &ptTest)
{
	CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

	while (pTrackNode)
	{
		CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

		// Deselect all keys

		while (pKeyNode)
		{
			CRect rcKey = GetKeyRect(pKeyNode->m_Data);

			if (rcKey.PtInRect(ptTest))
			{
				return pKeyNode->m_Data;
			}

			pKeyNode = pKeyNode->m_pNext;
		}

		pTrackNode = pTrackNode->m_pNext;
	}	
	
	// Failure !!

	return NULL;
}

//------------------------------------------------------------------
//
//   FUNCTION : OnLButtonDblClk()
//
//   PURPOSE  : Handles WM_LBUTTONDBLCLK
//
//------------------------------------------------------------------

void CTrackWnd::OnLButtonDblClk(UINT nFlags, CPoint point) 
{
	//see if they have any modifiers held down to quickly access different components
	OnTrackEditKey();	

	CWnd::OnLButtonDblClk(nFlags, point);
}

//------------------------------------------------------------------
//
//   FUNCTION : OnTrackEditKey()
//
//   PURPOSE  : Edits a keys properties
//
//------------------------------------------------------------------

void CTrackWnd::OnTrackEditKey() 
{
	// Return if we don't have a selected key

	if (!m_pSelKey) return;	

	CFxPropDlg dlg(m_pSelKey, this);

	if (dlg.DoModal() == IDOK)
	{
		*(CEffectPropertySet *)m_pSelKey = dlg.GetPropertySet();
	}
}

//------------------------------------------------------------------
//
//   FUNCTION : OnRButtonDown()
//
//   PURPOSE  : 
//
//------------------------------------------------------------------

void CTrackWnd::OnRButtonDown(UINT nFlags, CPoint point) 
{
	CWnd::OnRButtonDown(nFlags, point);
}

//------------------------------------------------------------------
//
//   FUNCTION : DestroyWindow()
//
//   PURPOSE  : Destroys the track window
//
//------------------------------------------------------------------

BOOL CTrackWnd::DestroyWindow() 
{
	return CWnd::DestroyWindow();
}

//------------------------------------------------------------------
//
//   FUNCTION : PostNcDestroy()
//
//   PURPOSE  : Called after the window is destroyed
//
//------------------------------------------------------------------

void CTrackWnd::PostNcDestroy() 
{
	if (m_pMemDC)
	{
		m_pMemDC->SelectObject(m_pOldBitmap);

		delete m_pMemDC;
		delete m_pBitmap;
	}
	
	CWnd::PostNcDestroy();
}

//------------------------------------------------------------------
//
//   FUNCTION : SelectKey()
//
//   PURPOSE  : Selects a key
//
//------------------------------------------------------------------

void CTrackWnd::SelectKey(CKey *pKey)
{
	// Select the key

	if (pKey)
	{
		pKey->Select(TRUE);
		m_pSelKey = pKey;
	}
	else
	{
		m_pSelKey = NULL;
	}

	// Update the phase info dialog

	m_phaseInfoDlg.Refresh();
}

//------------------------------------------------------------------
//
//   FUNCTION : DeselectAllKeys()
//
//   PURPOSE  : Deselects any selected keys
//
//------------------------------------------------------------------

void CTrackWnd::DeselectAllKeys()
{
	// Deselect all tracks

	CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

	while (pTrackNode)
	{
		CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

		// Deselect all keys

		while (pKeyNode)
		{
			pKeyNode->m_Data->Select(FALSE);

			pKeyNode = pKeyNode->m_pNext;
		}

		pTrackNode = pTrackNode->m_pNext;
	}
}

//------------------------------------------------------------------
//
//   FUNCTION : OnVScroll()
//
//   PURPOSE  : Handles WM_VSCROLL
//
//------------------------------------------------------------------

void CTrackWnd::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar) 
{
	if (pScrollBar == &m_scrollBar)
	{
		int nCurPos = m_scrollBar.GetScrollPos();

		switch (nSBCode)
		{
			case SB_LINEUP :
			{
				nCurPos -= 5;
			}
			break;

			case SB_LINEDOWN :
			{
				nCurPos += 5;
			}
			break;

			case SB_PAGEUP :
			{
				nCurPos -= 20;
			}
			break;

			case SB_PAGEDOWN :
			{
				nCurPos += 20;
			}
			break;

			case SB_THUMBTRACK :
			{
				nCurPos = (int)nPos;
			}
			break;
		}

		SCROLLINFO si;

		si.cbSize = sizeof(SCROLLINFO);
		si.fMask  = SIF_ALL;
		si.nMax   = 200;
		si.nMin	  = 0;
		si.nPage  = 10;
		si.nPos	  = nCurPos;

		m_scrollBar.SetScrollInfo(&si);

		m_yOffset = nCurPos * 4;

		CDC *pDC = GetDC();
		DrawTracks(pDC);
		ReleaseDC(pDC);
	}

	CWnd::OnVScroll(nSBCode, nPos, pScrollBar);
}

//------------------------------------------------------------------
//
//   FUNCTION : GetFirstSelectedKey()
//
//   PURPOSE  : Returns the first key that is selected
//
//------------------------------------------------------------------

CKey* CTrackWnd::GetFirstSelectedKey()
{
	CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

	while (pTrackNode)
	{
		CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

		while (pKeyNode)
		{
			if (pKeyNode->m_Data->IsSelected()) return pKeyNode->m_Data;

			pKeyNode = pKeyNode->m_pNext;
		}

		pTrackNode = pTrackNode->m_pNext;
	}

	return NULL;
}

//------------------------------------------------------------------
//
//   FUNCTION : SingleKeySelected()
//
//   PURPOSE  : Returns whether or not only one key is selected
//
//------------------------------------------------------------------

int CTrackWnd::NumSelected()
{
	CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

	int nSelCount = 0;
	
	while (pTrackNode)
	{
		CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

		while (pKeyNode)
		{
			if (pKeyNode->m_Data->IsSelected())
			{
				nSelCount ++;
			}
			
			pKeyNode = pKeyNode->m_pNext;
		}

		pTrackNode = pTrackNode->m_pNext;
	}

	return nSelCount;
}

//------------------------------------------------------------------
//
//   FUNCTION : OnTrackDeleteTrack()
//
//   PURPOSE  : Deletes the currently selected track altogether
//
//------------------------------------------------------------------

void CTrackWnd::OnTrackDeleteTrack() 
{
	if (!m_pSelTrack) return;
	
	CString sMessage;
	sMessage.Format("Are you sure you want to delete this track and the %d keys it contains?", m_pSelTrack->GetKeys()->GetSize());

	if (MessageBox(sMessage, "Delete Track", MB_YESNO | MB_ICONQUESTION) == IDNO) return;
	
	int nTrackIndex = m_pPhase->GetTracks()->GetIndex(m_pSelTrack);
	
	if ((nTrackIndex < 0) || (nTrackIndex > (int)m_pPhase->GetTracks()->GetSize())) return;

	// Delete the track

	m_pPhase->GetTracks()->Remove(m_pSelTrack);
	delete m_pSelTrack;

	// Renumber all the keys

	CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

	while (pTrackNode)
	{
		CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

		while (pKeyNode)
		{
			if ((int)pKeyNode->m_Data->GetTrack() > nTrackIndex) pKeyNode->m_Data->SetTrack(pKeyNode->m_Data->GetTrack() - 1);
			
			pKeyNode = pKeyNode->m_pNext;
		}
		
		pTrackNode = pTrackNode->m_pNext;
	}

	m_pSelTrack = NULL;
	m_pSelKey = NULL;

	// Redraw
	
	Invalidate();
}

//------------------------------------------------------------------
//
//   FUNCTION : OnTrackLinkKey()
//
//   PURPOSE  : Tries to link one key to another
//
//------------------------------------------------------------------

void CTrackWnd::OnTrackLinkKey() 
{
	if (!m_pSelKey) return;
	if (!m_pSelTrack) return;

	// Track....

	CRect rcSrc = GetKeyRect(m_pSelKey);

	m_ptAnchorLink.x = (rcSrc.left + rcSrc.right) >> 1;
	m_ptAnchorLink.y = (rcSrc.top + rcSrc.bottom) >> 1;
	m_ptAnchorLink.y -= m_rcTrack.top;
	
	m_bTrackingLinkKey = TRUE;

	CDC *pDC = GetDC();

	CPoint ptCursor;
	GetCursorPos(&ptCursor);
	ScreenToClient(&ptCursor);
	ptCursor.y -= m_yOffset;

	m_ptLast	  = ptCursor;
	m_ptAnchorCur = ptCursor;

	DrawTracks(pDC);

	while (!IsKeyDown(VK_LBUTTON))
	{
		// Track the point

		GetCursorPos(&ptCursor);
		ScreenToClient(&ptCursor);
		ptCursor.y -= m_rcTrack.top;
		m_ptAnchorCur = ptCursor;

		if (m_ptLast != ptCursor)
		{
			DrawTracks(pDC);
			m_ptLast = ptCursor;
		}
	}

	m_ptLast.y += m_rcTrack.top;
	CKey *pKey = GetKeyByPt(m_ptLast);

	// Link the key
	
	if ((pKey) && (pKey != m_pSelKey))
	{
		// Verify that we can link to this key

		if ((m_pSelKey->GetStartTime() > pKey->GetStartTime()) && 
			(m_pSelKey->GetEndTime() < pKey->GetEndTime()))
		{	
			m_pSelKey->SetMotionLink(pKey->GetID());
		}
		else
		{
			AfxMessageBox("You cannot link this key, its boundaries are outside of the target key", MB_ICONEXCLAMATION);
		}
	}

	m_bTrackingLinkKey = FALSE;
	DrawTracks(pDC);

	ReleaseDC(pDC);
}

//------------------------------------------------------------------
//
//   FUNCTION : OnTrackUnlinkkey()
//
//   PURPOSE  : Unlinks the selected keys
//
//------------------------------------------------------------------

void CTrackWnd::OnTrackUnlinkkey() 
{
	CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

	while (pTrackNode)
	{
		CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

		while (pKeyNode)
		{
			if (pKeyNode->m_Data->IsSelected()) UnlinkKey(pKeyNode->m_Data);

			pKeyNode = pKeyNode->m_pNext;
		}

		pTrackNode = pTrackNode->m_pNext;
	}

	Invalidate();
}

//------------------------------------------------------------------
//
//   FUNCTION : IsLinkedTo()
//
//   PURPOSE  : Returns whether this key has links
//
//------------------------------------------------------------------

BOOL CTrackWnd::IsLinkedTo(CKey *pKey)
{
	CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

	while (pTrackNode)
	{
		CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

		while (pKeyNode)
		{
			if ((pKey != pKeyNode->m_Data) && (pKeyNode->m_Data->IsLinked()) && (pKeyNode->m_Data->GetLinkedID() == pKey->GetID()))
			{
				return TRUE;
			}
			
			pKeyNode = pKeyNode->m_pNext;
		}

		pTrackNode = pTrackNode->m_pNext;
	}

	// No links....

	return FALSE;
}

//------------------------------------------------------------------
//
//   FUNCTION : UnlinkKey()
//
//   PURPOSE  : Unlinks a key
//
//------------------------------------------------------------------

void CTrackWnd::UnlinkKey(CKey *pKey)
{
	CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

	while (pTrackNode)
	{
		CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

		while (pKeyNode)
		{
			if ((pKey != pKeyNode->m_Data) && (pKeyNode->m_Data->IsLinked()) && (pKeyNode->m_Data->GetLinkedID() == pKey->GetID()))
			{
				pKeyNode->m_Data->ClearMotionLink();
			}
			
			pKeyNode = pKeyNode->m_pNext;
		}

		pTrackNode = pTrackNode->m_pNext;
	}

	pKey->ClearMotionLink();

	// Redraw

	Invalidate();
}

//------------------------------------------------------------------
//
//   FUNCTION : OnTrackSetKeyLength()
//
//   PURPOSE  : Sets the length of the selected keys
//
//------------------------------------------------------------------

void CTrackWnd::OnTrackSetKeyLength() 
{
	int nLength = m_pSelKey ? (m_pSelKey->GetEndTime() - m_pSelKey->GetStartTime()) : 0;

	CIntDlg dlg(nLength, "Enter Key Length in Milliseconds");

	if (dlg.DoModal() == IDOK)
	{
		CLinkListNode<CTrack *> *pTrackNode = m_pPhase->GetTracks()->GetHead();

		while (pTrackNode)
		{
			CLinkListNode<CKey *> *pKeyNode = pTrackNode->m_Data->GetKeys()->GetHead();

			while (pKeyNode)
			{
				CKey *pKey = pKeyNode->m_Data;

				if (pKey->IsSelected())
				{
					pKey->SetEndTime(pKey->GetStartTime() + dlg.m_int);
					m_pPhase->GetTrack(pKey->GetTrack())->ArrangeKeys(pKey);
				}

				pKeyNode = pKeyNode->m_pNext;
			}

			pTrackNode = pTrackNode->m_pNext;
		}

		// Redraw....

		InvalidateRect(NULL, TRUE);
	}
}
