#ifndef __RECORDFRAME_H__
#define __RECORDFRAME_H__
#include "BaseFrame.h"
#include "SimpleSplitter.h"
class CRecordFrame : public CBaseFrame
{
    DECLARE_DYNCREATE(CRecordFrame)
    DECLARE_MESSAGE_MAP()
public:
    static bool CloseAll();
    CRecordFrame();
    virtual ~CRecordFrame();
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
    virtual BOOL OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext* pContext);
    virtual void RecalcLayout(BOOL bNotify = TRUE);
protected:
    void RepositionBars(UINT nIDFirst,UINT nIDLast,UINT nIDLeftOver,UINT nFlags,LPRECT lpRectParam,LPCRECT lpRectClient,BOOL bStretch);
    bool CreateSplitter();
    bool CreateStatusBar();
    bool CreateToolBar();
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnClose();
    afx_msg void OnDestroy();
    afx_msg void OnToolBarDropDown(NMHDR* pNMHDR,LRESULT* pResult);
    afx_msg void OnValidateRecord();
    CReBar m_wndReBar;
    CSimpleSplitter* m_pSplitter;
    static std::vector<CRecordFrame*> m_Frames;
};
#endif
