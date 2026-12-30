#include "stdafx.h"
#include "PathEdit.h"

IMPLEMENT_DYNAMIC(CPathEdit, CEdit)

CPathEdit::CPathEdit()
{
	NONCLIENTMETRICS Metrics = { 0 };
	Metrics.cbSize = sizeof(Metrics);
	SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof(Metrics), &Metrics, 0);
	m_Font.CreateFontIndirect(&Metrics.lfStatusFont);
}

CPathEdit::~CPathEdit()
{
}

BEGIN_MESSAGE_MAP(CPathEdit, CEdit)
END_MESSAGE_MAP()
