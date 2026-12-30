#include "stdafx.h"
#include "StringEdit.h"
#include "StringEditDoc.h"
#include "StringEditWizards.h"
#include "MFCUtil.h"
#include "resourceextensions.h"
#include "sys/win/mpstrconv.h"

// Helper names reconstructed.
static IStringEditImporter* CreateTextImporter()
{
	return new CStringEditImportText;
}

struct SRegisterTextImporter
{
	SRegisterTextImporter()
	{
		CStringEditImportMgr::RegisterImporter(
			L"txt\0prn\0csv\0", L"Text Files (*.txt;*.prn;*.csv)|*.txt; *.prn; *.csv|", CreateTextImporter);
	}
};

static SRegisterTextImporter g_RegisterTextImporter;

// One template for both character sizes (ImportFile is exact only with it)
template<class T>
int CStringEditImportText::ReadLine(T*& pLine)
{
	pLine = (T*)m_pCurr;
	for(;;)
	{
		if(m_pCurr > m_pBuffer + m_nSize)
			break;

		switch(*(T*)m_pCurr)
		{
		case WEOF:
			*(T*)m_pCurr = 0;
			m_pCurr += sizeof(T);
			return -1;
		case '\r':
			*(T*)m_pCurr = 0;
			if(*((T*)m_pCurr + 1) == '\n')
				m_pCurr += sizeof(T);
			break;
		case '\n':
			*(T*)m_pCurr = 0;
			break;
		default:
			m_pCurr += sizeof(T);
			continue;
		}
		m_pCurr += sizeof(T);
		return 1;
	}

	m_pBuffer[m_nSize] = 0;
	m_pBuffer[m_nSize + 1] = 0;
	return 0;
}

int CStringEditImportText::SplitLine(wchar_t* pLine, wchar_t nDelimiter)
{
	std::wstring sLine(pLine);
	int nFields = 1;
	uint32 nLength = LTStrLen(pLine);
	for(uint32 nChar = 0; nChar < nLength; ++nChar)
	{
		if(pLine[nChar] == nDelimiter)
		{
			pLine[nChar] = 0;
			++nFields;
		}
	}
	return nFields;
}

int CStringEditImportText::SplitLine(char* pLine, char nDelimiter)
{
	int nFields = 1;
	uint32 nLength = LTStrLen(pLine);
	bool bQuoted = false;
	for(uint32 nChar = 0; nChar < nLength; ++nChar)
	{
		char nValue = pLine[nChar];
		if(nValue == '"')
			bQuoted = !bQuoted;
		if(!bQuoted && nValue == nDelimiter)
		{
			pLine[nChar] = 0;
			++nFields;
		}
	}
	return nFields;
}

static void Unquote(CString& sValue)
{
	const wchar_t* wszValue = sValue;
	uint32 nLength = LTStrLen(wszValue);
	if(nLength >= 2 && sValue.GetAt(0) == L'"' && sValue.GetAt(nLength - 1) == L'"')
	{
		sValue.Delete(nLength - 1);
		sValue.Delete(0);
	}
	sValue.Replace(L"\"\"", L"\"");
}

bool CStringEditImportText::ReadColumns(wchar_t nDelimiter)
{
	wchar_t* pBuffer = (wchar_t*)m_pBuffer;
	bool bEnd = false;
	CString sHeader;
	uint32 nLength = m_nSize / sizeof(wchar_t);
	for(uint32 nChar = 1; nChar < nLength && !bEnd; ++nChar)
	{
		switch(pBuffer[nChar])
		{
		case '\n':
		case '\r':
		case WEOF:
			bEnd = true;
			break;
		default:
			sHeader += pBuffer[nChar];
			break;
		}
	}

	wchar_t szTokens[2] = { nDelimiter, 0 };
	bool bFoundID = false;
	m_Columns.clear();

	CString sColumn;
	int nStart = 0;
	sColumn = sHeader.Tokenize(szTokens, nStart);
	while(sColumn.Compare(L"") != 0)
	{
		if(LTStrIEquals((const wchar_t*)sColumn, L"String ID"))
			bFoundID = true;
		else
			m_Columns.push_back(SImportColumn(sColumn));
		sColumn = sHeader.Tokenize(szTokens, nStart);
	}

	if(!bFoundID)
		return false;

	return true;
}

bool CStringEditImportText::ReadColumns(char nDelimiter)
{
	char* pBuffer = m_pBuffer;
	bool bEnd = false;
	CStringA sHeader;
	uint32 nLength = m_nSize;
	for(uint32 nChar = 0; nChar < nLength && !bEnd; ++nChar)
	{
		switch(pBuffer[nChar])
		{
		case '\n':
		case '\r':
		case WEOF:
			bEnd = true;
			break;
		default:
			sHeader += pBuffer[nChar];
			break;
		}
	}

	char szTokens[2] = { nDelimiter, 0 };
	bool bFoundID = false;
	m_Columns.clear();

	CStringA sColumn;
	int nStart = 0;
	sColumn = sHeader.Tokenize(szTokens, nStart);
	while(sColumn.Compare("") != 0)
	{
		if(LTStrIEquals((const char*)sColumn, "String ID"))
			bFoundID = true;
		else
			m_Columns.push_back(SImportColumn(MPA2W(sColumn)));
		sColumn = sHeader.Tokenize(szTokens, nStart);
	}

	if(!bFoundID)
		return false;

	return true;
}

