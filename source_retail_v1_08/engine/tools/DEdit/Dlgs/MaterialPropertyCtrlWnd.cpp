// MaterialPropertyCtrlWnd.cpp : the list with the parameters of a material
//

#include "bdefs.h"
#include "dedit.h"
#include "materialpropertyctrlwnd.h"
#include "texturepreviewbutton.h"
#include "d_filemgr.h"
#include "edithelpers.h"
#include "editprojectmgr.h"
#include "igameworldedit.h"
#include "projectbar.h"
#include "vectoredit.h"
#include "matrixedit.h"
#include "filefilter.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

//first ID for all the controls
#define BASE_CONTROL_ID				20000
#define PROPERTY_CONTROL_HEIGHT		24
#define PROPERTY_SPACING			2
#define PROPERTY_HEIGHT				(PROPERTY_CONTROL_HEIGHT + PROPERTY_SPACING)
#define PREVIEW_BUTTON_WIDTH		24
#define NAME_SPACING				20

//the length of the class names of the controls
#define MAX_CLASS_NAME				128

BEGIN_MESSAGE_MAP(CMaterialPropertyCtrlWnd, CWnd)
	//{{AFX_MSG_MAP(CMaterialPropertyCtrlWnd)
	ON_WM_VSCROLL()
	ON_WM_PAINT()
	ON_WM_CREATE()
	ON_WM_MOUSEWHEEL()
	ON_WM_LBUTTONDOWN()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()


//---------------------------------------------------------------------------
//Utility functions

//given a string it will property format it to be a name
static CString	FormatStaticText(const char* pszText)
{
	CString rv;
	rv.Format("%s ", pszText);
	return rv;
}

SMaterialProperty::SMaterialProperty() :
	m_bEnabled(true),
	m_bModified(false),
	m_pParam(NULL)
{
}

SMaterialProperty::~SMaterialProperty()
{
	delete m_pParam;
}

/////////////////////////////////////////////////////////////////////////////
// CMaterialPropertyCtrlWnd

CMaterialPropertyCtrlWnd::CMaterialPropertyCtrlWnd() :
	m_pPropList(NULL)
{
	SetAllControlsToNull();
}

CMaterialPropertyCtrlWnd::~CMaterialPropertyCtrlWnd()
{
	EmptyPropertyList();
}


//sets all the control pointers to NULL
void CMaterialPropertyCtrlWnd::SetAllControlsToNull()
{
	for(uint32 nCurrProp = 0; nCurrProp < MAX_PROPS_PER_GROUP; nCurrProp++)
	{
		m_pPropName[nCurrProp] = NULL;

		for(uint32 nCurrCtrl = 0; nCurrCtrl < MAX_CONTROLS_PER_PROP; nCurrCtrl++)
		{
			m_pPropControl[nCurrProp][nCurrCtrl] = NULL;
		}
	}
}

//finds the maximum width of the names in pixels
uint32 CMaterialPropertyCtrlWnd::FindMaxNameWidth(TMaterialPropertyList* pPropList)
{
	if(!pPropList)
		return 0;

	//get the DC and install the font
	CDC* pDC = GetDC();
	CFont* pOldFont = pDC->SelectObject(&m_Font);

	//now find the max width
	uint32 nMaxWidth = 0;

	for(TMaterialPropertyList::iterator it = pPropList->begin(); it != pPropList->end(); it++)
	{
		//cache the pointer
		SMaterialProperty* pProp = *it;
		if(!pProp || !pProp->m_pParam)
			continue;

		//get the pixel width
		CSize size = pDC->GetTextExtent(FormatStaticText(pProp->m_pParam->GetName()));

		//update the max
		nMaxWidth = LTMAX((uint32)size.cx, nMaxWidth);
	}

	//reset the font
	pDC->SelectObject(pOldFont);

	return nMaxWidth;
}

