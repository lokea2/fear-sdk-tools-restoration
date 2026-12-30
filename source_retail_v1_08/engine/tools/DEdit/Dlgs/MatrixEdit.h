// MatrixEdit.h : edits the values of a matrix
//
#ifndef __MATRIXEDIT_H__
#define __MATRIXEDIT_H__

class CMatrixEdit : public CDialog
{
public:
	CMatrixEdit();
	virtual ~CMatrixEdit();

	enum { IDD = IDD_MATRIX_EDIT };

	LTMatrix	m_Matrix;

protected:

	virtual BOOL OnInitDialog();
	virtual void OnOK();
	virtual void OnCancel();

private:

	//the control of an element
	uint32		GetEditID(uint32 nRow, uint32 nCol);

	DECLARE_MESSAGE_MAP()
};

#endif
