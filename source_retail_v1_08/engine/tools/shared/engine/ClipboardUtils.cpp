#include "stdafx.h"
#include "ClipboardUtils.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

bool IsClipboardTextAvailable()
{
	BOOL bUnicode = IsClipboardFormatAvailable(CF_UNICODETEXT);
	BOOL bAnsi = IsClipboardFormatAvailable(CF_TEXT);
	return bUnicode || bAnsi;
}

bool GetClipboardText(std::wstring& sText)
{
	if (!IsClipboardTextAvailable())
		return false;
	if (!OpenClipboard(AfxGetMainWnd()->GetSafeHwnd()))
		return false;

	if (IsClipboardFormatAvailable(CF_UNICODETEXT))
	{
		HANDLE hData = GetClipboardData(CF_UNICODETEXT);
		if (hData)
		{
			uint32 nLength = GlobalSize(hData) / sizeof(wchar_t);
			const wchar_t* pszData = (const wchar_t*)GlobalLock(hData);
			sText.assign(pszData, nLength);
			GlobalUnlock(hData);
			CloseClipboard();
			return true;
		}
	}
	else if (IsClipboardFormatAvailable(CF_TEXT))
	{
		HANDLE hData = GetClipboardData(CF_TEXT);
		if (hData)
		{
			uint32 nLength = GlobalSize(hData);
			const char* pszData = (const char*)GlobalLock(hData);
			std::string sAnsi;
			sAnsi.assign(pszData, nLength);
			sText = MPA2W(sAnsi.c_str());
			GlobalUnlock(hData);
			CloseClipboard();
			return true;
		}
	}
	CloseClipboard();
	return false;
}

bool SetClipboardAnsi(const char* pszText)
{
	HGLOBAL hData = GlobalAlloc(GMEM_MOVEABLE, LTStrLen(pszText) + 1);
	if (!hData)
		return false;
	char* pszData = (char*)GlobalLock(hData);
	if (!pszData)
	{
		GlobalFree(hData);
		return false;
	}
	LTStrCpy(pszData, pszText, LTStrLen(pszText) + 1);
	GlobalUnlock(hData);
	SetClipboardData(CF_TEXT, hData);
	return true;
}

bool SetClipboardUnicode(const wchar_t* pszText)
{
	HGLOBAL hData = GlobalAlloc(GMEM_MOVEABLE, (LTStrLen(pszText) + 1) * sizeof(wchar_t));
	if (!hData)
		return false;
	wchar_t* pszData = (wchar_t*)GlobalLock(hData);
	if (!pszData)
	{
		GlobalFree(hData);
		return false;
	}
	LTStrCpy(pszData, pszText, LTStrLen(pszText) + 1);
	GlobalUnlock(hData);
	SetClipboardData(CF_UNICODETEXT, hData);
	return true;
}

bool SetClipboardText(const wchar_t* pszText)
{
	if (!OpenClipboard(AfxGetMainWnd()->GetSafeHwnd()))
		return false;
	if (!EmptyClipboard())
	{
		CloseClipboard();
		return false;
	}
	SetClipboardUnicode(pszText);
	SetClipboardAnsi(MPW2A(pszText));
	CloseClipboard();
	return true;
}
