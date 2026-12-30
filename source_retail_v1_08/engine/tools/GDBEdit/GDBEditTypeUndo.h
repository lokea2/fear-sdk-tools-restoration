// The undo step of a changed value. (Our names.)
#ifndef __GDBEDITTYPEUNDO_H__
#define __GDBEDITTYPEUNDO_H__

#include <string>
#include "UndoMgr.h"

class CGDBEditType;

class CGDBEditUndoValue : public CUndoRestorePoint
{
public:
	CGDBEditUndoValue(CGDBEditType* pType, const wchar_t* szValue, uint32 nValue);
	~CGDBEditUndoValue();

	virtual bool	Restore(bool bKeepValue);
	virtual bool	Redo();
	virtual uint32	GetMemoryUsage() { return sizeof(*this) + m_sValue.capacity() * sizeof(wchar_t); }
	virtual bool	References(const void* pObject) { return (pObject == m_pType) ? true : false; }
	virtual void	Release() { delete this; }

private:
	CGDBEditType*	m_pType;
	uint32			m_nValue;
	std::wstring	m_sValue;
	bool			m_bAdded;	// the value did not exist before
};

#endif
