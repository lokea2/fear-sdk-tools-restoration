#include "stdafx.h"
#include "GDBEdit.h"
#include "GDBEditDoc.h"
#include "GDBEditMgr.h"
#include "MainFrm.h"

IMPLEMENT_DYNCREATE(CGDBEditDoc, CDocument)
BEGIN_MESSAGE_MAP(CGDBEditDoc, CDocument)
END_MESSAGE_MAP()

bool CGDBEditDoc::CloseRecord()
{
    if(m_pRecord)
    {
        UpdateAllViews(NULL, 3);
        CGDBEditRecord* pRecord = m_pRecord;
        m_pRecord = NULL;
        pRecord->CloseDocument();
        pRecord->Release();
    }
    return true;
}

void CGDBEditDoc::OnCloseDocument()
{
    CloseRecord();
    CDocument::OnCloseDocument();
}

int CGDBEditDoc::OnDatabaseNotify(uint32 nMessage, void* pData, void* pUser)
{
    CGDBEditDoc* pDoc = static_cast<CGDBEditDoc*>(pUser);
    switch(nMessage)
    {
    case 31:
        if(pDoc->m_pRecord == pData && pDoc->m_pRecord)
        {
            pDoc->UpdateAllViews(NULL, 3);
            CGDBEditRecord* pRecord = pDoc->m_pRecord;
            pDoc->m_pRecord = NULL;
            pRecord->CloseDocument();
            pRecord->Release();
        }
        break;
    case 60:
        if(!pData || pDoc->m_pRecord == pData)
            pDoc->UpdateAllViews(NULL, 5);
        break;
    }
    return 0;
}

CGDBEditDoc::CGDBEditDoc()
{
    m_pRecord = NULL;
    theApp.m_GDBEditMgr.AddNotify(OnDatabaseNotify, this);
}

BOOL CGDBEditDoc::IsModified()
{
    return m_bModified;
}

void CGDBEditDoc::SetModifiedFlag(BOOL bModified)
{
    m_bModified = bModified;
}

CGDBEditDoc::~CGDBEditDoc()
{
    CloseRecord();
    theApp.m_GDBEditMgr.RemoveNotify(OnDatabaseNotify, this);
}

bool CGDBEditDoc::SetRecord(CGDBEditRecord* pRecord)
{
    if(m_pRecord != pRecord)
    {
        CloseRecord();
        pRecord->SetDocument(this);
        m_pRecord = pRecord;
        pRecord->AddRef();
        UpdateAllViews(NULL, 2);
    }
    return true;
}

BOOL CGDBEditDoc::OnNewDocument(CGDBEditRecord* pRecord)
{
    if(!CDocument::OnNewDocument())
        return FALSE;
    return SetRecord(pRecord) ? TRUE : FALSE;
}

BOOL CGDBEditDoc::OnOpenDocument(LPCTSTR szPathName)
{
    if(!CDocument::OnOpenDocument(szPathName))
        return FALSE;
    CMainFrame* pFrame = static_cast<CMainFrame*>(AfxGetMainWnd());
    pFrame->OpenDatabase(szPathName);
    CString sTitle;
    sTitle.Format(L"%s - GDBEdit", theApp.m_GDBEditMgr.GetDatabaseName());
    theApp.m_GDBEditMgr.m_bModified = false;
    return TRUE;
}
