#include "stdafx.h"
#include "resource.h"
#include "SoundToolbar.h"
#include "StringEditDoc.h"
#include "ltassert.h"

IMPLEMENT_DYNAMIC(CSoundToolbar, CComboBoxToolbar)

CSoundToolbar::CSoundToolbar()
{
}

CSoundToolbar::~CSoundToolbar()
{
}

BEGIN_MESSAGE_MAP(CSoundToolbar, CComboBoxToolbar)
END_MESSAGE_MAP()

bool CSoundToolbar::CreateControls()
{
	GetToolBarCtrl().SetButtonStructSize(sizeof(TBBUTTON));

	if(!CreateComboBox(&m_ComboBox, 1000, 1001, ID_STRING_PLAY_VOICE, 100))
		return false;

	m_ToolTip.Create(this, TTS_BALLOON);
	m_ToolTip.SetTitle(1, L"Voice");
	m_ToolTip.Activate(TRUE);
	m_ToolTip.SetMaxTipWidth(200);
	m_ToolTip.SetDelayTime(TTDT_AUTOPOP, 10000);
	m_ToolTip.AddTool(&m_ComboBox, L"Select the language that will be used to playback voice files.");
	return true;
}

BOOL CSoundToolbar::PreTranslateMessage(MSG* pMsg)
{
	if(IsWindow(m_ToolTip.GetSafeHwnd()))
		m_ToolTip.RelayEvent(pMsg);

	return CComboBoxToolbar::PreTranslateMessage(pMsg);
}

bool CSoundToolbar::Update(CStringEditDoc* pDoc)
{
	if(!pDoc)
	{
#line 73
		LTASSERT(pDoc, "CSoundToolbar::Update");
		return false;
	}

	CString sText;
	m_ComboBox.GetWindowText(sText);
	m_ComboBox.ResetContent();

	int nSelection = 0;
	for(uint32 nColumn = 0; nColumn < pDoc->m_Columns.size(); nColumn++)
	{
		if(pDoc->m_Columns[nColumn].m_bCompile)
		{
			const wchar_t* wszColumnName = pDoc->m_Columns[nColumn].m_sName.c_str();
			TStringLanguageList::iterator it;
			it = std::find(pDoc->m_Languages.begin(), pDoc->m_Languages.end(), wszColumnName);
			if(it != pDoc->m_Languages.end())
			{
				const wchar_t* wszName = pDoc->m_Columns[nColumn].m_sName.c_str();
				int nIndex = m_ComboBox.AddString(wszName);
				if(LTStrIEquals((const wchar_t*)sText, wszName))
					nSelection = nIndex;
			}
		}
	}

	if(m_ComboBox.GetCount() > 0)
	{
		m_ComboBox.SetCurSel(nSelection);
		m_ComboBox.EnableWindow(TRUE);
	}
	else
	{
		m_ComboBox.EnableWindow(FALSE);
	}

	return true;
}
