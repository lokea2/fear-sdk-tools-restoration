//------------------------------------------------------------------
//
//   FILE	  : EffectPropertyCtrls.cpp
//
//   PURPOSE  : The controls that show and edit one property of an effect
//
//------------------------------------------------------------------

// Includes....

#include "stdafx.h"
#include "EffectPropertyCtrls.h"
#include "ClearButton.h"
#include "ColorButton.h"
#include "FloatSpinCtrl.h"
#include "FunctionButton.h"
#include "IntSpinCtrl.h"
#include "NotifyCtrls.h"
#include "RezButton.h"
#include "SpellEd.h"
#include "VectorButton.h"
#include "ltassert.h"

//determines how large a text is in the given font
static CSize GetTextSize(CWnd* pWindow, const char* pszText, CFont* pFont)
{
#line 35 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\FxED\\EffectPropertyCtrls.cpp"
	LTASSERT(pWindow && pszText && pFont, "Error: Invalid parameters");
#line 30 "EffectPropertyCtrls.cpp"

	CDC* pDC = pWindow->GetDC();
	CFont* pOldFont = pDC->SelectObject(pFont);

	CSize Size = pDC->GetTextExtent(pszText);

	pDC->SelectObject(pOldFont);
	pWindow->ReleaseDC(pDC);

	return Size;
}

//creates a text that is centered vertically in the given rectangle
static CStatic* CreateLabel(CWnd* pParent, const char* pszText, CRect rcLabel, CFont* pFont, bool bAlignRight)
{
	CStatic* pLabel = new CStatic;
	if (!pLabel) return NULL;

	CSize Size = GetTextSize(pParent, pszText, pFont);

	int nBorder = (rcLabel.Height() - Size.cy) / 2;
	CRect rcText(rcLabel.left, rcLabel.top + nBorder, rcLabel.right, rcLabel.bottom - nBorder);

	DWORD dwStyle = WS_VISIBLE;
	if (bAlignRight) dwStyle |= SS_RIGHT;

	pLabel->Create(pszText, dwStyle, rcText, pParent);
	pLabel->SetFont(pFont);

	return pLabel;
}

//shows the description of the property when the cursor is over the control
static void AddToolTip(const CEffectPropertyDesc* pDesc, CWnd* pCtrl, CWindowToolTip* pToolTip)
{
	if (pDesc && pCtrl && pToolTip)
		pToolTip->AddTool(pCtrl, pDesc->m_pszDescription);
}

//gets the text of a control that may be missing
static CString GetCtrlText(CWnd* pCtrl)
{
	if (!pCtrl) return "";

	CString sText;
	pCtrl->GetWindowText(sText);
	return sText;
}

//sets the text of a control that may be missing
static void SetCtrlText(CWnd* pCtrl, const char* pszFormat, ...)
{
	if (!pCtrl) return;

	va_list Args;
	va_start(Args, pszFormat);

	CString sText;
	sText.FormatV(pszFormat, Args);
	pCtrl->SetWindowText(sText);

	va_end(Args);
}

//enables or disables a control that may be missing
static void EnableCtrl(CWnd* pCtrl, bool bEnable)
{
	if (pCtrl) pCtrl->EnableWindow(bEnable);
}

CEffectPropertyCtrls::CEffectPropertyCtrls()
{
	m_eType = CEffectPropertyDesc::ePropType_Invalid;

	for (uint32 nCurrCtrl = 0; nCurrCtrl < MAX_CTRLS; nCurrCtrl++)
	{
		m_pCtrls[nCurrCtrl] = NULL;
	}
}

CEffectPropertyCtrls::~CEffectPropertyCtrls()
{
	Term();
}

void CEffectPropertyCtrls::Term()
{
	for (uint32 nCurrCtrl = 0; nCurrCtrl < MAX_CTRLS; nCurrCtrl++)
	{
		delete m_pCtrls[nCurrCtrl];
		m_pCtrls[nCurrCtrl] = NULL;
	}

	m_eType = CEffectPropertyDesc::ePropType_Invalid;
}

