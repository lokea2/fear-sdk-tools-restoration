#ifndef __PROPRICHEDITCTRL_H__
#define __PROPRICHEDITCTRL_H__
class CPropRichEditCtrl : public CRichEditCtrl
{
    DECLARE_DYNAMIC(CPropRichEditCtrl)
    DECLARE_MESSAGE_MAP()
public:
    CPropRichEditCtrl();
    virtual ~CPropRichEditCtrl();
    void Init();
protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg UINT OnGetDlgCode();
};
#endif
