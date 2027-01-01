#include "stdafx.h"
#include "EffectProperty.h"
#include "FunctionCurveDlg.h"
#include "FloatDlg.h"
#include "SpellEd.h"
#include "ltassert.h"

// In EffectPropertyValidation.cpp
void ValidateRange(CEffectProperty* pProperty);

static bool IsKeyDown(int nKey)
{
	return (GetAsyncKeyState(nKey) & 0x8000) != 0;
}

BEGIN_MESSAGE_MAP(CFunctionCurveDlg, CDialog)
	ON_WM_RBUTTONUP()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_PAINT()
	ON_WM_MOUSEMOVE()
	ON_COMMAND(ID_CURVE_DELETE_KEYS, OnDeleteKeys)
	ON_COMMAND(ID_CURVE_SELECT_ALL, OnSelectAll)
	ON_COMMAND(ID_CURVE_DESELECT_ALL, OnDeselectAll)
	ON_BN_CLICKED(IDC_CURVE_PASTE, OnPaste)
	ON_BN_CLICKED(IDC_CURVE_COPY, OnCopy)
	ON_BN_CLICKED(IDC_CURVE_TIME, OnKeyTime)
	ON_BN_CLICKED(IDC_CURVE_START, OnRangeStart)
	ON_BN_CLICKED(IDC_CURVE_END, OnRangeEnd)
	ON_BN_CLICKED(IDC_CURVE_YMIN, OnValueMin)
	ON_BN_CLICKED(IDC_CURVE_YMAX, OnValueMax)
	ON_BN_CLICKED(IDC_CURVE_BESTFIT, OnBestFit)
	ON_COMMAND(ID_CURVE_BEST_FIT, OnMenuBestFit)
	ON_CBN_SELCHANGE(IDC_CURVE_AXIS, OnAxisChanged)
END_MESSAGE_MAP()

CFunctionCurveDlg::CFunctionCurveDlg(CEffectProperty* pEditProp, bool bReadOnly, CWnd* pParent)
	: CDialog(IDD, pParent),
	  m_bReadOnly(bReadOnly),
	  m_nAxis(0),
	  m_pCurveDC(NULL),
	  m_pBitmap(NULL),
	  m_pOldBitmap(NULL),
	  m_fTimeMin(0.0f),
	  m_fTimeMax(1.0f),
	  m_fValueMin(-0.2f),
	  m_fValueMax(1.2f),
	  m_bDragging(false),
	  m_bMoved(false),
	  m_bUpdatingControls(false),
	  m_hAccel(NULL)
{
#line 63 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\FunctionCurveDlg.cpp"
	LTASSERT(pEditProp, "Error: Invalid property passed into CFunctionCurveDlg");
#line 56 "FunctionCurveDlg.cpp"
	m_pEditProp = new CEffectProperty(*pEditProp);
	m_hCopy = ::LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDI_CURVE_COPY));
	m_hPaste = ::LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDI_CURVE_PASTE));
}

CFunctionCurveDlg::~CFunctionCurveDlg()
{
	DestroyCurveDC();
	delete m_pEditProp;
}

void CFunctionCurveDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}

BOOL CFunctionCurveDlg::PreTranslateMessage(MSG* pMsg)
{
	if (m_hAccel && pMsg->message >= WM_KEYFIRST && pMsg->message <= WM_KEYLAST)
	{
		HWND hWnd = GetSafeHwnd();
		TranslateAccelerator(hWnd, m_hAccel, pMsg);
	}
	return CDialog::PreTranslateMessage(pMsg);
}

void CFunctionCurveDlg::OnOK()
{
	ValidateProperty(m_pEditProp);
	CDialog::OnOK();
}

CRect CFunctionCurveDlg::GetControlRect(UINT nID)
{
	CRect rc;
	GetDlgItem(nID)->GetClientRect(&rc);
	GetDlgItem(nID)->ClientToScreen(&rc);
	ScreenToClient(&rc);
	return rc;
}