//called when the properties need to be recreated
BOOL CMaterialPropertyCtrlWnd::CreatePropertyList(TMaterialPropertyList* pPropList)
{
	//clean up the old stuff
	if(EmptyPropertyList() == FALSE)
	{
		return FALSE;
	}

	if(!pPropList)
		return FALSE;

	//save this list
	m_pPropList = pPropList;

	//now we need to do dimension info gathering for laying out the properties
	CRect rClient;
	GetClientRect(rClient);

	//get info for the scrollbars
	uint32 nNumProps = pPropList->size();
	uint32 nPropHeight		= PROPERTY_HEIGHT;

	CRect rPadding(5, 5, 5, 5);

	//we can now setup the scrollbar information since we now can know the height
	SCROLLINFO	ScrollInfo;
	ScrollInfo.cbSize		= sizeof(ScrollInfo);
	ScrollInfo.fMask		= SIF_ALL;
	ScrollInfo.nMin			= 0;
	ScrollInfo.nMax			= PROPERTY_HEIGHT * nNumProps + rPadding.top + rPadding.bottom;
	ScrollInfo.nPos			= 0;
	ScrollInfo.nPage		= rClient.Height();
	SetScrollInfo(SB_VERT, &ScrollInfo);

	//one other thing we need to do is run through and get the dimensions of all the static
	//controls
	uint32 nMaxNameWidth	= FindMaxNameWidth(pPropList);
	
	//now we need to reget the dimensions since that call could've taken away or added
	//the scrollbar
	GetClientRect(rClient);

	//shrink the rectangle a bit
	rClient.DeflateRect(rPadding);

	//find the dimensions for the name along the X
	uint32 nNameStartX		= rPadding.left;
	uint32 nNameEndX		= rPadding.left + nMaxNameWidth;

	//find the dimensions for the control area on the X
	uint32 nControlStartX	= nNameEndX + NAME_SPACING;
	uint32 nControlEndX		= rPadding.left + rClient.Width();

	//now find the height for the property
	uint32 nCurrY			= rPadding.top;

	//the current ID
	uint32 nCurrID			= BASE_CONTROL_ID;

	//find the height of the font so we can center the names of the properties
	uint32 nFontHeight		= GetFontHeight();

	//now we need to allocate all of the names and appropriate controls
	for(uint32 nCurrProp = 0; nCurrProp < nNumProps; nCurrProp++)
	{
		if(!(*pPropList)[nCurrProp])
			continue;

		CMaterialInstanceParam* pParam = (*pPropList)[nCurrProp]->m_pParam;
		if(!pParam)
			continue;

		//allocate the name for this item
		m_pPropName[nCurrProp] = new CStatic;

		//check the allocation
		if(m_pPropName[nCurrProp] == NULL)
		{
			EmptyPropertyList();
			return FALSE;
		}

		//the Y position, (need to center it)
		uint32 nTextY = nCurrY + (PROPERTY_CONTROL_HEIGHT - nFontHeight) / 2;

		//now setup the name
		CString sName = FormatStaticText(pParam->GetName());

		m_pPropName[nCurrProp]->Create(sName, WS_CHILD | WS_VISIBLE | SS_RIGHT, 
										CRect(nNameStartX, nTextY, nNameEndX, nCurrY + nPropHeight),
										this);

		m_pPropName[nCurrProp]->SetFont(&m_Font);

		//now create the other controls based upon the property type
		CreatePropertyControls(	pParam, nCurrProp, nCurrID, 
								CRect(nControlStartX, nCurrY, nControlEndX, nCurrY + nPropHeight - PROPERTY_SPACING));

		//update the offsets
		nCurrY  += nPropHeight;
		nCurrID += MAX_CONTROLS_PER_PROP;
	}

	UpdateControlEnabledStatus();

	return TRUE;
}

