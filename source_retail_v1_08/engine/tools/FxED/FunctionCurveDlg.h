#ifndef __FUNCTIONCURVEDLG_H__
#define __FUNCTIONCURVEDLG_H__

#include <afxcmn.h>
#include "resource.h"
#include "EffectPropertyCtrls.h"
#include "WindowToolTip.h"

// Member and helper names are inferred unless confirmed by the executable.
class CFunctionCurveDlg : public CDialog
{
public:
	CFunctionCurveDlg(CEffectProperty* pEditProp, bool bReadOnly, CWnd* pParent = NULL);
	virtual ~CFunctionCurveDlg();
	virtual BOOL PreTranslateMessage(MSG* pMsg);

	CEffectProperty* GetEditProp() const { return m_pEditProp; }

	enum { IDD = IDD_FUNCTIONCURVE };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	afx_msg void OnRButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void OnPaint();
	afx_msg void OnDeleteKeys();
	afx_msg void OnSelectAll();
	afx_msg void OnDeselectAll();
	afx_msg void OnPaste();
	afx_msg void OnCopy();
	afx_msg void OnKeyTime();
	afx_msg void OnRangeStart();
	afx_msg void OnRangeEnd();
	afx_msg void OnValueMin();
	afx_msg void OnValueMax();
	afx_msg void OnBestFit();
	afx_msg void OnMenuBestFit();	// our name
	afx_msg void OnAxisChanged();
	DECLARE_MESSAGE_MAP()

private:
	static void OnValueChanged(void* pUserData);

	void RefreshRange();
	void RefreshKeyTime();
	void RefreshKeySelection();
	void RefreshPaste();
	bool FillAxisList();
	bool IsNumericCurve() const;
	bool IsLockedKey(unsigned int nKey) const;
	void SelectKeys(bool bSelect);

	CRect GetControlRect(UINT nID);
	float PointToTime(const CPoint& pt) const;
	float PointToValue(const CPoint& pt) const;
	CPoint KeyToPoint(SEffectPropertyKey* pKey);
	SEffectPropertyKey* FindKey(const CPoint& pt);
	float GetKeyValue(SEffectPropertyKey* pKey) const;
	void SetKeyValue(float fValue, SEffectPropertyKey* pKey);

	void DestroyCurveDC();
	void CreateCurveDC(const CRect& rc);
	void DrawFunctionCurve(CDC* pDC);
	void DrawFunctionCurveBackground();
	void DrawCurveLines();
	void DrawCurveKeys();

	bool m_bReadOnly;
	CRect m_rcCurve;
	unsigned int m_nAxis;
	CDC* m_pCurveDC;
	CBitmap* m_pBitmap;
	CBitmap* m_pOldBitmap;
	float m_fTimeMin;
	float m_fTimeMax;
	float m_fValueMin;
	float m_fValueMax;
	bool m_bDragging;
	bool m_bMoved;
	CPoint m_ptDrag;
	bool m_bUpdatingControls;
	CEffectProperty* m_pEditProp;
	CWindowToolTip m_ToolTip;
	CEffectPropertyCtrls m_Controls;
	HACCEL m_hAccel;
	HICON m_hCopy;
	HICON m_hPaste;
};

#endif