BOOL CFunctionCurveDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_ToolTip.Create(this);
	m_ToolTip.AddTool(GetDlgItem(IDC_CURVE_AXIS), "The current axis that is being visualized");
	m_ToolTip.AddTool(GetDlgItem(IDC_CURVE_TIME), "Shows the time location of the selected key");
	m_ToolTip.AddTool(GetDlgItem(IDC_CURVE_YMIN), "Shows and allows editing of the minimum Y value of the displayed range");
	m_ToolTip.AddTool(GetDlgItem(IDC_CURVE_YMAX), "Shows and allows editing of the maximum Y value of the displayed range");
	m_ToolTip.AddTool(GetDlgItem(IDC_CURVE_START), "Shows and allows editing of the minimum time value of the displayed range");
	m_ToolTip.AddTool(GetDlgItem(IDC_CURVE_END), "Shows and allows editing of the maximum time value of the displayed range");
	m_ToolTip.AddTool(GetDlgItem(IDC_CURVE_COPY), "Copies the current function curve so that it may be pasted into other function curves of the same type");
	m_ToolTip.AddTool(GetDlgItem(IDC_CURVE_PASTE), "Pastes a previously copied function curve of the same type");
	m_ToolTip.AddTool(GetDlgItem(IDC_CURVE_BESTFIT), "Adjusts the viewport position in order to find the best fit for the current function curve");
	m_ToolTip.AddTool(GetDlgItem(IDOK), "Accepts the current function curve");
	m_ToolTip.AddTool(GetDlgItem(IDCANCEL), "Cancels any changes to the function curve that have been made while this dialog has been open");

	m_rcCurve = GetControlRect(IDC_CURVE);
	CRect rcLabel = GetControlRect(IDC_CURVE_CURRENTCOLOR);
	CRect rcValue = GetControlRect(IDC_CURVE_COLOR);
	CreateCurveDC(m_rcCurve);
	m_hAccel = LoadAccelerators(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDR_FUNCTIONCURVE));
	CFont* pFont = GetFont();
	m_Controls.Create(m_pEditProp->GetDesc(), rcLabel, rcValue, this, 5000, pFont, NULL, OnValueChanged, this, &m_ToolTip);
	RefreshKeySelection();

	((CButton*)GetDlgItem(IDC_CURVE_COPY))->SetIcon(m_hPaste);
	((CButton*)GetDlgItem(IDC_CURVE_PASTE))->SetIcon(m_hCopy);
	RefreshPaste();
	RefreshRange();
	FillAxisList();
	OnBestFit();
	return TRUE;
}

bool CFunctionCurveDlg::FillAxisList()
{
	CWnd* pLabel = GetDlgItem(IDC_CURVE_AXIS_LABEL);
	CComboBox* pAxes = (CComboBox*)GetDlgItem(IDC_CURVE_AXIS);
	if (m_pEditProp && m_pEditProp->GetDesc())
	{
		switch (m_pEditProp->GetDesc()->m_eType)
		{
			case CEffectPropertyDesc::ePropType_Color:
				pAxes->AddString("R");
				pAxes->AddString("G");
				pAxes->AddString("B");
				pAxes->AddString("A");
				pAxes->SelectString(-1, "A");
				break;
			case CEffectPropertyDesc::ePropType_Vector:
				pAxes->AddString("X");
				pAxes->AddString("Y");
				pAxes->AddString("Z");
				pAxes->SelectString(-1, "X");
				break;
			default:
				pAxes->ShowWindow(SW_HIDE);
				pLabel->ShowWindow(SW_HIDE);
				break;
		}
		OnAxisChanged();
		return true;
	}

	pAxes->ShowWindow(SW_HIDE);
	pLabel->ShowWindow(SW_HIDE);
	return false;
}

void CFunctionCurveDlg::OnAxisChanged()
{
	int nAxis = ((CComboBox*)GetDlgItem(IDC_CURVE_AXIS))->GetCurSel();
	m_nAxis = LTMAX(0, nAxis);
	InvalidateRect(&m_rcCurve, FALSE);
}

void CFunctionCurveDlg::RefreshRange()
{
	bool bScalar = false;
	switch (m_pEditProp->GetDesc()->m_eType)
	{
		case CEffectPropertyDesc::ePropType_Int:
		case CEffectPropertyDesc::ePropType_Float:
			bScalar = true;
	}
	int nShow = bScalar ? SW_SHOW : SW_HIDE;
	GetDlgItem(IDC_CURVE_YMIN_LABEL)->ShowWindow(nShow);
	GetDlgItem(IDC_CURVE_YMIN)->ShowWindow(nShow);
	GetDlgItem(IDC_CURVE_YMAX_LABEL)->ShowWindow(nShow);
	GetDlgItem(IDC_CURVE_YMAX)->ShowWindow(nShow);

	CString sValue;
	sValue.Format("%.4f", m_fTimeMin);
	GetDlgItem(IDC_CURVE_START)->SetWindowText(sValue);
	sValue.Format("%.4f", m_fTimeMax);
	GetDlgItem(IDC_CURVE_END)->SetWindowText(sValue);
	sValue.Format("%.2f", m_fValueMin);
	GetDlgItem(IDC_CURVE_YMIN)->SetWindowText(sValue);
	sValue.Format("%.2f", m_fValueMax);
	GetDlgItem(IDC_CURVE_YMAX)->SetWindowText(sValue);
}

