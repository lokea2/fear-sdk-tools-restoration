#include "stdafx.h"
#include "GDBEditTypeEnumFindDlg.h"
#include "GDBEditTypeEnum.h"
#include "GDBEditGDIMgr.h"
#include "GDBEditSchema.h"
#include "ltstrutils.h"

IMPLEMENT_DYNAMIC(CGDBEditTypeEnumFindDlg, CDialog)

BEGIN_MESSAGE_MAP(CGDBEditTypeEnumFindDlg, CDialog)
	ON_WM_SIZE()
END_MESSAGE_MAP()

CGDBEditTypeEnumFindDlg::CGDBEditTypeEnumFindDlg(CWnd* pParent)
	: CGDBEditFindControlDlg(IDD, pParent)
{
	AfxInitRichEdit2();
}

CGDBEditTypeEnumFindDlg::~CGDBEditTypeEnumFindDlg()
{
}

void CGDBEditTypeEnumFindDlg::EnableControls(bool bEnable)
{
	m_Find.EnableWindow(bEnable);
	m_Replace.EnableWindow(bEnable);
}

void CGDBEditTypeEnumFindDlg::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, 1149, m_Find);
	DDX_Control(pDX, 1150, m_Replace);
}

bool CGDBEditTypeEnumFindDlg::GetFindValue(std::wstring& sValue)
{
	CString sText;
	m_Find.GetWindowText(sText);
	sValue = sText;
	return true;
}

bool CGDBEditTypeEnumFindDlg::GetReplaceValue(std::wstring& sValue)
{
	CString sText;
	m_Replace.GetWindowText(sText);
	sValue = sText;
	return true;
}

// An attribute with its values
struct SEnumChoice
{
	SEnumChoice(const wchar_t* szText, CGDBEditSchemaAttribDataEnum::TValues* pValue)
	{
		m_sText = szText;
		m_pValue = pValue;
	}
	bool operator<(const SEnumChoice& Other) const { return LTStrICmp(m_sText.c_str(), Other.m_sText.c_str()) < 0; }
	const wchar_t* GetText() const { return m_sText.c_str(); }
	const CGDBEditSchemaAttribDataEnum::TValues& GetValues() const { return *m_pValue; }

	std::wstring							m_sText;
	CGDBEditSchemaAttribDataEnum::TValues*	m_pValue;
};

void CGDBEditTypeEnumFindDlg::PopulateChoices()
{
	CGDBEditSchemaAttribDataEnum::TDefinitions aAttribData = CGDBEditSchemaAttribDataEnum::GetDefinitions();
	std::vector<SEnumChoice> aValues;
	for (uint32 i = 0; i < aAttribData.size(); ++i)
	{
		CString sText;
		if (aAttribData[i]->GetSchema())
			sText.Format(L"%s - %s", aAttribData[i]->GetSchema()->GetName(), aAttribData[i]->GetName());
		else
			sText.Format(L"%s", aAttribData[i]->GetName());
		aValues.push_back(SEnumChoice(sText, &aAttribData[i]->m_aValues));
	}
	std::sort(aValues.begin(), aValues.end());
	for (uint32 i = 0; i < aValues.size(); ++i)
	{
		m_Find.AddString((LPCTSTR)new CHeaderItem(aValues[i].GetText(), true));
		m_Replace.AddString((LPCTSTR)new CHeaderItem(aValues[i].GetText(), true));
		const CGDBEditSchemaAttribDataEnum::TValues& Values = *aValues[i].m_pValue;
		for (uint32 j = 0; j < Values.size(); ++j)
		{
			m_Find.AddString((LPCTSTR)new CHeaderItem(Values[j].c_str(), false));
			m_Replace.AddString((LPCTSTR)new CHeaderItem(Values[j].c_str(), false));
		}
	}
}

BOOL CGDBEditTypeEnumFindDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	COMBOBOXINFO Info;
	Info.cbSize = sizeof(Info);
	::GetComboBoxInfo(m_Find.m_hWnd, &Info);
	m_FindList.SetComboBox(&m_Find);
	m_FindList.SubclassWindow(Info.hwndList);
	Info.cbSize = sizeof(Info);
	::GetComboBoxInfo(m_Replace.m_hWnd, &Info);
	m_ReplaceList.SubclassWindow(Info.hwndList);
	PopulateChoices();

	CRect rc;
	GetClientRect(&rc);
	RepositionControls(rc.Width(), rc.Height());
	return TRUE;
}

void CGDBEditTypeEnumFindDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	ResizeControl(&m_Find, cx, cy);
	ResizeControl(&m_Replace, cx, cy);
}
