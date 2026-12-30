// The undo steps of categories and records. (Our names.)
#ifndef __GDBEDITUNDO_H__
#define __GDBEDITUNDO_H__

#include <string>
#include "UndoMgr.h"
#include "GDBEditRecord.h"
#include "GDBEditCategory.h"

// What was done
enum
{
	UNDO_MOVE		= 0,
	UNDO_CLONE		= 1,
	UNDO_REFERENCE	= 2,
	UNDO_INSERT		= 3,
	UNDO_DELETE		= 4,
	UNDO_RENAME		= 5
};

class CGDBEditUndoRecord : public CUndoRestorePoint
{
public:
	CGDBEditUndoRecord(CGDBEditRecord* pRecord, int nType);
	virtual bool	Restore(bool bRedo);
	virtual bool	Redo();
	virtual unsigned int	GetMemoryUsage() { return sizeof(CGDBEditUndoRecord); }
	virtual bool	References(const void* pObject) { return (pObject == m_pRecord) ? true : false; }
	virtual void	Release() { delete this; }
	virtual ~CGDBEditUndoRecord()
	{
		if (m_nType == UNDO_DELETE && m_bRedo)
			m_pRecord->Term();
		m_pRecord->Release();
	}

protected:
	bool	RestoreClone(bool bRedo);
	bool	RestoreReference(bool bRedo);
	bool	RestoreInsert(bool bRedo);
	bool	RestoreDelete(bool bRedo);

	CGDBEditRecord*	m_pRecord;
	int		m_nType;
};

class CGDBEditUndoRecordMove : public CGDBEditUndoRecord
{
public:
	CGDBEditUndoRecordMove(CGDBEditRecord* pRecord, int nType, CGDBEditCategory* pParent);
	virtual ~CGDBEditUndoRecordMove()
	{
		if (m_pParent)
			m_pParent->Release();
	}
	virtual bool	Restore(bool bRedo);
	virtual bool	Redo();
	virtual unsigned int	GetMemoryUsage() { return sizeof(CGDBEditUndoRecord) + sizeof(*this); }
	virtual bool	References(const void* pObject) 
	{
		if (pObject == m_pParent)
			return true;
		return CGDBEditUndoRecord::References(pObject);
	}

private:
	CGDBEditCategory*	m_pParent;	// the other place
};

class CGDBEditUndoRecordRename : public CGDBEditUndoRecord
{
public:
	CGDBEditUndoRecordRename(CGDBEditRecord* pRecord, int nType, const wchar_t* szName);
	virtual bool	Restore(bool bRedo);
	virtual bool	Redo();
	virtual unsigned int	GetMemoryUsage() { return sizeof(CGDBEditUndoRecord) + sizeof(*this); }

private:
	bool	RestoreName(bool bRedo);

	std::wstring	m_sName;	// the other name
};

class CGDBEditUndoCategory : public CUndoRestorePoint
{
public:
	CGDBEditUndoCategory(CGDBEditCategory* pCategory, int nType);
	virtual bool	Restore(bool bRedo);
	virtual bool	Redo();
	virtual unsigned int	GetMemoryUsage() { return sizeof(CGDBEditUndoCategory); }
	virtual bool	References(const void* pObject) { return (pObject == m_pCategory) ? true : false; }
	virtual void	Release() { delete this; }
	virtual ~CGDBEditUndoCategory()
	{
		m_pCategory->Release();
	}

protected:
	bool	RestoreClone(bool bRedo);
	bool	RestoreReference(bool bRedo);
	bool	RestoreInsert(bool bRedo);
	bool	RestoreDelete(bool bRedo);

	CGDBEditCategory*	m_pCategory;
	int		m_nType;
};

class CGDBEditUndoCategoryMove : public CGDBEditUndoCategory
{
public:
	CGDBEditUndoCategoryMove(CGDBEditCategory* pCategory, int nType, CGDBEditCategory* pParent);
	virtual ~CGDBEditUndoCategoryMove()
	{
		if (m_pParent)
			m_pParent->Release();
	}
	virtual bool	Restore(bool bRedo);
	virtual bool	Redo();
	virtual unsigned int	GetMemoryUsage() { return sizeof(CGDBEditUndoCategory) + sizeof(*this); }
	virtual bool	References(const void* pObject) 
	{
		if (pObject == m_pParent)
			return true;
		return CGDBEditUndoCategory::References(pObject);
	}

private:
	CGDBEditCategory*	m_pParent;	// the other place
};

class CGDBEditUndoCategoryRename : public CGDBEditUndoCategory
{
public:
	CGDBEditUndoCategoryRename(CGDBEditCategory* pCategory, int nType, const wchar_t* szName);
	virtual bool	Restore(bool bRedo);
	virtual bool	Redo();
	virtual unsigned int	GetMemoryUsage() { return sizeof(CGDBEditUndoCategory) + sizeof(*this); }

private:
	bool	RestoreName(bool bRedo);

	std::wstring	m_sName;	// the other name
};

#endif
