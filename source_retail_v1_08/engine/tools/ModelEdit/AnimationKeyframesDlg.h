// AnimationKeyframesDlg.h: a dialog of the 1.08 tool that nothing opens (class name from its
// runtime class, name of IDD_ANIMATION_KEYFRAMES reconstructed)
//
//////////////////////////////////////////////////////////////////////

#ifndef __ANIMATIONKEYFRAMESDLG_H__
#define __ANIMATIONKEYFRAMESDLG_H__

#include "resource.h"

class CAnimationKeyframesDlg : public CDialog
{
	DECLARE_DYNAMIC(CAnimationKeyframesDlg)

public:
	CAnimationKeyframesDlg(CWnd* pParent = NULL);
	virtual ~CAnimationKeyframesDlg();

	enum { IDD = IDD_ANIMATION_KEYFRAMES };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();

	afx_msg void OnSize(UINT nType, int cx, int cy);

	DECLARE_MESSAGE_MAP()
};

#endif // __ANIMATIONKEYFRAMESDLG_H__