//frees all the properties from this window and erases all attachements to the list
BOOL CMaterialPropertyCtrlWnd::EmptyPropertyList()
{
	//remove the tooltips first
	if(m_pPropList)
	{
		RemoveTooltips();
	}

	//run through our list of controls and free each one
	for(uint32 nCurrProp = 0; nCurrProp < MAX_PROPS_PER_GROUP; nCurrProp++)
	{
		delete m_pPropName[nCurrProp];
		m_pPropName[nCurrProp] = NULL;

		for(uint32 nCurrCtrl = 0; nCurrCtrl < MAX_CONTROLS_PER_PROP; nCurrCtrl++)
		{
			delete m_pPropControl[nCurrProp][nCurrCtrl];
			m_pPropControl[nCurrProp][nCurrCtrl] = NULL;
		}
	}

	m_pPropList = NULL;

	return TRUE;
}






























//called to update the values inside of the controls of a property
BOOL CMaterialPropertyCtrlWnd::UpdateControlValues(uint32 nPropIndex)
{
	if(!m_pPropList || (nPropIndex > m_pPropList->size()) || !(*m_pPropList)[nPropIndex])
		return FALSE;
	CMaterialInstanceParam* pParam = (*m_pPropList)[nPropIndex]->m_pParam;
	if(!pParam)
		return FALSE;
	switch(pParam->GetType())
	{
	case eMatParamType_Texture:
		{
			CString sFilename(((CMaterialInstanceParam_Texture*)pParam)->GetFilename());
			m_pPropControl[nPropIndex][0]->SetWindowText(sFilename.IsEmpty() ? "..." : (const char*)sFilename);
			((CTexturePreviewButton*)m_pPropControl[nPropIndex][1])->SetTexture(sFilename);
		}
		break;
	case eMatParamType_Float:
		{
			CString sVal;
			sVal.Format("%.2f", ((CMaterialInstanceParam_Float*)pParam)->m_fValue);
			m_pPropControl[nPropIndex][0]->SetWindowText(sVal);
		}
		break;
	case eMatParamType_Int:
		{
			//this can be a list or an edit control
			char szClassName[MAX_CLASS_NAME];
			GetClassName(m_pPropControl[nPropIndex][0]->GetSafeHwnd(), szClassName, MAX_CLASS_NAME);
			if(LTStrICmp(szClassName, "COMBOBOX") == 0)
			{
				CComboBox* pCombo = (CComboBox*)m_pPropControl[nPropIndex][0];
				int nNumItems = pCombo->GetCount();
				for(int nCurrItem = 0; nCurrItem < nNumItems; nCurrItem++)
				{
					if(pCombo->GetItemData(nCurrItem) == ((CMaterialInstanceParam_Int*)pParam)->m_nValue)
					{
						pCombo->SetCurSel(nCurrItem);
						break;
					}
				}
			}
			else
			{
				CString sVal;
				sVal.Format("%d", ((CMaterialInstanceParam_Int*)pParam)->m_nValue);
				m_pPropControl[nPropIndex][0]->SetWindowText(sVal);
			}
		}
		break;
	case eMatParamType_Bool:
		{
			((CButton*)m_pPropControl[nPropIndex][0])->SetCheck(((CMaterialInstanceParam_Bool*)pParam)->m_bValue ? 1 : 0);
		}
		break;
	case eMatParamType_Float3:
		{
			CString sVal;
			const LTVector& vVal = ((CMaterialInstanceParam_Float3*)pParam)->m_vValue;
			sVal.Format("( %.2f, %.2f, %.2f )", vVal.x, vVal.y, vVal.z);
			m_pPropControl[nPropIndex][0]->SetWindowText(sVal);
		}
		break;
	case eMatParamType_Float4:
		{
			CString sVal;
			const LTVector4& vVal = ((CMaterialInstanceParam_Float4*)pParam)->m_vValue;
			sVal.Format("( %.2f, %.2f, %.2f, %.2f )", vVal.x, vVal.y, vVal.z, vVal.w);
			m_pPropControl[nPropIndex][0]->SetWindowText(sVal);
		}
		break;
	case eMatParamType_Matrix:
		break;
	default:
		//need to add code for new property
		LTASSERT(false, "");
		break;
	}

	return TRUE;
}


