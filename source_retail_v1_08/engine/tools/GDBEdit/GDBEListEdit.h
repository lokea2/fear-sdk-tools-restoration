#ifndef __GDBELISTEDIT_H__
#define __GDBELISTEDIT_H__
class CGDBEListEdit : public CRichEditCtrl
{
    DECLARE_DYNAMIC(CGDBEListEdit)
    DECLARE_MESSAGE_MAP()
public:
    CGDBEListEdit();
    virtual ~CGDBEListEdit();
protected:
    afx_msg LRESULT OnChar(WPARAM wParam, LPARAM lParam);
};
#endif
