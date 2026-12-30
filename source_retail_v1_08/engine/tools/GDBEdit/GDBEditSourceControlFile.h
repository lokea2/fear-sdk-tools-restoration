// A file that is not part of the tree of the database but is saved and checked out with it. (File, class and members are our
// names.)
#ifndef __GDBEDITSOURCECONTROLFILE_H__
#define __GDBEDITSOURCECONTROLFILE_H__

#include <string>

class CGDBEditSourceControlFile
{
public:
	enum
	{
		STATUS_MANAGED		= 1,
		STATUS_CHECKED_OUT	= 2,
		STATUS_AVAILABLE	= 8
	};

	CGDBEditSourceControlFile() : m_bModified(false), m_nFileTime(0) {}

	virtual bool	IsModified() { return m_bModified; }
	virtual void	SetModified(bool bModified);
	virtual bool	Load() { return true; }
	virtual bool	Save() { return true; }
	virtual uint32	GetStatus();
	virtual bool	Add();
	virtual bool	CheckIn();
	virtual bool	CheckOut();
	virtual bool	UndoCheckOut();
	virtual bool	SaveAndCheckIn();
	virtual bool	UndoIfCheckedOut();
	virtual bool	Refresh();
	virtual bool	GetName(std::wstring& sName) { sName.resize(0); return true; }
	virtual bool	GetFileName(std::wstring& sFileName) { sFileName.resize(0); return true; }
	virtual bool	GetTypeName(std::wstring& sType) { sType.resize(0); return true; }

	bool			GetFileTime(uint32* pTime);

public:
	bool	m_bModified;
	uint32	m_nFileTime;
};

// Hears of each such file (our name)
typedef bool (*GDBEditSourceControlFileFn)(CGDBEditSourceControlFile* pFile, void* pUser);

#endif