void CFunctionCurveDlg::RefreshKeyTime()
{
	unsigned int nSelected = 0;
	unsigned int nKey = 0;
	for (unsigned int i = 0; i < m_pEditProp->GetNumKeys(); ++i)
	{
		if (m_pEditProp->GetKey(i)->m_bSelected)
		{
			++nSelected;
			nKey = i;
		}
	}
	CString sTime("--");
	if (nSelected == 1)
		sTime.Format("%.4f", m_pEditProp->GetKey(nKey)->m_fTime);
	GetDlgItem(IDC_CURVE_TIME)->SetWindowText(sTime);
}

void CFunctionCurveDlg::RefreshKeySelection()
{
	unsigned int nSelected = 0;
	int nFirstSelected = -1;
	bool bEnable = true;
	for (unsigned int i = 0; i < m_pEditProp->GetNumKeys(); ++i)
	{
		if (m_pEditProp->GetKey(i)->m_bSelected)
		{
			++nSelected;
			if (m_bReadOnly)
				bEnable = false;
			if (nFirstSelected < 0)
				nFirstSelected = i;
		}
	}

	m_Controls.Show(nSelected > 0);
	m_Controls.Enable(bEnable);

	m_bUpdatingControls = true;
	m_Controls.SetValue(m_pEditProp, nFirstSelected);
	m_bUpdatingControls = false;
	GetDlgItem(IDC_CURVE_TIME)->EnableWindow(nSelected == 1 && !IsLockedKey(nFirstSelected));
	RefreshKeyTime();
	InvalidateRect(&m_rcCurve, FALSE);
}

void CFunctionCurveDlg::RefreshPaste()
{
	CSpellEdApp* pApp = (CSpellEdApp*)AfxGetApp();
	BOOL bEnable = FALSE;
	CEffectProperty* pSource = pApp->GetClipboard()->GetProperty();
	if (!m_bReadOnly && pSource && (pSource->GetDesc()->m_eType == m_pEditProp->GetDesc()->m_eType))
		bEnable = TRUE;
	GetDlgItem(IDC_CURVE_PASTE)->EnableWindow(bEnable);
}

bool CFunctionCurveDlg::IsNumericCurve() const
{
	switch (m_pEditProp->GetDesc()->m_eType)
	{
		case CEffectPropertyDesc::ePropType_Int:
		case CEffectPropertyDesc::ePropType_Float:
		case CEffectPropertyDesc::ePropType_Color:
		case CEffectPropertyDesc::ePropType_Vector:
			return true;
		case CEffectPropertyDesc::ePropType_String:
		case CEffectPropertyDesc::ePropType_Filename:
		case CEffectPropertyDesc::ePropType_Enum:
		case CEffectPropertyDesc::ePropType_Animation:
		case CEffectPropertyDesc::ePropType_ClientFXRef:
			return false;
	}
	return false;
}

bool CFunctionCurveDlg::IsLockedKey(unsigned int nKey) const
{
	if (m_bReadOnly)
		return true;
	if (nKey == 0)
		return true;
	if (m_pEditProp->GetDesc()->m_bInterpolated && nKey == m_pEditProp->GetNumKeys() - 1)
		return true;
	return false;
}

void CFunctionCurveDlg::SelectKeys(bool bSelect)
{
	for (unsigned int i = 0; i < m_pEditProp->GetNumKeys(); ++i)
		m_pEditProp->GetKey(i)->m_bSelected = bSelect;
}

void CFunctionCurveDlg::OnSelectAll()
{
	SelectKeys(true);
	RefreshKeySelection();
}

void CFunctionCurveDlg::OnDeselectAll()
{
	SelectKeys(false);
	RefreshKeySelection();
}

void CFunctionCurveDlg::OnDeleteKeys()
{
	unsigned int i = 0;
	while (i < m_pEditProp->GetNumKeys())
	{
		if (!IsLockedKey(i) && m_pEditProp->GetKey(i)->m_bSelected)
			m_pEditProp->RemoveKey(i);
		else
			++i;
	}
	SelectKeys(false);
	RefreshKeySelection();
}

void CFunctionCurveDlg::OnCopy()
{
	CSpellEdApp* pApp = (CSpellEdApp*)AfxGetApp();
	if (pApp)
	{
		pApp->GetClipboard()->SetProperty(m_pEditProp);
		RefreshPaste();
	}
}