//called to update the enabled status of the controls
BOOL CMaterialPropertyCtrlWnd::UpdateControlEnabledStatus()
{
	if(!m_pPropList)
		return FALSE;

	uint32 nNumProps = m_pPropList->size();

	//run through all the controls, make and update the enabled
	for(uint32 nCurrProp = 0; nCurrProp < nNumProps; nCurrProp++)
	{
		SMaterialProperty* pProp = (*m_pPropList)[nCurrProp];
		if(!pProp)
			continue;

		//determine the enabled status of this item
		BOOL bEnabled = pProp->m_bEnabled ? TRUE : FALSE;

		for(uint32 nCurrCtrl = 0; nCurrCtrl < MAX_CONTROLS_PER_PROP; nCurrCtrl++)
		{
			CWnd* pWnd = m_pPropControl[nCurrProp][nCurrCtrl];

			//bail if it is not present
			if(pWnd == NULL)
				continue;

			//it is present, so change the status
			pWnd->EnableWindow(bEnabled);
		}

		//the preview is always available
		if(pProp->m_pParam)
		{
			switch(pProp->m_pParam->GetType())
			{
			case eMatParamType_Texture:
				if(m_pPropControl[nCurrProp][1])
					m_pPropControl[nCurrProp][1]->EnableWindow(TRUE);
				break;
			}
		}
	}

	return TRUE;
}

void CMaterialPropertyCtrlWnd::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar) 
{
	CRect rClient;
	GetClientRect(rClient);

	int nDelta = 0;

	int nOldPos = GetScrollPos(SB_VERT);

	int nMaxSize = PROPERTY_HEIGHT * MAX_PROPS_PER_GROUP;

	switch(nSBCode)
	{
	case SB_TOP:				nDelta = -nMaxSize;					break;
	case SB_BOTTOM:				nDelta = nMaxSize;					break;
	case SB_PAGEUP:				nDelta = -rClient.Height();			break;
	case SB_PAGEDOWN:			nDelta = rClient.Height();			break;
	case SB_LINEUP:				nDelta = -PROPERTY_HEIGHT;			break;
	case SB_LINEDOWN:			nDelta = PROPERTY_HEIGHT;			break;
	case SB_THUMBPOSITION:		nDelta = nPos - nOldPos;			break;
	case SB_THUMBTRACK:			nDelta = nPos - nOldPos;			break;
	default:
		break;
	}

	//get the bar range
	int nMinRng, nMaxRng;
	GetScrollRange(SB_VERT, &nMinRng, &nMaxRng);

	//now we need to find the final position and clamp it
	int nNewPos = LTMAX(nMinRng, LTMIN(nMaxRng - rClient.Height(), nOldPos + nDelta));

	//recalculate the delta (now clamped) and pixel based
	nDelta = nNewPos - nOldPos;

	//see if we even moved
	if(nDelta == 0)
		return;

	SetScrollPos(SB_VERT, nNewPos);


	//scroll the window
	ScrollWindow(0, -nDelta);

	//draw the invalidated rectangle
	UpdateWindow();
	
	CWnd::OnVScroll(nSBCode, nPos, pScrollBar);
}









