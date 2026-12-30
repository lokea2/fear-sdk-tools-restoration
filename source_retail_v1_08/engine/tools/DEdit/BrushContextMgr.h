// ----------------------------------------------------------------------- //
//
// MODULE  : BrushContextMgr.h
//
// PURPOSE : The list of all the contexts that a brush can be used in, and which
//           of them are currently active
//
// ----------------------------------------------------------------------- //

#ifndef __BRUSHCONTEXTMGR_H__
#define __BRUSHCONTEXTMGR_H__

#include <vector>

#include "editbrush.h"

class IBrushContext;

class CBrushContextMgr
{
public:

	// The value that is returned if a context can't be found
	enum { INVALID_CONTEXT = 0xFFFFFFFF };

	~CBrushContextMgr();

	// Provides access to the only brush context manager
	static CBrushContextMgr&	GetSingleton();

	// Access to the contexts
	uint32			GetNumContexts() const;
	const char*		GetContextName(uint32 nIndex) const;
	uint32			FindContext(const char* pszName) const;
	uint32			GetContextPriority(uint32 nIndex) const;

	// Determines if a context is active or not
	bool			IsContextActive(uint32 nIndex) const;
	void			ActivateContext(uint32 nIndex, bool bActivate);

	// Determines if the brush belongs to any of the active contexts
	BOOL			IsBrushActive(const CEditBrush* pBrush) const	{ return (pBrush->GetContexts() & m_nActiveContexts) != 0; }

	// Updates the flags of the contexts that the brush belongs to
	void			UpdateBrushContexts(CEditBrush* pBrush) const;

	// Sets up a new brush with the active context of the highest priority
	void			SetupNewBrush(CEditBrush* pBrush) const;

private:

	CBrushContextMgr();

	// Creates all the contexts
	void			CreateContexts();

	// Updates the flags of the active contexts
	void			UpdateActiveContexts();

	typedef std::vector<IBrushContext*>	TContextList;

	// All the contexts, sorted by priority
	TContextList	m_Contexts;

	// The flags of all the active contexts
	uint32			m_nActiveContexts;
};

#endif
