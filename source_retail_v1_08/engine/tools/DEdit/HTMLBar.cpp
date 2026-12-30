// HTMLBar.cpp : implementation file
//

#include "bdefs.h"
#include "dedit.h"
#include "htmlbar.h"
#include "htmlctrl.h"

IMPLEMENT_DYNAMIC(CHtmlBar, CMRCSizeDialogBar)

BEGIN_MESSAGE_MAP(CHtmlBar, CMRCSizeDialogBar)
	ON_WM_SIZE()
END_MESSAGE_MAP()

CHtmlBar::CHtmlBar(int nStyle) :
	CMRCSizeDialogBar(nStyle)
{
	m_pHTMLCtrl = new CHtmlCtrl;
}

CHtmlBar::~CHtmlBar()
{
	if(m_pHTMLCtrl)
	{
		delete m_pHTMLCtrl;
		m_pHTMLCtrl = NULL;
	}
}




















bool CHtmlBar::Init(CWnd* pParent)
{
	static CString sClassName;
	if(sClassName.IsEmpty())
		sClassName = AfxRegisterWndClass(CS_DBLCLKS);

	if(!Create(pParent, IDD_HTMLBAR, CBRS_LEFT | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC, ID_VIEW_HELP_WINDOW))
		return false;

	EnableDocking(CBRS_ALIGN_ANY);

	CString sTitle;
	sTitle.LoadString(IDS_HTMLBAR_TITLE);
	SetWindowText(sTitle);

	Invalidate();
	UpdateWindow();

	LTASSERT(m_pHTMLCtrl, "CHtmlBar::OnCreate");
	if(!m_pHTMLCtrl)
		return false;

	m_pHTMLCtrl->CreateFromStatic(IDC_HTMLBAR_BROWSER, this);
	return true;
}

void CHtmlBar::OnSize(UINT nType, int cx, int cy)
{
	CMRCSizeDialogBar::OnSize(nType, cx, cy);

	if(m_pHTMLCtrl && ::IsWindow(m_pHTMLCtrl->GetSafeHwnd()))
	{
		// Leave some room for the grippers
		if(IsHorzDocked())
			m_pHTMLCtrl->SetWindowPos(NULL, 2, 0, cx - 4, cy - 8, 0);
		else if(IsVertDocked())
			m_pHTMLCtrl->SetWindowPos(NULL, 0, 3, cx - 4, cy - 12, 0);
		else
			m_pHTMLCtrl->SetWindowPos(NULL, 2, 3, cx - 4, cy - 8, 0);
	}
}