//creates the appropriate controls for a property
void CMaterialPropertyCtrlWnd::CreatePropertyControls(CMaterialInstanceParam* pParam, uint32 nProp, uint32 nID, const CRect& rOrigArea)
{
	LTASSERT(pParam, "");

	//flags for all controls
	DWORD nBaseFlags = WS_CHILD | WS_VISIBLE | WS_TABSTOP;

	//a working area rectangle
	CRect rArea(rOrigArea);

	switch(pParam->GetType())
	{
	case eMatParamType_Texture:
		{
			//create the button that selects the file
			CButton* pNewButton = new CButton;
			if(pNewButton)
			{
				CRect rButtonArea(rArea);
				rButtonArea.right -= PREVIEW_BUTTON_WIDTH;

				pNewButton->Create("", nBaseFlags, rButtonArea, this, nID);
				m_pPropControl[nProp][0] = pNewButton;

				//setup the tooltip
				m_ToolTip.AddWindowTool(pNewButton, pParam->GetDescription());
			}

			//create the preview
			CTexturePreviewButton* pPreview = new CTexturePreviewButton;
			if(pPreview)
			{
				CRect rPreviewArea(rArea);
				rPreviewArea.left = rPreviewArea.right - PREVIEW_BUTTON_WIDTH;

				pPreview->Create("P", nBaseFlags | BS_OWNERDRAW, rPreviewArea, this, nID + 1);
				m_pPropControl[nProp][1] = pPreview;

				m_ToolTip.AddWindowTool(pPreview, "Preview the associated texture");
			}
		}
		break;
	case eMatParamType_Float:
		{
			//create the edit box for editing the number
			CEdit* pNewEdit = new CEdit;
			if(pNewEdit)
			{
				pNewEdit->CreateEx(WS_EX_CLIENTEDGE, "Edit", "", nBaseFlags | ES_AUTOHSCROLL,
									rArea.left, rArea.top, rArea.Width(), rArea.Height(),
									GetSafeHwnd(), (HMENU)nID);

				//save it in the list
				m_pPropControl[nProp][0] = pNewEdit;

				//setup the tooltip
				m_ToolTip.AddWindowTool(pNewEdit, pParam->GetDescription());
			}
		}
		break;
	case eMatParamType_Int:
		{
			if(LTStrIEquals(pParam->GetName(), "SurfaceFlags"))
			{
				//create the combo box for the drop down of surfaces
				CComboBox* pNewCombo = new CComboBox;
				if(pNewCombo)
				{
					pNewCombo->CreateEx(WS_EX_CLIENTEDGE, "COMBOBOX", "", nBaseFlags | WS_VSCROLL | CBS_DROPDOWNLIST | CBS_SORT,
										rArea.left, rArea.top, rArea.Width(), rArea.Height(),
										GetSafeHwnd(), (HMENU)nID);

					//save it in the list
					m_pPropControl[nProp][0] = pNewCombo;

					//setup the tooltip
					m_ToolTip.AddWindowTool(pNewCombo, pParam->GetDescription());

					//add the items
					PopulateSurfaceList(pNewCombo);
				}
			}
			else
			{
				//create the edit box for editing the number
				CEdit* pNewEdit = new CEdit;
				if(pNewEdit)
				{
					pNewEdit->CreateEx(WS_EX_CLIENTEDGE, "Edit", "", nBaseFlags | ES_AUTOHSCROLL,
										rArea.left, rArea.top, rArea.Width(), rArea.Height(),
										GetSafeHwnd(), (HMENU)nID);

					//save it in the list
					m_pPropControl[nProp][0] = pNewEdit;

					//setup the tooltip
					m_ToolTip.AddWindowTool(pNewEdit, pParam->GetDescription());
				}
			}
		}
		break;
	case eMatParamType_Bool:
		{
			//create a check box for checking/unchecking items
			CButton* pNewButton = new CButton;
			if(pNewButton)
			{
				pNewButton->Create("", nBaseFlags | BS_AUTOCHECKBOX, rArea, this, nID);
				m_pPropControl[nProp][0] = pNewButton;

				//setup the tooltip
				m_ToolTip.AddWindowTool(pNewButton, pParam->GetDescription());
			}
		}
		break;
	case eMatParamType_Float3:
	case eMatParamType_Float4:
		{
			//create a button that opens the dialog for vectors
			CButton* pNewButton = new CButton;
			if(pNewButton)
			{
				pNewButton->Create("...", nBaseFlags, rArea, this, nID);
				m_pPropControl[nProp][0] = pNewButton;

				//setup the tooltip
				m_ToolTip.AddWindowTool(pNewButton, pParam->GetDescription());
			}
		}
		break;
	case eMatParamType_Matrix:
		{
			//create a button that opens the dialog for matrices
			CButton* pNewButton = new CButton;
			if(pNewButton)
			{
				pNewButton->Create("...", nBaseFlags, rArea, this, nID);
				m_pPropControl[nProp][0] = pNewButton;


				//setup the tooltip
				m_ToolTip.AddWindowTool(pNewButton, pParam->GetDescription());
			}
		}
		break;
	default:
		LTASSERT(false, "");
		break;
	}

	//setup the fonts for all the new properties
	for(uint32 nCurrCtrl = 0; nCurrCtrl < MAX_CONTROLS_PER_PROP; nCurrCtrl++)
	{
		if(m_pPropControl[nProp][nCurrCtrl])
		{
			m_pPropControl[nProp][nCurrCtrl]->SetFont(&m_Font);
		}
	}

	UpdateControlValues(nProp);
}

