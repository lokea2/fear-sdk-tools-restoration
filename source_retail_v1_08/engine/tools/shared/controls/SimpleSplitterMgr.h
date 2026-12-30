//------------------------------------------------------------------
// SimpleSplitterMgr.h
//
// Several windows in a row, separated by splitters, that keep their share of the size
//
// Restored from SimpleSplitterA.lib of the FEAR SDK (engine/sdk/lib/win), which WorldEdit links. The names of
// the files, classes, functions, parameters, locals and of SPLITRETURN are the original ones (from the symbols
// and the debug build of the library); the names of the members, of the styles and of the messages are ours,
// the types are in a PDB that was not shipped.
//------------------------------------------------------------------
#ifndef __SIMPLESPLITTERMGR_H__
#define __SIMPLESPLITTERMGR_H__

#include <list>

class CSimpleSplitter;

// A window of the row and the splitter before it
struct SimpleSplitterData
{
	SimpleSplitterData(CWnd* pWnd, CSimpleSplitter* pSplitter, float fPercent, bool bHorz) :
		m_pWnd(pWnd), m_pSplitter(pSplitter), m_bHorz(bHorz), m_fPercent(fPercent) {}

	bool operator==(const CWnd* x) const	{ return m_pWnd == x; }

	CWnd*				m_pWnd;
	CSimpleSplitter*	m_pSplitter;	// the one before the window
	bool				m_bHorz;
	float				m_fPercent;
};

typedef std::list<SimpleSplitterData>		SIMPLESPLITTERDATALIST;
typedef SIMPLESPLITTERDATALIST::iterator	ITRSIMPLESPLITTERDATA;

class CSimpleSplitterMgr
{
public:
	CSimpleSplitterMgr();
	~CSimpleSplitterMgr();

	bool	Insert(CSimpleSplitter* pSplitter);
	bool	Remove(CSimpleSplitter* pSplitter);
	bool	Remove(CWnd* pWnd);

	// Moves the windows, NULL for the client area of the parent
	void	RecalcLayout(CRect* pRect = NULL);

	// Reads the shares from the positions of the windows
	void	Update();

	void	SaveSplitterState(CWinApp* pWinApp, LPCTSTR szSection, LPCTSTR szEntry);
	void	LoadSplitterState(CWinApp* pWinApp, LPCTSTR szSection, LPCTSTR szEntry);

protected:
	void	Normalize();

	SIMPLESPLITTERDATALIST	m_SplitterDataList;
	CRect					m_rcArea;
};

#endif