void CFunctionCurveDlg::OnPaste()
{
	const CEffectProperty* pSource = ((CSpellEdApp*)AfxGetApp())->GetClipboard()->GetProperty();
	if (!m_bReadOnly && pSource && pSource->GetDesc()->m_eType == m_pEditProp->GetDesc()->m_eType)
	{
		m_pEditProp->RemoveAllKeys();
		for (unsigned int i = 0; i < pSource->GetNumKeys(); ++i)
			m_pEditProp->AddKey(*pSource->GetKey(i));
	}
	RefreshKeySelection();
}

void CFunctionCurveDlg::OnKeyTime()
{
	float fTime = 0.0f;
	unsigned int nSelected = 0;
	for (unsigned int i = 0; i < m_pEditProp->GetNumKeys(); ++i)
	{
		if (m_pEditProp->GetKey(i)->m_bSelected)
		{
			fTime = m_pEditProp->GetKey(i)->m_fTime;
			nSelected = i;
			break;
		}
	}

	if (!IsLockedKey(nSelected))
	{
		CFloatDlg dlg(fTime, "Enter the new time");
		if (dlg.DoModal() == IDOK)
		{
			fTime = LTCLAMP(dlg.m_float, 0.0f, 1.0f);
			m_pEditProp->GetKey(nSelected)->m_fTime = fTime;
			InvalidateRect(&m_rcCurve, FALSE);
			RefreshKeyTime();
		}
	}
}

void CFunctionCurveDlg::OnRangeStart()
{
	CFloatDlg dlg(m_fTimeMin, "Enter the new starting time (0 to 1)");
	if (dlg.DoModal() == IDOK)
	{
		m_fTimeMin = LTCLAMP(dlg.m_float, 0.0f, 1.0f);
		if (m_fTimeMin > m_fTimeMax)
			std::swap(m_fTimeMax, m_fTimeMin);
	}
	RefreshRange();
	InvalidateRect(&m_rcCurve, FALSE);
}

void CFunctionCurveDlg::OnRangeEnd()
{
	CFloatDlg dlg(m_fTimeMax, "Enter the new ending time (0 to 1)");
	if (dlg.DoModal() == IDOK)
	{
		m_fTimeMax = LTCLAMP(dlg.m_float, 0.0f, 1.0f);
		if (m_fTimeMax < m_fTimeMin)
			std::swap(m_fTimeMax, m_fTimeMin);
	}
	RefreshRange();
	InvalidateRect(&m_rcCurve, FALSE);
}

void CFunctionCurveDlg::OnValueMin()
{
	CFloatDlg dlg(m_fValueMin, "Enter the minimum Y value");
	if (dlg.DoModal() == IDOK)
	{
		m_fValueMin = dlg.m_float;
		if (m_fValueMax < dlg.m_float)
			std::swap(m_fValueMax, m_fValueMin);
	}
	RefreshRange();
	InvalidateRect(&m_rcCurve, FALSE);
}

void CFunctionCurveDlg::OnValueMax()
{
	CFloatDlg dlg(m_fValueMax, "Enter the maximum Y value");
	if (dlg.DoModal() == IDOK)
	{
		m_fValueMax = dlg.m_float;
		if (dlg.m_float < m_fValueMin)
			std::swap(m_fValueMax, m_fValueMin);
	}
	RefreshRange();
	InvalidateRect(&m_rcCurve, FALSE);
}

void CFunctionCurveDlg::OnBestFit()
{
	m_fTimeMin = 0.0f;
	m_fTimeMax = 1.0f;
	switch (m_pEditProp->GetDesc()->m_eType)
	{
		case CEffectPropertyDesc::ePropType_Int:
		case CEffectPropertyDesc::ePropType_Float:
		case CEffectPropertyDesc::ePropType_Vector:
			if (!m_pEditProp->GetNumKeys())
			{
				m_fValueMin = 0.0f;
				m_fValueMax = 1.0f;
			}
			else
			{
				float fMin = GetKeyValue(m_pEditProp->GetKey(0));
				float fMax = fMin;
				for (unsigned int i = 1; i < m_pEditProp->GetNumKeys(); ++i)
				{
					float fValue = GetKeyValue(m_pEditProp->GetKey(i));
					fMin = LTMIN(fMin, fValue);
					fMax = LTMAX(fMax, fValue);
				}
				float fPadding = 10.0f;
				if (fabs(fMin - fMax) > 0.01f)
					fPadding = (fMax - fMin) * 0.05f;
				m_fValueMin = fMin - fPadding;
				m_fValueMax = fMax + fPadding;
			}
			break;
		case CEffectPropertyDesc::ePropType_Color:
			m_fValueMin = -0.1f;
			m_fValueMax = 1.1f;
			break;
		case CEffectPropertyDesc::ePropType_String:
		case CEffectPropertyDesc::ePropType_Filename:
		case CEffectPropertyDesc::ePropType_Enum:
		case CEffectPropertyDesc::ePropType_Animation:
		case CEffectPropertyDesc::ePropType_ClientFXRef:
			m_fValueMin = -0.5f;
			m_fValueMax = 0.5f;
			break;
	}
	RefreshRange();
	InvalidateRect(&m_rcCurve, FALSE);
}

