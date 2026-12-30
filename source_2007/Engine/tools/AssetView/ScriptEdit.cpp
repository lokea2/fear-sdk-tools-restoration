// ScriptEdit.cpp : implementation file
//

#include "stdafx.h"
#include "ScriptEdit.h"

IMPLEMENT_DYNAMIC(CScriptEdit, CEdit)

BEGIN_MESSAGE_MAP(CScriptEdit, CEdit)
	ON_WM_KEYDOWN()
END_MESSAGE_MAP()

CScriptEdit::CScriptEdit()
{
}

CScriptEdit::~CScriptEdit()
{
}

void CScriptEdit::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	//the dialog would take the key
	if(nChar != VK_TAB)
		CEdit::OnKeyDown(nChar, nRepCnt, nFlags);
	else
		ReplaceSel("\t");
}