bool CStringEditImportText::ImportFile(CStringEditDoc* pDoc, const wchar_t* szFile, EStringEditTransfer eMode)
{
#line 78
	LTASSERT(pDoc, "CStringEditImportText::ImportFile");
	LTASSERT(szFile, "CStringEditImportText::ImportFile");
	if(!pDoc || !szFile)
		return false;

	m_pDoc = pDoc;
	const wchar_t* wszExtension = NULL;
	int32 nExtension = CResExtUtil::GetExtensionIndex(szFile);
	if(nExtension != -1)
		wszExtension = szFile + nExtension;

	HANDLE hFile = CreateFileW(szFile, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if(hFile == INVALID_HANDLE_VALUE)
	{
		CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR, 157, 156, szFile);
		return false;
	}
	m_nSize = GetFileSize(hFile, NULL);
	m_pBuffer = new char[m_nSize + sizeof(wchar_t)];
	if(!m_pBuffer)
	{
		CloseHandle(hFile);
		CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR, 159, 158, m_nSize);
		return false;
	}
	DWORD nRead;
	if(!ReadFile(hFile, m_pBuffer, m_nSize, &nRead, NULL))
	{
		CloseHandle(hFile);
		CMFCUtil::MessageBox(AfxGetMainWnd(), MB_ICONERROR, 161, 160, m_nSize, szFile);
		return false;
	}
	CloseHandle(hFile);

	uint32 nDelimiter = L'\t';
	EEncoding eEncoding;
	if((m_nSize > sizeof(wchar_t)) && (*(wchar_t*)m_pBuffer == 0xFEFF))
		eEncoding = eUTF16LE;
	else if((m_nSize > sizeof(wchar_t)) && (*(wchar_t*)m_pBuffer == 0xFFFE))
		eEncoding = eUTF16BE;
	else
		eEncoding = eANSI;

	if(wszExtension && LTStrIEquals(wszExtension, L"csv"))
		nDelimiter = L',';

	CImportTextFilePage1 Page1(this);
	CImportTextFilePage2 Page2(this);
	Page1.m_eEncoding = eEncoding;
	Page1.m_nDelimiter = nDelimiter;
	CImportStringEditWizard Wizard(139, AfxGetMainWnd());
	Wizard.AddPage(&Page1);
	Wizard.AddPage(&Page2);
	if(Wizard.DoModal(pDoc) == IDCANCEL)
		return false;

	theApp.PumpMessages();
	for(uint32 nColumn = 0; nColumn < m_Columns.size(); ++nColumn)
	{
		m_Columns[nColumn].m_nColumn = m_pDoc->GetColumnIndex(m_Columns[nColumn].m_sName.c_str(), NULL, NULL, NULL);
		if(Page2.GetSelection()[nColumn])
		{
			pDoc->SetColumnCompile(m_Columns[nColumn].m_nColumn);
			if(eMode == eTransferInteractive)
				pDoc->SetColumnModified(m_Columns[nColumn].m_nColumn);
		}
	}

	CString sValue;
	switch(Page1.m_eEncoding)
	{
	case eANSI:
	{
		m_pCurr = m_pBuffer;
		CString sID;
		char* pLine;
		if(ReadLine(pLine) > 0 && ReadLine(pLine) > 0)
		{
			do
			{
				int nFields = SplitLine(pLine, (char)Page1.m_nDelimiter);
				for(int nField = 0; nField < LTMIN(nFields, (int)(Page2.GetSelection().size() + 1)); ++nField)
				{
					if(nField == 0)
					{
						sID = MPA2W(pLine);
						Unquote(sID);
					}
					else if(Page2.GetSelection()[nField - 1])
					{
						sValue = MPA2W(pLine);
						Unquote(sValue);
						sValue.Replace(L"\\n", L"\n");
						m_pDoc->AddStringValue(sID, m_Columns[nField - 1].m_nColumn, sValue);
					}
					pLine += LTStrLen(pLine) + 1;
				}
			}
			while(ReadLine(pLine) > 0);
		}
	}
		break;

	case eUTF16LE:
	{
		m_pCurr = m_pBuffer + sizeof(wchar_t);
		CString sID;
		wchar_t* pLine;
		if(ReadLine(pLine) > 0 && ReadLine(pLine) > 0)
		{
			do
			{
				int nFields = SplitLine(pLine, Page1.m_nDelimiter);
				for(int nField = 0; nField < LTMIN(nFields, (int)(Page2.GetSelection().size() + 1)); ++nField)
				{
					if(nField == 0)
					{
						sID = pLine;
						Unquote(sID);
					}
					else if(Page2.GetSelection()[nField - 1])
					{
						sValue = pLine;
						Unquote(sValue);
						sValue.Replace(L"\\n", L"\n");
						m_pDoc->AddStringValue(sID, m_Columns[nField - 1].m_nColumn, sValue);
					}
					pLine += LTStrLen(pLine) + 1;
				}
			}
			while(ReadLine(pLine) > 0);
		}
	}
		break;
	}

	delete [] m_pBuffer;
	return true;
}