void CFunctionCurveDlg::OnMenuBestFit()
{
	OnBestFit();
}

float CFunctionCurveDlg::PointToTime(const CPoint& pt) const
{
	float fTime = (m_fTimeMax - m_fTimeMin) * (float)(pt.x - m_rcCurve.left) / (float)m_rcCurve.Width() + m_fTimeMin;
	return LTCLAMP(fTime, 0.0f, 1.0f);
}

float CFunctionCurveDlg::PointToValue(const CPoint& pt) const
{
	return (float)(m_rcCurve.bottom - pt.y) * (m_fValueMax - m_fValueMin) / (float)m_rcCurve.Height() + m_fValueMin;
}

float CFunctionCurveDlg::GetKeyValue(SEffectPropertyKey* pKey) const
{
	switch (m_pEditProp->GetDesc()->m_eType)
	{
		case CEffectPropertyDesc::ePropType_Float:
			return pKey->m_uData.m_fFloatVal;
		case CEffectPropertyDesc::ePropType_Color:
			switch (m_nAxis)
			{
				case 0: return GETR(pKey->m_uData.m_nColorVal) / 255.0f;
				case 1: return GETG(pKey->m_uData.m_nColorVal) / 255.0f;
				case 2: return GETB(pKey->m_uData.m_nColorVal) / 255.0f;
				default: return GETA(pKey->m_uData.m_nColorVal) / 255.0f;
			}
		case CEffectPropertyDesc::ePropType_Int:
			return (float)pKey->m_uData.m_nIntVal;
		case CEffectPropertyDesc::ePropType_Vector:
			return pKey->m_uData.m_fVectorVal[m_nAxis];
		case CEffectPropertyDesc::ePropType_String:
		case CEffectPropertyDesc::ePropType_Filename:
		case CEffectPropertyDesc::ePropType_Enum:
		case CEffectPropertyDesc::ePropType_Animation:
		case CEffectPropertyDesc::ePropType_ClientFXRef:
			return 0.0f;
	}
	return 0.0f;
}

void CFunctionCurveDlg::SetKeyValue(float fValue, SEffectPropertyKey* pKey)
{
	switch (m_pEditProp->GetDesc()->m_eType)
	{
		case CEffectPropertyDesc::ePropType_Float:
			pKey->m_uData.m_fFloatVal = fValue;
			break;
		case CEffectPropertyDesc::ePropType_Color:
		{
			uint32 nColor = pKey->m_uData.m_nColorVal;
			uint32 nValue = (uint32)(LTCLAMP(fValue, 0.0f, 1.0f) * 255.0f);
			switch (m_nAxis)
			{
				case 0: pKey->m_uData.m_nColorVal = SETRGBA(nValue, GETG(nColor), GETB(nColor), GETA(nColor)); break;
				case 1: pKey->m_uData.m_nColorVal = SETRGBA(GETR(nColor), nValue, GETB(nColor), GETA(nColor)); break;
				case 2: pKey->m_uData.m_nColorVal = SETRGBA(GETR(nColor), GETG(nColor), nValue, GETA(nColor)); break;
				default: pKey->m_uData.m_nColorVal = SETRGBA(GETR(nColor), GETG(nColor), GETB(nColor), nValue); break;
			}
			break;
		}
		case CEffectPropertyDesc::ePropType_Int:
			pKey->m_uData.m_nIntVal = (int)((fValue < 0.0f) ? (fValue - 0.5f) : (fValue + 0.5f));
			break;
		case CEffectPropertyDesc::ePropType_Vector:
			pKey->m_uData.m_fVectorVal[m_nAxis] = fValue;
			break;
	}
	ValidateRange(m_pEditProp);
}

CPoint CFunctionCurveDlg::KeyToPoint(SEffectPropertyKey* pKey)
{
	if (!pKey)
		return CPoint(0, 0);

	float fValue = GetKeyValue(pKey);
	int y = m_rcCurve.bottom - (int)((fValue - m_fValueMin) * m_rcCurve.Height() / (m_fValueMax - m_fValueMin));
	int x = m_rcCurve.left + (int)(m_rcCurve.Width() * (pKey->m_fTime - m_fTimeMin) / (m_fTimeMax - m_fTimeMin));
	return CPoint(x, y);
}

