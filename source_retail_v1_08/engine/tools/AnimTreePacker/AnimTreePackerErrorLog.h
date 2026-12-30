// The error log of the packer. (Names reconstructed.)
#ifndef __ANIMTREEPACKERERRORLOG_H__
#define __ANIMTREEPACKERERRORLOG_H__

struct ANIM_PATTERN;

class CAnimTreePackerErrorLog
{
public:
	CAnimTreePackerErrorLog();
	~CAnimTreePackerErrorLog() { Term(); }

	void Init(const char* szDirectory);
	void Term();

	void Error(const char* szError);
	void AmbiguousMatches(const ANIM_PATTERN* pPattern, const std::vector<ANIM_PATTERN*>& lstDiscarded);

	bool HasErrors() const { return m_bError; }

private:
	void Open();

	const char*	m_szDirectory;
	FILE*		m_pFile;
	bool		m_bError;
};

extern CAnimTreePackerErrorLog* g_pErrorLog;

#endif