bool CEffectPropertyCtrls::CreateFunctionCurve(CEffectPropertySet* pProps, uint32 nProp, const CRect& rcName, const CRect& rcValue,
											   CWnd* pParent, uint32 nBaseID, CFont* pFont, uint32* pnNumCtrls, CWindowToolTip* pToolTip)
{
	Term();

	if (pnNumCtrls) *pnNumCtrls = 0;

	if (!pProps || !pParent || !pFont) return false;

	CEffectProperty* pProp = pProps->GetProperty(nProp);
	if (!pProp) return false;

	uint32 nNumCtrls = 0;

	CString sName(pProp->GetDesc()->m_pszName);
	sName += " :";
	m_pCtrls[nNumCtrls++] = CreateLabel(pParent, sName, rcName, pFont, true);

	CFunctionButton* pButton = new CFunctionButton(pProps, nProp);

	CRect rcButton(rcValue);
	rcButton.top -= 2;
	rcButton.bottom += 2;

	pButton->Create("Function", WS_CHILD | WS_VISIBLE | WS_TABSTOP, rcButton, pParent, nBaseID + nNumCtrls);
	pButton->SetFont(pFont);
	AddToolTip(pProp->GetDesc(), pButton, pToolTip);
	m_pCtrls[nNumCtrls++] = pButton;

	if (pnNumCtrls) *pnNumCtrls = nNumCtrls;

	m_eType = pProp->GetDesc()->m_eType;

	return true;
}