SEffectPropertyKey* CFunctionCurveDlg::FindKey(const CPoint& pt)
{
	for (unsigned int i = 0; i < m_pEditProp->GetNumKeys(); ++i)
	{
		CPoint ptKey = KeyToPoint(m_pEditProp->GetKey(i));
		float fX = (float)(ptKey.x - pt.x);
		float fY = (float)(ptKey.y - pt.y);
		if (sqrt(fX * fX + fY * fY) <= 10.0f)
			return m_pEditProp->GetKey(i);
	}
	return NULL;
}

void CFunctionCurveDlg::OnLButtonDown(UINT nFlags, CPoint point)
{
	if (m_rcCurve.PtInRect(point))
	{
		SEffectPropertyKey* pKey = FindKey(point);
		if (pKey)
		{
			if (!IsKeyDown(VK_CONTROL))
				SelectKeys(false);
			pKey->m_bSelected = true;
			RefreshKeySelection();
			m_bDragging = true;
			m_ptDrag = point;
			m_bMoved = false;
			::SetCapture(GetSafeHwnd());
		}
		else
		{
			SelectKeys(false);
			RefreshKeySelection();
		}
	}
	CDialog::OnLButtonDown(nFlags, point);
}

void CFunctionCurveDlg::OnLButtonUp(UINT nFlags, CPoint point)
{
	if (m_bDragging)
	{
		ReleaseCapture();
		m_bDragging = false;
		m_bMoved = false;
	}
	CDialog::OnLButtonUp(nFlags, point);
}

void CFunctionCurveDlg::OnRButtonUp(UINT nFlags, CPoint point)
{
	if (m_rcCurve.PtInRect(point) && !m_bReadOnly)
	{
		SelectKeys(false);
		SEffectPropertyKey Key;
		Key.m_bSelected = true;
		Key.m_fTime = PointToTime(point);
		Key.m_uData = m_pEditProp->GetDesc()->m_uDefault;
		SetKeyValue(PointToValue(point), &Key);
		m_pEditProp->AddKey(Key);
		RefreshKeySelection();
	}
	CDialog::OnRButtonUp(nFlags, point);
}

void CFunctionCurveDlg::OnMouseMove(UINT nFlags, CPoint point)
{
	if (m_bDragging)
	{
		if (!m_bMoved)
		{
			float fX = (float)(point.x - m_ptDrag.x);
			float fY = (float)(point.y - m_ptDrag.y);
			if (sqrt(fX * fX + fY * fY) >= 5.0f)
				m_bMoved = true;
		}

		if (m_bMoved)
		{
			float fTimeDelta = PointToTime(point) - PointToTime(m_ptDrag);
			float fValueDelta = PointToValue(point) - PointToValue(m_ptDrag);
			if (IsKeyDown(VK_SHIFT))
				fTimeDelta = 0.0f;

			bool bRefreshedValue = false;
			bool bRefreshedTime = false;
			for (unsigned int i = 0; i < m_pEditProp->GetNumKeys(); ++i)
			{
				SEffectPropertyKey* pKey = m_pEditProp->GetKey(i);
				if (!pKey->m_bSelected || m_bReadOnly)
					continue;

				if (!IsLockedKey(i))
					pKey->m_fTime = LTCLAMP(pKey->m_fTime + fTimeDelta, 0.0f, 1.0f);

				if (fabs(fTimeDelta) > 0.00001f && !bRefreshedTime)
				{
					RefreshKeyTime();
					bRefreshedTime = true;
				}

				if (fabs(fValueDelta) > 0.00001f && IsNumericCurve())
				{
					SetKeyValue(GetKeyValue(pKey) + fValueDelta, pKey);
					if (!bRefreshedValue)
					{
						m_bUpdatingControls = true;
						m_Controls.SetValue(m_pEditProp, i);
						bRefreshedValue = true;
						m_bUpdatingControls = false;
					}
				}
			}

			m_pEditProp->SortKeys();
			m_ptDrag = point;
			InvalidateRect(&m_rcCurve, FALSE);
		}
	}
	CDialog::OnMouseMove(nFlags, point);
}

void CFunctionCurveDlg::DestroyCurveDC()
{
	if (m_pCurveDC)
		m_pCurveDC->SelectObject(m_pOldBitmap);
	delete m_pCurveDC;
	m_pCurveDC = NULL;
	delete m_pBitmap;
	m_pBitmap = NULL;
}

