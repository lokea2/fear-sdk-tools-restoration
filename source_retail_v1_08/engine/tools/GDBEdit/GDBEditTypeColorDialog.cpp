#include "stdafx.h"
#include "GDBEditTypeColorDialog.h"
#include "GDBEdit.h"
#include "ltstrutils.h"

// Access the shared palette's protected color array through a member pointer.
class CGDBEditPaletteAccess : public CCustomColorPalette
{
public:
	static CMPColor& ColorAt(CCustomColorPalette& Palette, int nIndex)
	{
		return (Palette.*(&CGDBEditPaletteAccess::m_Colors))[nIndex];
	}
};

IMPLEMENT_DYNAMIC(CGDBEditTypeColorDialog, CMPColorDialog)
BEGIN_MESSAGE_MAP(CGDBEditTypeColorDialog, CMPColorDialog)
END_MESSAGE_MAP()

CGDBEditTypeColorDialog::CGDBEditTypeColorDialog(CMPColor Color, DWORD dwFlags, CWnd* pParent)
	: CMPColorDialog(Color, dwFlags, pParent)
{
}

CGDBEditTypeColorDialog::~CGDBEditTypeColorDialog()
{
}

bool CGDBEditTypeColorDialog::LoadCustomColors()
{
	for (int i = 0; i < MPCC_NUMCOLORS; ++i)
	{
		int nR = 255, nG = 255, nB = 255, nA = 255;
		wchar_t szKey[64];
		LTSNPrintF(szKey, LTARRAYSIZE(szKey), L"Color%.2d", i);
		std::wstring sValue;
		if (theApp.m_GDBEditMgr.GetSettings().ReadString(L"Custom.Colors", szKey, sValue))
			swscanf(sValue.c_str(), L"%d, %d, %d, %d", &nR, &nG, &nB, &nA);
		CGDBEditPaletteAccess::ColorAt(m_Palette, i).SetRGBA(nR, nG, nB, nA);
		LTSNPrintF(szKey, LTARRAYSIZE(szKey), L"Description.Color%.2d", i);
		if (theApp.m_GDBEditMgr.GetSettings().ReadString(L"Custom.Colors", szKey, sValue))
		{
			const wchar_t* szDescription = sValue.c_str();
			m_sDescriptions[i] = szDescription;
		}
	}
	return true;
}

bool CGDBEditTypeColorDialog::SaveCustomColors()
{
	for (int i = 0; i < MPCC_NUMCOLORS; ++i)
	{
		CMPColor Color = CGDBEditPaletteAccess::ColorAt(m_Palette, i);
		wchar_t szKey[64], szValue[128];
		LTSNPrintF(szKey, LTARRAYSIZE(szKey), L"Color%.2d", i);
		LTSNPrintF(szValue, LTARRAYSIZE(szValue), L"%3d, %3d, %3d, %3d", Color.GetR(), Color.GetG(), Color.GetB(), Color.GetA());
		theApp.m_GDBEditMgr.GetSettings().WriteString(L"Custom.Colors", szKey, szValue);
		LTSNPrintF(szKey, LTARRAYSIZE(szKey), L"Description.Color%.2d", i);
		const wchar_t* szDescription = m_sDescriptions[i];
		theApp.m_GDBEditMgr.GetSettings().WriteString(L"Custom.Colors", szKey, szDescription);
	}
	theApp.m_GDBEditMgr.SaveSettings();
	return true;
}