bool CEffectPropertyCtrls::Create(const CEffectPropertyDesc* pDesc, const CRect& rcName, const CRect& rcValue, CWnd* pParent, uint32 nBaseID,
								  CFont* pFont, uint32* pnNumCtrls, TChangeCallbackFn pfnChanged, void* pUserData, CWindowToolTip* pToolTip)
{
	uint32 nNumCtrls = 0;

	Term();

	if (pnNumCtrls) *pnNumCtrls = 0;

	if (!pDesc || !pFont || !pParent) return false;

	if (pDesc->m_eType != CEffectPropertyDesc::ePropType_UI)
	{
		CString sName(pDesc->m_pszName);
		sName += " :";
		m_pCtrls[nNumCtrls++] = CreateLabel(pParent, sName, rcName, pFont, true);
	}

	CRect rcCtrl(rcValue);

	switch (pDesc->m_eType)
	{
		case CEffectPropertyDesc::ePropType_Int :
		{
			rcCtrl.right = rcCtrl.left + rcCtrl.Width() / 3;

			CNotifyEdit* pEdit = new CNotifyEdit;
			pEdit->Create(WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP, rcCtrl, pParent, nBaseID + nNumCtrls);
			pEdit->SetFont(pFont);
			pEdit->m_Callback.m_pfnChanged = pfnChanged;
			pEdit->m_Callback.m_pUserData = pUserData;
			AddToolTip(pDesc, pEdit, pToolTip);
			m_pCtrls[nNumCtrls++] = pEdit;

			CIntSpinCtrl* pSpin = new CIntSpinCtrl(pEdit);
			pSpin->Create(WS_VISIBLE, CRect(rcCtrl.right, rcCtrl.top, rcCtrl.right + 40, rcCtrl.bottom), pParent, 0);
			AddToolTip(pDesc, pSpin, pToolTip);
			m_pCtrls[nNumCtrls++] = pSpin;
		}
		break;

		case CEffectPropertyDesc::ePropType_Float :
		{
			rcCtrl.right = rcCtrl.left + rcCtrl.Width() / 3;

			CNotifyEdit* pEdit = new CNotifyEdit;
			pEdit->Create(WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP, rcCtrl, pParent, nBaseID + nNumCtrls);
			pEdit->SetFont(pFont);
			pEdit->m_Callback.m_pfnChanged = pfnChanged;
			pEdit->m_Callback.m_pUserData = pUserData;
			AddToolTip(pDesc, pEdit, pToolTip);
			m_pCtrls[nNumCtrls++] = pEdit;

			CFloatSpinCtrl* pSpin = new CFloatSpinCtrl(pEdit);
			pSpin->Create(WS_VISIBLE, CRect(rcCtrl.right, rcCtrl.top, rcCtrl.right + 40, rcCtrl.bottom), pParent, 0);
			AddToolTip(pDesc, pSpin, pToolTip);
			m_pCtrls[nNumCtrls++] = pSpin;
		}
		break;

		case CEffectPropertyDesc::ePropType_String :
		case CEffectPropertyDesc::ePropType_Animation :
		case CEffectPropertyDesc::ePropType_ClientFXRef :
		{
			CNotifyEdit* pEdit = new CNotifyEdit;
			pEdit->Create(WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP, rcCtrl, pParent, nBaseID + nNumCtrls);
			pEdit->SetFont(pFont);
			pEdit->m_Callback.m_pfnChanged = pfnChanged;
			pEdit->m_Callback.m_pUserData = pUserData;
			AddToolTip(pDesc, pEdit, pToolTip);
			m_pCtrls[nNumCtrls++] = pEdit;
		}
		break;

		case CEffectPropertyDesc::ePropType_Enum :
		{
			CString sEnum(pDesc->m_pszInfoString);
			sEnum.TrimLeft();

			// Find the widest entry

			CString sList(sEnum);
			uint32 nWidth = 0;

			while (!sList.IsEmpty())
			{
				int nComma = sList.Find(',');

				CString sItem = (nComma == -1) ? sList : sList.Left(nComma);
				sList = (nComma == -1) ? "" : (LPCTSTR)sList.Mid(nComma + 1);

				sItem.TrimLeft();
				sItem.TrimRight();

				CSize szItem = GetTextSize(pParent, sItem, pFont);
				if (nWidth < (uint32)szItem.cx) nWidth = szItem.cx;
			}

			int nHeight = rcCtrl.Height();

			rcCtrl.bottom += 100;
			rcCtrl.right = rcCtrl.left + nWidth + 30;

			CNotifyComboBox* pCombo = new CNotifyComboBox;
			pCombo->Create(WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | WS_TABSTOP | CBS_DROPDOWNLIST | CBS_HASSTRINGS | CBS_DISABLENOSCROLL, rcCtrl, pParent, nBaseID + nNumCtrls);
			pCombo->SetFont(pFont);
			pCombo->SetItemHeight(-1, nHeight - 4);
			pCombo->m_Callback.m_pfnChanged = pfnChanged;
			pCombo->m_Callback.m_pUserData = pUserData;

			// Add the entries

			sList = sEnum;

			while (!sList.IsEmpty())
			{
				int nComma = sList.Find(',');

				CString sItem = (nComma == -1) ? sList : sList.Left(nComma);
				sList = (nComma == -1) ? "" : (LPCTSTR)sList.Mid(nComma + 1);

				sItem.TrimLeft();
				sItem.TrimRight();

				pCombo->AddString(sItem);
			}

			AddToolTip(pDesc, pCombo, pToolTip);
			m_pCtrls[nNumCtrls++] = pCombo;
		}
		break;

		case CEffectPropertyDesc::ePropType_Vector :
		{
			int nLeft = rcValue.left;
			CSize szLabel = GetTextSize(pParent, "X:", pFont);
			int nSpacing = 5;
			int nEditWidth = (rcValue.right - (szLabel.cx * 3 + nSpacing * 3) - rcValue.left) / 4;

			CRect rcLabel;
			rcLabel.left = nLeft;
			rcLabel.top = rcCtrl.top;
			rcLabel.right = nLeft + szLabel.cx;
			rcLabel.bottom = rcCtrl.bottom;
			nLeft += szLabel.cx;
			m_pCtrls[nNumCtrls++] = CreateLabel(pParent, "X:", rcLabel, pFont, true);

			CNotifyEdit* pEditX = new CNotifyEdit;
			CRect rcEdit(nLeft, rcCtrl.top, nLeft + nEditWidth, rcCtrl.bottom);
			pEditX->Create(WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP, rcEdit, pParent, nBaseID + nNumCtrls);
			pEditX->SetFont(pFont);
			nLeft += nEditWidth + nSpacing;
			pEditX->m_Callback.m_pfnChanged = pfnChanged;
			pEditX->m_Callback.m_pUserData = pUserData;
			AddToolTip(pDesc, pEditX, pToolTip);
			m_pCtrls[nNumCtrls++] = pEditX;

			rcLabel.left = nLeft;
			rcLabel.top = rcCtrl.top;
			rcLabel.right = nLeft + szLabel.cx;
			rcLabel.bottom = rcCtrl.bottom;
			nLeft += szLabel.cx;
			m_pCtrls[nNumCtrls++] = CreateLabel(pParent, "Y:", rcLabel, pFont, true);

			CNotifyEdit* pEditY = new CNotifyEdit;
			rcEdit = CRect(nLeft, rcCtrl.top, nLeft + nEditWidth, rcCtrl.bottom);
			pEditY->Create(WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP, rcEdit, pParent, nBaseID + nNumCtrls);
			pEditY->SetFont(pFont);
			nLeft += nEditWidth + nSpacing;
			pEditY->m_Callback.m_pfnChanged = pfnChanged;
			pEditY->m_Callback.m_pUserData = pUserData;
			AddToolTip(pDesc, pEditY, pToolTip);
			m_pCtrls[nNumCtrls++] = pEditY;

			rcLabel.left = nLeft;
			rcLabel.top = rcCtrl.top;
			rcLabel.right = nLeft + szLabel.cx;
			rcLabel.bottom = rcCtrl.bottom;
			nLeft += szLabel.cx;
			m_pCtrls[nNumCtrls++] = CreateLabel(pParent, "Z:", rcLabel, pFont, true);

			CNotifyEdit* pEditZ = new CNotifyEdit;
			rcEdit = CRect(nLeft, rcCtrl.top, nLeft + nEditWidth, rcCtrl.bottom);
			pEditZ->Create(WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP, rcEdit, pParent, nBaseID + nNumCtrls);
			pEditZ->SetFont(pFont);
			nLeft += nEditWidth + nSpacing;
			pEditZ->m_Callback.m_pfnChanged = pfnChanged;
			pEditZ->m_Callback.m_pUserData = pUserData;
			AddToolTip(pDesc, pEditZ, pToolTip);
			m_pCtrls[nNumCtrls++] = pEditZ;

			CVectorButton* pButton = new CVectorButton(pEditX, pEditY, pEditZ);
			pButton->Create("...", WS_VISIBLE, CRect(nLeft, rcCtrl.top - 2, rcCtrl.right, rcCtrl.bottom), pParent, 0);
			pButton->SetFont(pFont);
			AddToolTip(pDesc, pButton, pToolTip);
			m_pCtrls[nNumCtrls++] = pButton;
		}
		break;

		case CEffectPropertyDesc::ePropType_Filename :
		{
			CRect rcButton(rcValue);
			rcButton.top -= 2;
			rcButton.bottom += 2;
			int nHeight = rcButton.Height();
			rcButton.right -= nHeight;

			CRezButton* pButton = new CRezButton("", pDesc->m_pszInfoString);
			pButton->Create("", WS_CHILD | WS_VISIBLE | WS_TABSTOP, rcButton, pParent, nBaseID + nNumCtrls);
			pButton->SetFont(pFont);
			pButton->m_Callback.m_pfnChanged = pfnChanged;
			pButton->m_Callback.m_pUserData = pUserData;
			AddToolTip(pDesc, pButton, pToolTip);
			m_pCtrls[nNumCtrls++] = pButton;

			CClearButton* pClear = new CClearButton(pButton, "");
			pClear->Create("C", WS_VISIBLE, CRect(rcButton.right, rcButton.top, rcCtrl.right, rcButton.bottom), pParent, 0);
			pClear->SetFont(pFont);
			pClear->m_Callback.m_pfnChanged = pfnChanged;
			pClear->m_Callback.m_pUserData = pUserData;
			AddToolTip(pDesc, pClear, pToolTip);
			m_pCtrls[nNumCtrls++] = pClear;
		}
		break;

		case CEffectPropertyDesc::ePropType_Color :
		{
			CSize szLabel = GetTextSize(pParent, "Alpha:", pFont);
			int nWidth = rcValue.Width();
			uint32 nCtrlWidth = (uint32)(nWidth - szLabel.cx - 60) / 2;
			int nLeft = rcValue.left;

			CColorButton* pButton = new CColorButton;
			pButton->Create("", WS_CHILD | WS_VISIBLE | WS_TABSTOP, CRect(nLeft, rcValue.top, nLeft + nCtrlWidth, rcValue.bottom), pParent, nBaseID + nNumCtrls);
			nLeft += nCtrlWidth + 10;
			pButton->m_Callback.m_pfnChanged = pfnChanged;
			pButton->m_Callback.m_pUserData = pUserData;
			AddToolTip(pDesc, pButton, pToolTip);
			m_pCtrls[nNumCtrls++] = pButton;

			m_pCtrls[nNumCtrls++] = CreateLabel(pParent, "Alpha:", CRect(nLeft, rcValue.top, nLeft + szLabel.cx, rcValue.bottom), pFont, true);
			nLeft += szLabel.cx + 10;

			CNotifyEdit* pEdit = new CNotifyEdit;
			pEdit->Create(WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP, CRect(nLeft, rcValue.top, nLeft + nCtrlWidth, rcValue.bottom), pParent, nBaseID + nNumCtrls);
			pEdit->SetFont(pFont);
			pEdit->m_Callback.m_pfnChanged = pfnChanged;
			pEdit->m_Callback.m_pUserData = pUserData;
			AddToolTip(pDesc, pEdit, pToolTip);
			m_pCtrls[nNumCtrls++] = pEdit;
			nLeft += nCtrlWidth;

			CFloatSpinCtrl* pSpin = new CFloatSpinCtrl(pEdit);
			pSpin->Create(WS_VISIBLE, CRect(nLeft, rcCtrl.top, nLeft + 40, rcCtrl.bottom), pParent, 0);
			AddToolTip(pDesc, pSpin, pToolTip);
			m_pCtrls[nNumCtrls++] = pSpin;
		}
		break;

		case CEffectPropertyDesc::ePropType_UI :
		{
			if (!_stricmp(pDesc->m_pszName, "UIType_TextLine"))
				m_pCtrls[nNumCtrls++] = CreateLabel(pParent, pDesc->m_pszInfoString, rcValue, pFont, false);
		}
		break;
	}

	if (pnNumCtrls) *pnNumCtrls = nNumCtrls;

	m_eType = pDesc->m_eType;

	return true;
}

