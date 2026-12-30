// MatrixEdit.cpp : edits the values of a matrix
//
#include "bdefs.h"
#include "dedit.h"
#include "matrixedit.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define MATRIX_ROWS		4
#define MATRIX_COLS		4

static uint32 g_nEditIDs[MATRIX_ROWS][MATRIX_COLS] =
{
	{ IDC_EDIT_MATRIX_00, IDC_EDIT_MATRIX_01, IDC_EDIT_MATRIX_02, IDC_EDIT_MATRIX_03 },
	{ IDC_EDIT_MATRIX_10, IDC_EDIT_MATRIX_11, IDC_EDIT_MATRIX_12, IDC_EDIT_MATRIX_13 },
	{ IDC_EDIT_MATRIX_20, IDC_EDIT_MATRIX_21, IDC_EDIT_MATRIX_22, IDC_EDIT_MATRIX_23 },
	{ IDC_EDIT_MATRIX_30, IDC_EDIT_MATRIX_31, IDC_EDIT_MATRIX_32, IDC_EDIT_MATRIX_33 }
};

BEGIN_MESSAGE_MAP(CMatrixEdit, CDialog)
END_MESSAGE_MAP()

CMatrixEdit::CMatrixEdit() :
	CDialog(CMatrixEdit::IDD, NULL)
{
	m_Matrix.Identity();
}

CMatrixEdit::~CMatrixEdit()
{
}

BOOL CMatrixEdit::OnInitDialog()
{
	CString sValue;
	for(uint32 nRow = 0; nRow < MATRIX_ROWS; nRow++)
	{
		for(uint32 nCol = 0; nCol < MATRIX_COLS; nCol++)
		{
			sValue.Format("%.2f", m_Matrix.m[nRow][nCol]);
			GetDlgItem(GetEditID(nRow, nCol))->SetWindowText(sValue);
		}
	}
	return TRUE;
}

//the control of an element
uint32 CMatrixEdit::GetEditID(uint32 nRow, uint32 nCol)
{
#line 65
	LTASSERT(nRow < 4, "");
	LTASSERT(nCol < 4, "");
	return g_nEditIDs[nRow][nCol];
}

void CMatrixEdit::OnOK()
{
	CString sValue;
	for(uint32 nRow = 0; nRow < MATRIX_ROWS; nRow++)
	{
		for(uint32 nCol = 0; nCol < MATRIX_COLS; nCol++)
		{
			GetDlgItem(GetEditID(nRow, nCol))->GetWindowText(sValue);
			m_Matrix.m[nRow][nCol] = (float)atof(sValue);
		}
	}
	CDialog::OnOK();
}

void CMatrixEdit::OnCancel()
{
	CDialog::OnCancel();
}
