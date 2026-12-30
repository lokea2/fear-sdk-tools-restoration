#include "stdafx.h"
#include <stdio.h>
#include "AssertWin32Mgr.h"
#include "AssertDlg.h"
#include "ExceptionHandler.h"
#include "StackTrace.h"

static char s_szStackTrace[4096];
static char s_szAssert[512];
static char s_szMessage[512];
static bool s_bInAssert;

extern "C" __declspec(dllexport) IAssertWin32Mgr* GetAssertWin32Mgr()
{
	static CAssertWin32Mgr Mgr;
	return &Mgr;
}

int CAssertWin32Mgr::RunAssert(const char* sAssert, const char* sFilename, int nLine, const char* sFunction,
	bool bShowAssert, const char* sFmt, va_list* pArgs)
{
	if (s_bInAssert)
		return LT_ASSERT_RESULT_CONTINUE;

	bool bStackTrace = bShowAssert;
	if (m_Display == LTAssert::eDisplay_Always)
		bShowAssert = true;
	else if (m_Display == LTAssert::eDisplay_Never)
		bShowAssert = false;

	if (sFmt)
		_vsnprintf(s_szMessage, sizeof(s_szMessage), sFmt, *pArgs);
	else
		strncpy(s_szMessage, "", sizeof(s_szMessage) - 1);
	s_szMessage[sizeof(s_szMessage) - 1] = 0;
	s_bInAssert = true;

	if (bShowAssert)
		ShowCursor(TRUE);

	char szApp[MAX_PATH + 1];
	GetModuleFileName(GetModuleHandle(NULL), szApp, sizeof(szApp));
	_snprintf(s_szAssert, sizeof(s_szAssert), "Assertion Failure: %s\r\n\r\n%s\r\n\r\nApp: %s\r\nFile: %s\r\nLine: %i\r\nFunction: %s\r\n",
		sAssert, s_szMessage, szApp, sFilename, nLine, sFunction);
	s_szAssert[sizeof(s_szAssert) - 1] = 0;

	s_szStackTrace[0] = 0;
	if (bStackTrace)
		GetStackTrace(s_szStackTrace, sizeof(s_szStackTrace), 3, 512, NULL);

	int nResult = LT_ASSERT_RESULT_CONTINUE;
	if (bShowAssert)
	{
		CAssertDlg Dlg(g_hMainWnd);
		nResult = Dlg.DoModal(s_szAssert, s_szStackTrace);
		if (nResult != LT_ASSERT_RESULT_ABORT)
			ShowCursor(FALSE);
	}

	if (m_pfnCallback)
		m_pfnCallback(sAssert, sFilename, nLine, sFunction, s_szMessage, s_szStackTrace, nResult, m_pUserData);
	s_bInAssert = false;
	if (!bShowAssert)
		return LT_ASSERT_RESULT_IGNORE;
	return nResult;
}

void CAssertWin32Mgr::RegisterUnhandledExceptionHandler(unsigned int nDumpFlags, const char* pszEmail)
{
	g_nDumpFlags = nDumpFlags;
	strncpy(g_szEmail, pszEmail, sizeof(g_szEmail));
	SetUnhandledExceptionFilter(TopLevelExceptionFilter);
}

void CAssertWin32Mgr::SetDefaultUnhandledExceptionComment(const char* pszComment)
{
	strncpy(g_szComment, pszComment, sizeof(g_szComment));
}

CAssertWin32Mgr::CAssertWin32Mgr()
	: m_Display(LTAssert::eDisplay_Default), m_pfnCallback(NULL), m_pUserData(NULL)
{
}

void CAssertWin32Mgr::SetDisplayAssert(LTAssert::eDisplay display)
{
	m_Display = display;
}

LTAssert::eDisplay CAssertWin32Mgr::GetDisplayAssert()
{
	return m_Display;
}

void CAssertWin32Mgr::SetGlobalData(void* pData)
{
	g_hMainWnd = (HWND)pData;
}

void* CAssertWin32Mgr::GetGlobalData()
{
	return g_hMainWnd;
}

void CAssertWin32Mgr::RegisterCallback(PFNASSERTCALLBACK pfnCallback, void* pUserData)
{
	m_pfnCallback = pfnCallback;
	m_pUserData = pUserData;
}

void CAssertWin32Mgr::UnregisterCallback(PFNASSERTCALLBACK pfnCallback, void* pUserData)
{
	if (m_pfnCallback == pfnCallback && m_pUserData == pUserData)
	{
		m_pfnCallback = NULL;
		m_pUserData = NULL;
	}
}