bool CEffectPropertyCtrls::SetValue(CEffectProperty* pProp, uint32 nKey)
{
	if (!pProp || (nKey >= pProp->GetNumKeys())) return false;
	if (!pProp->GetDesc() || (pProp->GetDesc()->m_eType != m_eType)) return false;

	SEffectPropertyKey* pKey = pProp->GetKey(nKey);

	switch (m_eType)
	{
		case CEffectPropertyDesc::ePropType_Int :
			SetCtrlText(m_pCtrls[1], "%d", pKey->m_uData.m_nIntVal);
		break;

		case CEffectPropertyDesc::ePropType_Float :
			SetCtrlText(m_pCtrls[1], FLOAT_PRECISION, pKey->m_uData.m_fFloatVal);
		break;

		case CEffectPropertyDesc::ePropType_Enum :
		{
			CComboBox* pCombo = (CComboBox*)m_pCtrls[1];
			if (pCombo)
			{
				int nSel = pCombo->FindStringExact(-1, pKey->m_uData.m_pszStringVal);
				if (nSel < 0) nSel = 0;
				pCombo->SetCurSel(nSel);
			}
		}
		break;

		case CEffectPropertyDesc::ePropType_Vector :
			SetCtrlText(m_pCtrls[2], FLOAT_PRECISION, pKey->m_uData.m_fVectorVal[0]);
			SetCtrlText(m_pCtrls[4], FLOAT_PRECISION, pKey->m_uData.m_fVectorVal[1]);
			SetCtrlText(m_pCtrls[6], FLOAT_PRECISION, pKey->m_uData.m_fVectorVal[2]);
		break;

		case CEffectPropertyDesc::ePropType_String :
		case CEffectPropertyDesc::ePropType_Filename :
		case CEffectPropertyDesc::ePropType_Animation :
		case CEffectPropertyDesc::ePropType_ClientFXRef :
			SetCtrlText(m_pCtrls[1], "%s", pKey->m_uData.m_pszStringVal);
		break;

		case CEffectPropertyDesc::ePropType_Color :
		{
			CColorButton* pButton = (CColorButton*)m_pCtrls[1];
			if (pButton) pButton->SetColor(GETR(pKey->m_uData.m_nColorVal), GETG(pKey->m_uData.m_nColorVal), GETB(pKey->m_uData.m_nColorVal));

			SetCtrlText(m_pCtrls[3], FLOAT_PRECISION, GETA(pKey->m_uData.m_nColorVal) / 255.0f);
		}
		break;
	}

	return true;
}

