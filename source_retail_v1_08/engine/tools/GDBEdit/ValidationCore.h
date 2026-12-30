// The check of the database and what it has found. (The asserts call the pointers pCore and pVCore; the other names and
// the names of the files are ours.)
#ifndef __VALIDATIONCORE_H__
#define __VALIDATIONCORE_H__

#include <string>
#include <vector>

#include "GDBEditType.h"

struct SValidationResult
{
	SValidationResult() : m_pAttrib(NULL) {}
	SValidationResult(int nSeverity, const wchar_t* szError, const wchar_t* szDescription, CGDBEditType* pAttrib, int nValue);
	SValidationResult(const SValidationResult& src);
	~SValidationResult() { if (m_pAttrib) m_pAttrib->Release(); }
	SValidationResult& operator=(const SValidationResult& src);

	int				m_nSeverity;	// 0: warning, 1: critical
	std::wstring	m_sError;
	std::wstring	m_sDescription;
	int				m_nValue;
	CGDBEditType*	m_pAttrib;
};

class CValidationCore
{
public:
	CValidationCore() : m_nErrors(0), m_nWarnings(0) {}

	void	Clear()		// our name
	{
		m_Results.resize(0);
		m_nWarnings = m_nErrors = 0;
	}
	bool	IsEmpty() const;
	bool	Validate(int nBuild);
	bool	Save(const wchar_t* pszFile);
	void	AddResult(int nSeverity, const wchar_t* szError, const wchar_t* szDescription, CGDBEditType* pAttrib, int nValue)
	{
		m_Results.push_back(SValidationResult(nSeverity, szError, szDescription, pAttrib, nValue));
		switch (nSeverity)
		{
		case 0:
			++m_nWarnings;
			break;
		case 1:
			++m_nErrors;
			break;
		}
	}

	std::vector<SValidationResult>	m_Results;
	unsigned int					m_nErrors;
	unsigned int					m_nWarnings;
	int								m_nBuild;
};

#endif