void CMaterialPropertyCtrlWnd::OnPaint() 
{
	CPaintDC dc(this); // device context for painting
	
	// Do not call CWnd::OnPaint() for painting messages
}


















BOOL CMaterialPropertyCtrlWnd::OnCommand(WPARAM wParam, LPARAM lParam) 
{
	//determine if this is a control that we have created. If it is we need to identify
	//the type and handle the saving of the data

	DWORD nControlID = LOWORD( wParam );

	//if this isn't one of our controls, let windows handle it
	if(	(m_pPropList == NULL) || (nControlID < BASE_CONTROL_ID) || 
		(nControlID >= m_pPropList->size() * MAX_CONTROLS_PER_PROP + BASE_CONTROL_ID))
	{
		//not for our eyes...
		return CWnd::OnCommand(wParam, lParam);
	}

	//this is one of our controls, let find out which property it maps to
	uint32 nPropIndex = (nControlID - BASE_CONTROL_ID) / MAX_CONTROLS_PER_PROP;

	//find the index to the control
	uint32 nControlIndex = (nControlID - BASE_CONTROL_ID) % MAX_CONTROLS_PER_PROP;

	//get the property
	SMaterialProperty* pProp = (*m_pPropList)[nPropIndex];
	if(!pProp)
		return FALSE;

	CMaterialInstanceParam* pParam = pProp->m_pParam;
	if(!pParam)
		return FALSE;

	DWORD nNotifyCode = HIWORD( wParam );

	bool bModified = false;
	bool bUpdateControls = false;

	//now handle the different properties
	switch(pParam->GetType())
	{
	case eMatParamType_Texture:
		{
			CMaterialInstanceParam_Texture* pTexture = (CMaterialInstanceParam_Texture*)pParam;

			if((nControlIndex == 0) && (nNotifyCode == BN_CLICKED))
			{
				std::string sFilter;
				BuildFileFilter(sFilter, 4, eFileFilter_TextureSource, eFileFilter_TextureAnim, eFileFilter_Video, eFileFilter_All);

				CFileDialog Dlg(TRUE, "dds", NULL, OFN_FILEMUSTEXIST, sFilter.c_str());
				if(Dlg.DoModal() == IDOK)
				{
					CString sFilename = Dlg.GetPathName();
					if(!dfm_GetRelativeFilename(GetFileMgr(), sFilename))
					{
						CString sError;
						sError.Format("Error: The file %s is not located within a valid resource directory.", Dlg.GetPathName());
						MessageBox(sError, "Error", MB_OK | MB_ICONERROR);
					}
					else
					{
						pTexture->SetFilename(sFilename);
						bModified = true;
						bUpdateControls = true;
					}
				}
			}
			else if((nControlIndex == 1) && (nNotifyCode == BN_CLICKED))
			{
				//they clicked on the preview
				GetProjectBar()->EditFile(pTexture->GetFilename());
			}
		}
		break;
	case eMatParamType_Float:
		{
			if((nControlIndex == 0) && (nNotifyCode == EN_CHANGE))
			{
				CString sText;
				m_pPropControl[nPropIndex][0]->GetWindowText(sText);
				((CMaterialInstanceParam_Float*)pParam)->m_fValue = (float)atof(sText);
				bModified = true;
			}
		}
		break;
	case eMatParamType_Int:
		{
			//this can be a list or an edit control
			char szClassName[MAX_CLASS_NAME];
			GetClassName(m_pPropControl[nPropIndex][0]->GetSafeHwnd(), szClassName, MAX_CLASS_NAME);
			if(LTStrICmp(szClassName, "COMBOBOX") == 0)
			{
				if((nControlIndex == 0) && (nNotifyCode == CBN_SELCHANGE))
				{
					CComboBox* pCombo = (CComboBox*)m_pPropControl[nPropIndex][0];
					((CMaterialInstanceParam_Int*)pParam)->m_nValue = pCombo->GetItemData(pCombo->GetCurSel());
					bModified = true;
				}
			}
			else if((nControlIndex == 0) && (nNotifyCode == EN_CHANGE))
			{
				CString sText;
				m_pPropControl[nPropIndex][0]->GetWindowText(sText);
				((CMaterialInstanceParam_Int*)pParam)->m_nValue = atoi(sText);
				bModified = true;
			}
		}
		break;
	case eMatParamType_Bool:
		{
			if((nControlIndex == 0) && (nNotifyCode == BN_CLICKED))
			{
				((CMaterialInstanceParam_Bool*)pParam)->m_bValue = ((CButton*)m_pPropControl[nPropIndex][0])->GetCheck() ? true : false;
				bModified = true;
				bUpdateControls = true;
			}
		}
		break;
	case eMatParamType_Float3:
		{
			if((nControlIndex == 0) && (nNotifyCode == BN_CLICKED))
			{
				CMaterialInstanceParam_Float3* pVector = (CMaterialInstanceParam_Float3*)pParam;

				CVectorEdit Dlg;
				Dlg.SetVector(pVector->m_vValue);
				if(Dlg.DoModal() == IDOK)
				{
					pVector->m_vValue = Dlg.GetVector();
					bModified = true;
					bUpdateControls = true;
				}
			}
		}
		break;
	case eMatParamType_Float4:
		{
			if((nControlIndex == 0) && (nNotifyCode == BN_CLICKED))
			{
				CMaterialInstanceParam_Float4* pVector = (CMaterialInstanceParam_Float4*)pParam;

				CVectorEdit Dlg;
				Dlg.EnableVector4(true);
				Dlg.SetVector4(pVector->m_vValue);
				if(Dlg.DoModal() == IDOK)
				{
					pVector->m_vValue = Dlg.GetVector4();
					bModified = true;
					bUpdateControls = true;
				}
			}
		}
		break;
	case eMatParamType_Matrix:
		{
			if((nControlIndex == 0) && (nNotifyCode == BN_CLICKED))
			{
				CMaterialInstanceParam_Matrix* pMatrix = (CMaterialInstanceParam_Matrix*)pParam;
				CMatrixEdit Dlg;
				Dlg.m_Matrix = pMatrix->m_mValue;
				if(Dlg.DoModal() == IDOK)
				{
					pMatrix->m_mValue = Dlg.m_Matrix;
					bModified = true;
				}
			}
		}
		break;
	default:
		LTASSERT(false, "");
		break;
	}

	if(bModified)
		PropertyModified(nPropIndex);

	if(bUpdateControls)
		UpdateControlValues(nPropIndex);

	return CWnd::OnCommand(wParam, lParam);
}

