#include "stdafx.h"
#include "EffectPropertySet.h"
#include "FunctionButton.h"
#include "FunctionCurveDlg.h"

CFunctionButton::CFunctionButton(CEffectPropertySet* pProps, unsigned int nProp)
	: m_pProps(pProps), m_nProp(nProp)
{
}

CFunctionButton::~CFunctionButton()
{
}

BEGIN_MESSAGE_MAP(CFunctionButton, CButton)
	ON_CONTROL_REFLECT(BN_CLICKED, OnClicked)
END_MESSAGE_MAP()

void CFunctionButton::OnClicked()
{
	if (m_pProps)
	{
		CEffectProperty* pProp = m_pProps->GetProperty(m_nProp);
		if (pProp)
		{
			bool bReadOnly = m_pProps->GetPropertyDirect(m_nProp) == NULL;
			CFunctionCurveDlg dlg(pProp, bReadOnly, GetParent());
			if (dlg.DoModal() == IDOK && dlg.GetEditProp())
				*pProp = *dlg.GetEditProp();
		}
	}
}
