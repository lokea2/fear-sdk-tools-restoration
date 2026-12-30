#ifndef __PROPERTIESBASEDLG_H__
#define __PROPERTIESBASEDLG_H__
class CPropertiesBaseDlg : public CPropertySheet
{
    DECLARE_DYNAMIC(CPropertiesBaseDlg)
    DECLARE_MESSAGE_MAP()
public:
    CPropertiesBaseDlg(LPCTSTR szCaption, CWnd* pParent = NULL, UINT nPage = 0);
    virtual ~CPropertiesBaseDlg();
    virtual int DoModal();
protected:
    virtual BOOL OnInitDialog();
};
#endif
