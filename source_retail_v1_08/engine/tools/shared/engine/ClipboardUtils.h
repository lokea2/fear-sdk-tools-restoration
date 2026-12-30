#ifndef __CLIPBOARDUTILS_H__
#define __CLIPBOARDUTILS_H__

// Reconstructed file and function names.

#include <string>

// Is there text on the clipboard?
bool IsClipboardTextAvailable();

// Reads the text of the clipboard, Unicode if there is any
bool GetClipboardText(std::wstring& sText);

// Puts text on the clipboard as Unicode and as ANSI
bool SetClipboardText(const wchar_t* pszText);

#endif