void CFunctionCurveDlg::CreateCurveDC(const CRect& rc)
{
	DestroyCurveDC();
	CDC* pDC = GetDC();
	m_pCurveDC = new CDC;
	if (!m_pCurveDC)
	{
		DestroyCurveDC();
		return;
	}
	m_pCurveDC->CreateCompatibleDC(NULL);
	m_pBitmap = new CBitmap;
	if (!m_pBitmap)
	{
		DestroyCurveDC();
		return;
	}
	m_pBitmap->CreateCompatibleBitmap(pDC, rc.Width(), rc.Height());
	m_pOldBitmap = m_pCurveDC->SelectObject(m_pBitmap);
	ReleaseDC(pDC);
}

void CFunctionCurveDlg::DrawFunctionCurveBackground()
{
#line 459 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\FunctionCurveDlg.cpp"
	LTASSERT(m_pCurveDC, "Error: Invalid call to DrawFunctionCurveBackground");
#line 701 "FunctionCurveDlg.cpp"

	if (m_pEditProp && m_pEditProp->GetDesc() && m_pEditProp->GetNumKeys() &&
		m_pEditProp->GetDesc()->m_eType == CEffectPropertyDesc::ePropType_Color)
	{
		bool bInterpolate = m_pEditProp->GetDesc()->m_bInterpolated;
		for (int x = 0; x < m_rcCurve.Width(); ++x)
		{
			COLORREF clr = RGB(255, 255, 255);
			float fTime = (m_fTimeMax - m_fTimeMin) * (float)x / (float)m_rcCurve.Width() + m_fTimeMin;
			if (fTime <= m_pEditProp->GetKey(0)->m_fTime)
			{
				const uint32& nColor = m_pEditProp->GetKey(0)->m_uData.m_nColorVal;
				clr = RGB(GETR(nColor), GETG(nColor), GETB(nColor));
			}
			else if (fTime >= m_pEditProp->GetKey(m_pEditProp->GetNumKeys() - 1)->m_fTime)
			{
				const uint32& nColor = m_pEditProp->GetKey(m_pEditProp->GetNumKeys() - 1)->m_uData.m_nColorVal;
				clr = RGB(GETR(nColor), GETG(nColor), GETB(nColor));
			}
			else
			{
				for (uint32 i = 1; i < m_pEditProp->GetNumKeys(); i++)
				{
					if (m_pEditProp->GetKey(i)->m_fTime >= fTime)
					{
						uint32 nStart = m_pEditProp->GetKey(i - 1)->m_uData.m_nColorVal;
						if (bInterpolate)
						{
							uint32 nEnd = m_pEditProp->GetKey(i)->m_uData.m_nColorVal;
							float fBlend = (fTime - m_pEditProp->GetKey(i - 1)->m_fTime) / (m_pEditProp->GetKey(i)->m_fTime - m_pEditProp->GetKey(i - 1)->m_fTime);
							uint32 nRed = (uint32)(GETR(nStart) * (1.0f - fBlend) + GETR(nEnd) * fBlend);
							uint32 nGreen = (uint32)(GETG(nStart) * (1.0f - fBlend) + GETG(nEnd) * fBlend);
							uint32 nBlue = (uint32)(GETB(nStart) * (1.0f - fBlend) + GETB(nEnd) * fBlend);
							clr = RGB(nRed, nGreen, nBlue);
						}
						else
						{
							clr = RGB(GETR(nStart), GETG(nStart), GETB(nStart));
						}
						break;
					}
				}
			}
			CRect rc(x, 0, x + 1, m_rcCurve.bottom);
			CBrush br(clr);
			m_pCurveDC->FillRect(&rc, &br);
		}
	}
	else
	{
		CBrush br(RGB(255, 255, 255));
		CRect rc(0, 0, m_rcCurve.Width(), m_rcCurve.Height());
		m_pCurveDC->FillRect(&rc, &br);
	}
}