//determines the height of the m_Font object
uint32 CMaterialPropertyCtrlWnd::GetFontHeight()
{
	CDC* pDC = GetDC();
	//install our font
	CFont* pOldFont = pDC->SelectObject(&m_Font);

	//get the struct
	TEXTMETRIC tm;
	pDC->GetTextMetrics(&tm);

	uint32 nHeight = tm.tmAscent;

	//clean up
	pDC->SelectObject(pOldFont);
	ReleaseDC(pDC);

	return nHeight;
}

//determines the absolute height (this includes the descending area)
uint32 CMaterialPropertyCtrlWnd::GetAbsoluteFontHeight()
{
	CDC* pDC = GetDC();
	//install our font
	CFont* pOldFont = pDC->SelectObject(&m_Font);

	//get the struct
	TEXTMETRIC tm;
	pDC->GetTextMetrics(&tm);

	uint32 nHeight = tm.tmAscent;

	//clean up
	pDC->SelectObject(pOldFont);
	ReleaseDC(pDC);

	return nHeight + tm.tmDescent;
}

int CMaterialPropertyCtrlWnd::OnCreate(LPCREATESTRUCT lpCreateStruct) 
{
	if (CWnd::OnCreate(lpCreateStruct) == -1)
		return -1;
	
	//just need to initialize our tool tip control
	m_ToolTip.Create(this);
	
	return 0;
}