bool CEffectPropertyCtrls::GetValue(CEffectProperty* pProp, uint32 nKey)
{
	if (!pProp || (nKey >= pProp->GetNumKeys())) return false;
	if (!pProp->GetDesc() || (pProp->GetDesc()->m_eType != m_eType)) return false;

	SEffectPropertyKey* pKey = pProp->GetKey(nKey);

	switch (m_eType)
	{
		case CEffectPropertyDesc::ePropType_Int :
			pKey->m_uData.m_nIntVal = atoi(GetCtrlText(m_pCtrls[1]));
		break;

		case CEffectPropertyDesc::ePropType_Float :
			pKey->m_uData.m_fFloatVal = (float)atof(GetCtrlText(m_pCtrls[1]));
		break;

		case CEffectPropertyDesc::ePropType_String :
		case CEffectPropertyDesc::ePropType_Animation :
		case CEffectPropertyDesc::ePropType_ClientFXRef :
		{
			CString sValue = GetCtrlText(m_pCtrls[1]);
			LTStrCpy(pKey->m_uData.m_pszStringVal, sValue, LTARRAYSIZE(pKey->m_uData.m_pszStringVal));
		}
		break;

		case CEffectPropertyDesc::ePropType_Enum :
		{
			CComboBox* pCombo = (CComboBox*)m_pCtrls[1];
			if (pCombo)
			{
				int nSel = pCombo->GetCurSel();
				if (nSel == CB_ERR) nSel = 0;

				CString sValue;
				pCombo->GetLBText(nSel, sValue);
				LTStrCpy(pKey->m_uData.m_pszStringVal, sValue, LTARRAYSIZE(pKey->m_uData.m_pszStringVal));
			}
		}
		break;

		case CEffectPropertyDesc::ePropType_Vector :
			pKey->m_uData.m_fVectorVal[0] = (float)atof(GetCtrlText(m_pCtrls[2]));
			pKey->m_uData.m_fVectorVal[1] = (float)atof(GetCtrlText(m_pCtrls[4]));
			pKey->m_uData.m_fVectorVal[2] = (float)atof(GetCtrlText(m_pCtrls[6]));
		break;

		case CEffectPropertyDesc::ePropType_Filename :
		{
			CString sValue = GetCtrlText(m_pCtrls[1]);
			LTStrCpy(pKey->m_uData.m_pszStringVal, sValue, LTARRAYSIZE(pKey->m_uData.m_pszStringVal));
		}
		break;

		case CEffectPropertyDesc::ePropType_Color :
		{
			uint32 nRed = 0;
			uint32 nGreen = 0;
			uint32 nBlue = 0;

			CColorButton* pButton = (CColorButton*)m_pCtrls[1];
			if (pButton)
			{
				nRed   = pButton->GetRed();
				nGreen = pButton->GetGreen();
				nBlue  = pButton->GetBlue();
			}

			int nAlpha = LTCLAMP((int)(atof(GetCtrlText(m_pCtrls[3])) * 255.0f), 0, 255);

			pKey->m_uData.m_nColorVal = SETRGBA(nRed, nGreen, nBlue, nAlpha);
		}
		break;
	}

	return true;
}