void CFunctionCurveDlg::DrawCurveLines()
{
	if (!m_pEditProp->GetNumKeys())
		return;

	bool bInterpolate = m_pEditProp->GetDesc()->m_bInterpolated;
	int yZero = m_rcCurve.Height() + (int)(m_rcCurve.Height() * m_fValueMin / (m_fValueMax - m_fValueMin));

	for (int x = 1; x < m_rcCurve.Width(); x += 4)
	{
		float fTime = (m_fTimeMax - m_fTimeMin) * (float)x / (float)m_rcCurve.Width() + m_fTimeMin;
		float y = 0.0f;

		if (fTime < m_pEditProp->GetKey(m_pEditProp->GetNumKeys() - 1)->m_fTime)
		{
			for (uint32 i = 1; i < m_pEditProp->GetNumKeys(); i++)
			{
				if (m_pEditProp->GetKey(i)->m_fTime >= fTime)
				{
					float yPrev = (float)KeyToPoint(m_pEditProp->GetKey(i - 1)).y;
					float yNext = (float)KeyToPoint(m_pEditProp->GetKey(i)).y;

					float fBlend = 0.0f;
					if (bInterpolate)
						fBlend = (fTime - m_pEditProp->GetKey(i - 1)->m_fTime) / (m_pEditProp->GetKey(i)->m_fTime - m_pEditProp->GetKey(i - 1)->m_fTime);

					y = (1.0f - fBlend) * yPrev + fBlend * yNext;
					break;
				}
			}
		}
		else
		{
			y = (float)KeyToPoint(m_pEditProp->GetKey(m_pEditProp->GetNumKeys() - 1)).y;
		}

		m_pCurveDC->MoveTo(CPoint(x, (int)y - m_rcCurve.top));
		m_pCurveDC->LineTo(CPoint(x, yZero));
	}

	CPen pnZero(PS_SOLID, 2, RGB(64, 127, 0));
	HGDIOBJ hOldPen = m_pCurveDC->SelectObject((HPEN)pnZero);
	m_pCurveDC->MoveTo(CPoint(0, yZero));
	m_pCurveDC->LineTo(CPoint(m_rcCurve.Width(), yZero));
	m_pCurveDC->SelectObject(hOldPen);

	if (m_pEditProp->GetNumKeys() < 2)
		return;

	CPen pnCurve(PS_SOLID, 2, RGB(0, 0, 0));
	HGDIOBJ hOldCurvePen = m_pCurveDC->SelectObject((HPEN)pnCurve);
	for (unsigned int i = 0; i < m_pEditProp->GetNumKeys() - 1; ++i)
	{
		CPoint a = KeyToPoint(m_pEditProp->GetKey(i)) - m_rcCurve.TopLeft();
		CPoint b = KeyToPoint(m_pEditProp->GetKey(i + 1)) - m_rcCurve.TopLeft();
		m_pCurveDC->MoveTo(a);
		if (bInterpolate)
			m_pCurveDC->LineTo(b);
		else
		{
			m_pCurveDC->LineTo(CPoint(b.x, a.y));
			m_pCurveDC->LineTo(b);
		}
	}
	CPoint pt = KeyToPoint(m_pEditProp->GetKey(m_pEditProp->GetNumKeys() - 1)) - m_rcCurve.TopLeft();
	m_pCurveDC->MoveTo(pt);
	m_pCurveDC->LineTo(CPoint(m_rcCurve.Width(), pt.y));
	m_pCurveDC->SelectObject(hOldCurvePen);
}

void CFunctionCurveDlg::DrawCurveKeys()
{
	CBrush brSelected(RGB(255, 0, 0));
	CBrush brUnselected(RGB(0, 255, 255));
	for (unsigned int i = 0; i < m_pEditProp->GetNumKeys(); ++i)
	{
		CBrush* pOldBrush = m_pCurveDC->SelectObject(m_pEditProp->GetKey(i)->m_bSelected ? &brSelected : &brUnselected);
		CPoint pt = KeyToPoint(m_pEditProp->GetKey(i)) - m_rcCurve.TopLeft();
		m_pCurveDC->Ellipse(pt.x - 10, pt.y - 10, pt.x + 10, pt.y + 10);
		m_pCurveDC->SelectObject(pOldBrush);
	}
}

void CFunctionCurveDlg::DrawFunctionCurve(CDC* pDC)
{
	if (pDC && m_pCurveDC)
	{
		DrawFunctionCurveBackground();
		DrawCurveLines();
		DrawCurveKeys();

		CBrush br(RGB(0, 0, 0));
		CRect rc(0, 0, m_rcCurve.Width(), m_rcCurve.Height());
		m_pCurveDC->FrameRect(&rc, &br);
		pDC->BitBlt(m_rcCurve.left, m_rcCurve.top, m_rcCurve.Width(), m_rcCurve.Height(), m_pCurveDC, 0, 0, SRCCOPY);
	}
}

void CFunctionCurveDlg::OnPaint()
{
	CPaintDC dc(this);
	DrawFunctionCurve(&dc);
}

void CFunctionCurveDlg::OnValueChanged(void* pUserData)
{
	CFunctionCurveDlg* pDlg = (CFunctionCurveDlg*)pUserData;
	if (!pDlg || pDlg->m_bUpdatingControls)
		return;

	for (uint32 i = 0; i < pDlg->m_pEditProp->GetNumKeys(); ++i)
	{
		if (pDlg->m_pEditProp->GetKey(i)->m_bSelected && !pDlg->m_bReadOnly)
		{
			pDlg->m_Controls.GetValue(pDlg->m_pEditProp, i);
			pDlg->InvalidateRect(&pDlg->m_rcCurve, FALSE);
		}
	}
}