//removes all the controls from the tool tip mgr
void CMaterialPropertyCtrlWnd::RemoveTooltips()
{
	if(!m_pPropList)
		return;

	uint32 nNumProps = m_pPropList->size();

	//run through all the controls, make and update the enabled
	//run through our list of controls and free each one
	for(uint32 nCurrProp = 0; nCurrProp < nNumProps; nCurrProp++)
	{
		for(uint32 nCurrCtrl = 0; nCurrCtrl < MAX_CONTROLS_PER_PROP; nCurrCtrl++)
		{
			//see if this control exists
			if(m_pPropControl[nCurrProp][nCurrCtrl])
			{
				m_ToolTip.DelTool(m_pPropControl[nCurrProp][nCurrCtrl]);
			}
		}
	}
}

//called when a property has been modified
BOOL CMaterialPropertyCtrlWnd::PropertyModified(uint32 nPropIndex)
{
	if(m_pPropList && (*m_pPropList)[nPropIndex])
		(*m_pPropList)[nPropIndex]->m_bModified = true;

	return TRUE;
}

BOOL CMaterialPropertyCtrlWnd::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt) 
{
	//fake a scroll message
	SendMessage(WM_VSCROLL, (zDelta > 0) ? SB_LINEUP : SB_LINEDOWN, NULL);
		
	return CWnd::OnMouseWheel(nFlags, zDelta, pt);
}

void CMaterialPropertyCtrlWnd::OnLButtonDown(UINT nFlags, CPoint point) 
{
	//we just want to grab the focus when this occurs
	SetFocus();
	
	CWnd::OnLButtonDown(nFlags, point);
}











//fills a list with the surfaces that the game has
void CMaterialPropertyCtrlWnd::PopulateSurfaceList(CComboBox* pComboBox)
{
	LTASSERT(pComboBox, "Invalid combobox object");
	if(!pComboBox)
		return;

	LTASSERT(GetProject()->m_hModule, "GameServer.dll is not loaded!");
	if(!GetProject()->m_hModule)
		return;

	PFNGETIGAMEWORLDEDIT pfnGetIGameWorldEdit = (PFNGETIGAMEWORLDEDIT)cb_GetFunctionPointer(GetProject()->m_hModule, "GetIGameWorldEdit");
	if(!pfnGetIGameWorldEdit)
		return;

	IGameWorldEdit* pGameWorldEdit = pfnGetIGameWorldEdit();
	if(!pGameWorldEdit)
		return;

	uint32 nNumSurfaces = pGameWorldEdit->GetSurfaceCount();
	for(uint32 nCurrSurface = 0; nCurrSurface < nNumSurfaces; nCurrSurface++)
	{
		char szSurface[256];
		pGameWorldEdit->GetSurfaceName(nCurrSurface, szSurface, LTARRAYSIZE(szSurface));

		uint32 nSurfaceID;
		pGameWorldEdit->GetSurfaceId(nCurrSurface, nSurfaceID);

		int nItem = pComboBox->AddString(szSurface);
		pComboBox->SetItemData(nItem, nSurfaceID);
	}
}