void CEffectPropertyCtrls::Show(bool bShow)
{
	int nShow = bShow ? SW_SHOW : SW_HIDE;

	for (uint32 nCurrCtrl = 0; nCurrCtrl < MAX_CTRLS; nCurrCtrl++)
	{
		if (m_pCtrls[nCurrCtrl])
			m_pCtrls[nCurrCtrl]->ShowWindow(nShow);
	}
}

void CEffectPropertyCtrls::Enable(bool bEnable)
{
	switch (m_eType)
	{
		case CEffectPropertyDesc::ePropType_Int :
		case CEffectPropertyDesc::ePropType_Float :
		case CEffectPropertyDesc::ePropType_Filename :
			EnableCtrl(m_pCtrls[1], bEnable);
			EnableCtrl(m_pCtrls[2], bEnable);
		break;

		case CEffectPropertyDesc::ePropType_String :
		case CEffectPropertyDesc::ePropType_Animation :
		case CEffectPropertyDesc::ePropType_ClientFXRef :
			EnableCtrl(m_pCtrls[1], bEnable);
		break;

		case CEffectPropertyDesc::ePropType_Enum :
			EnableCtrl(m_pCtrls[1], bEnable);
		break;

		case CEffectPropertyDesc::ePropType_Vector :
			EnableCtrl(m_pCtrls[2], bEnable);
			EnableCtrl(m_pCtrls[4], bEnable);
			EnableCtrl(m_pCtrls[6], bEnable);
			EnableCtrl(m_pCtrls[7], bEnable);
		break;

		case CEffectPropertyDesc::ePropType_Color :
			EnableCtrl(m_pCtrls[1], bEnable);
			EnableCtrl(m_pCtrls[3], bEnable);
		break;
	}
}

