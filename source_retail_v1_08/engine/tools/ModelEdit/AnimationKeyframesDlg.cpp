// AnimationKeyframesDlg.cpp: a dialog of the 1.08 tool that nothing opens
//
//////////////////////////////////////////////////////////////////////

#include "precompile.h"
#include "ModelEdit.h"
#include "AnimationKeyframesDlg.h"

IMPLEMENT_DYNAMIC(CAnimationKeyframesDlg, CDialog)

CAnimationKeyframesDlg::CAnimationKeyframesDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CAnimationKeyframesDlg::IDD, pParent)
{
}

CAnimationKeyframesDlg::~CAnimationKeyframesDlg()
{
}

void CAnimationKeyframesDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAnimationKeyframesDlg, CDialog)
	ON_WM_SIZE()
END_MESSAGE_MAP()

BOOL CAnimationKeyframesDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	return TRUE;
}

void CAnimationKeyframesDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
}
