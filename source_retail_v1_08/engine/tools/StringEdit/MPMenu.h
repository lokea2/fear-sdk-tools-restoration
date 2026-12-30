#ifndef __MPMENU_H__
#define __MPMENU_H__

#include <afxext.h>
#include <vector>

// Reconstructed filename and class, member and parameter names.
class CMPMenuItem;
struct CMPMenuData
{
	HMENU hMenu;
	std::vector<CMPMenuItem*> items;
	int nTextWidth;

	~CMPMenuData();
	BOOL operator==(HMENU hOther) const;
};

class CMPKeyName
{
public:
	CMPKeyName(LPCTSTR lpszName, WORD nKey);
	BOOL operator==(const WORD& nKey) const;

	CString m_sName;
	WORD m_nKey;
};

class CMPAccelerator : public ACCEL
{
public:
	CMPAccelerator(const ACCEL& accel);
	BOOL operator<(const CMPAccelerator& accel) const;
	BOOL operator==(const CMPAccelerator& accel) const;
	BOOL operator==(const WORD& nCommand) const;
};

class CMPMenu
{
public:
	CMPMenu();
	~CMPMenu();

	bool AddKeyName(WORD nKey, LPCTSTR lpszName);
	bool AddAccelerators(HACCEL hAccel);
	bool AddToolBar(CToolBar* pToolBar);
	bool RemoveToolBar(CToolBar* pToolBar);
	bool ConvertMenu(HMENU hMenu);
	bool GetAcceleratorText(const ACCEL* pAccel, CString& str);
	HICON GetIcon(WORD nCommand, int nImageList, SIZE* pSize);
	void OnDrawItem(int nID, LPDRAWITEMSTRUCT pDraw);
	void OnMeasureItem(int nID, LPMEASUREITEMSTRUCT pMeasure);
	void OnInitMenuPopup(CMenu* pMenu, UINT nIndex, BOOL bSystemMenu);
	LRESULT OnUnInitMenuPopup(WPARAM wParam, LPARAM lParam);

private:
	bool GetTextSize(LPCTSTR lpszText, SIZE& size, HDC hDC);
	bool GetItemSize(LPCTSTR lpszText, WORD nCommand, int nTextWidth,
		SIZE& size, HDC hDC);

	std::vector<CMPMenuData*> m_Menus;
	std::vector<CMPAccelerator> m_Accelerators;
	std::vector<CToolBar*> m_ToolBars;
	std::vector<CMPKeyName> m_KeyNames;
};

// The one menu object of the program
extern CMPMenu g_Menu;

#endif