void CEffectPropertyCtrls::GetRect(CRect& rcCtrls)
{
	rcCtrls.SetRect(0, 0, 0, 0);

	// Find the first control

	for (uint32 nCurrCtrl = 0; nCurrCtrl < MAX_CTRLS; ++nCurrCtrl)
	{
		if (!m_pCtrls[nCurrCtrl]) continue;

		m_pCtrls[nCurrCtrl]->GetClientRect(&rcCtrls);
		m_pCtrls[nCurrCtrl]->ClientToScreen(&rcCtrls);
		m_pCtrls[nCurrCtrl]->GetParent()->ScreenToClient(&rcCtrls);

		for (; nCurrCtrl < MAX_CTRLS; nCurrCtrl++)
		{
			if (m_pCtrls[nCurrCtrl])
			{
				CRect rcCtrl;
				m_pCtrls[nCurrCtrl]->GetClientRect(&rcCtrl);
				m_pCtrls[nCurrCtrl]->ClientToScreen(&rcCtrl);
				m_pCtrls[nCurrCtrl]->GetParent()->ScreenToClient(&rcCtrl);

				rcCtrls.UnionRect(CRect(rcCtrls), &rcCtrl);
			}
		}
		return;
	}
}

void CEffectPropertyCtrls::Move(int nX, int nY)
{
	for (uint32 nCurrCtrl = 0; nCurrCtrl < MAX_CTRLS; nCurrCtrl++)
	{
		if (m_pCtrls[nCurrCtrl])
		{
			CRect rcCtrl;
			m_pCtrls[nCurrCtrl]->GetClientRect(&rcCtrl);
			m_pCtrls[nCurrCtrl]->ClientToScreen(&rcCtrl);
			m_pCtrls[nCurrCtrl]->GetParent()->ScreenToClient(&rcCtrl);

			m_pCtrls[nCurrCtrl]->MoveWindow(rcCtrl.left + nX, rcCtrl.top + nY, rcCtrl.Width(), rcCtrl.Height(), FALSE);
		}
	}
}
