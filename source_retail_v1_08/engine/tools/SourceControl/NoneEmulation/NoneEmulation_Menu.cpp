// NoneEmulation_Menu.cpp
// There are no menu commands
// (the name of the file is ours)
#include "stdafx.h"
#include "NoneEmulation.h"

STDMETHODIMP CNoneEmulation::CreateMenu(BSTR wszServerFile, long idBase, void** phMenu)
{
	return E_NOTIMPL;
}

STDMETHODIMP CNoneEmulation::ExecuteMenuCommand(BSTR wszServerFile, long idMenuItem)
{
	return E_NOTIMPL;
}

STDMETHODIMP CNoneEmulation::GetMenuItemHelp(BSTR wszServerFile, long idMenuItem, BSTR* wszHelp)
{
	return E_NOTIMPL;
}
