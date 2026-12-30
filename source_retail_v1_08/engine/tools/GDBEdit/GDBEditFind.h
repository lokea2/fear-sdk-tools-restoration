#ifndef __GDBEDITFIND_H__
#define __GDBEDITFIND_H__

#include "GDBEditAttrib.h"

// Names reconstructed from the find interface's virtual table.
class IGDBEditFind
{
public:
	virtual ~IGDBEditFind() {}
	virtual CWnd* CreateView(CWnd* pParent) = 0;
	virtual void DestroyView() = 0;
	virtual CWnd* GetView() = 0;
	virtual bool IsSelectable() { return true; }	// false: not in the list of the find dialog
	virtual const GUID& GetGUID() = 0;
	virtual bool Find(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser) = 0;
	virtual bool FindAll(IGDBEditFind* pFind, GDBEditFindValueFn pFn, CGDBEditAttrib* pAttrib, void* pUser);
	virtual bool Replace(CGDBEditAttrib* pAttrib, int nValue) = 0;
	virtual const wchar_t* GetName() = 0;
	virtual bool ReadFindValue() { return true; }
	virtual void EnableFindValue() {}
	virtual bool ReadReplaceValue() { return true; }
	virtual void EnableReplaceValue() {}
};

// One registered find class (struct and member names are ours). Two classes are the same if their GUIDs are.
struct SGDBEditFindEntry
{
	SGDBEditFindEntry(IGDBEditFind* pFind) : m_pFind(pFind) {}
	bool operator==(IGDBEditFind* pFind) const { return m_pFind->GetGUID() == pFind->GetGUID(); }

	IGDBEditFind*	m_pFind;
};

class CGDBEditFindMgr
{
public:
	static void RegisterClass(IGDBEditFind* pClass);
	static IGDBEditFind* GetClass(unsigned int idxClass);
	static unsigned int GetClassCount() { return (unsigned int)FindList().size(); }
private:
	typedef std::vector<SGDBEditFindEntry> TFindList;
	static TFindList& FindList();
};

// Holds the find class of one type and registers it. The original has the same object for every
// type; that it is a template, and its name, are ours.
template <class TFind>
struct TGDBEditFindRegister
{
	TGDBEditFindRegister() { CGDBEditFindMgr::RegisterClass(&m_Find); }
	TFind m_Find;
};

// Shared control layout. Class and member names are reconstructed.
class CGDBEditFindControlDlg : public CDialog
{
protected:
	CGDBEditFindControlDlg(UINT nTemplate, CWnd* pParent) : CDialog(nTemplate, pParent) {}
	void ResizeControl(CWnd* pControl, int nWidth, int nHeight);
};

#endif
