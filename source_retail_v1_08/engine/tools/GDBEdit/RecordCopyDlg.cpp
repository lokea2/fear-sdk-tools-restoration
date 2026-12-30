#include "stdafx.h"
#include "RecordCopyDlg.h"
#include "resource.h"

IMPLEMENT_DYNAMIC(CRecordCopyDlg,CDialog)
BEGIN_MESSAGE_MAP(CRecordCopyDlg, CDialog)
END_MESSAGE_MAP()

CRecordCopyDlg::CRecordCopyDlg(CWnd* pParent) : CDialog(IDD_COPY_RECORD,pParent)
{
}
CRecordCopyDlg::~CRecordCopyDlg()
{
}
BOOL CRecordCopyDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    CheckRadioButton(1060,1061,1060);
    m_nCopyMethod=0;
    return TRUE;
}
void CRecordCopyDlg::OnOK()
{
    switch(GetCheckedRadioButton(1060,1061))
    {
    case 1060:
        m_nCopyMethod=0;
        break;
    case 1061:
        m_nCopyMethod=1;
        break;
    }
    CDialog::OnOK();
}
