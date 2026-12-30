// MaterialPropertiesDlg.h : edits the parameters of one or more material files
// (File and class name reconstructed.)
#ifndef __MATERIALPROPERTIESDLG_H__
#define __MATERIALPROPERTIESDLG_H__

#include "d_filemgr.h"
#include "materialpropertyctrlwnd.h"

class CMaterialInfo;

class CMaterialPropertiesDlg : public CDialog
{
public:
	CMaterialPropertiesDlg(CWnd* pParent = NULL);
	~CMaterialPropertiesDlg();

	enum { IDD = IDD_MATERIAL_PROPERTIES };

	//the files that are edited
	CMoArray<DFileIdent*>	m_Materials;

protected:

	virtual BOOL OnInitDialog();
	virtual void DoDataExchange(CDataExchange* pDX)	{}
	virtual void OnOK();
	virtual void OnCancel();

	afx_msg void OnPaint();
	afx_msg void OnSelectShader();
	afx_msg void OnShaderDocumentation();
	DECLARE_MESSAGE_MAP()

private:

	//the area of a control in the coordinates of the dialog. The control is hidden
	CRect			GetPlaceholderArea(int nID);

	//creates the window with the properties
	void			CreatePropertyWnd();

	//collects the parameters of all the materials
	void			LoadProperties();
	void			SaveProperties();
	void			FreeProperties();
	void			SortProperties();
	void			UpdatePropertyWnd();

	//the shader of the materials
	const CMaterialInfo*	GetMaterialInfo();
	const char*		GetMaterialName();
	void			UpdateShaderInfo();

	//the shader that the user selected. NULL if the ones of the files are used
	const CMaterialInfo*		m_pMaterialInfo;

	CAutoToolTipCtrl			m_ToolTip;
	CMaterialPropertyCtrlWnd	m_PropertyWnd;

	//the picture of the shader
	HBITMAP						m_hPreview;
	CRect						m_rPreview;

	TMaterialPropertyList		m_Properties;
};

#endif // __MATERIALPROPERTIESDLG_H__
