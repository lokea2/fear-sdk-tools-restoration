// ----------------------------------------------------------------------- //
//
// MODULE  : BrushContext.h
//
// PURPOSE : A context that a brush is used in, such as visibility or AI. The
//           contexts are used to filter the brushes that are displayed, and to
//           setup the brushes that are created while a context is active.
//
// ----------------------------------------------------------------------- //

#ifndef __BRUSHCONTEXT_H__
#define __BRUSHCONTEXT_H__

#include <string>

class CEditBrush;

// The flags of the contexts. A brush stores the flags of the contexts that it belongs to
enum EBrushContext
{
	eBrushContext_All				= (1 << 0),
	eBrushContext_Visibility		= (1 << 1),
	eBrushContext_Solid				= (1 << 2),
	eBrushContext_Visualization		= (1 << 3),
	eBrushContext_AINavMesh			= (1 << 4),
	eBrushContext_AINavMeshCarver	= (1 << 5),
	eBrushContext_StreamingRegion	= (1 << 6),
	eBrushContext_Default			= (1 << 7)
};

class IBrushContext
{
public:

	IBrushContext(const char* pszName, uint32 nPriority, bool bActive, uint32 nFlag) :
		m_sName(pszName),
		m_nPriority(nPriority),
		m_bActive(bActive),
		m_nFlag(nFlag)
	{
	}

	virtual ~IBrushContext()	{}

	// Determines if the brush belongs to this context. nContexts are the flags of the contexts with a
	// higher priority that the brush belongs to
	virtual bool	IsInContext(const CEditBrush* pBrush, uint32 nContexts) const = 0;

	// Sets up a new brush for this context, returns false if the next active context should do it
	virtual bool	SetupBrush(CEditBrush* pBrush) const	{ return false; }

	const char*		GetName() const		{ return m_sName.c_str(); }

	// The name that is displayed to the user
	std::string		m_sName;

	// The contexts with the highest priority are checked first
	uint32			m_nPriority;

	// Whether or not the brushes of the context are displayed
	bool			m_bActive;

	// One of EBrushContext
	uint32			m_nFlag;
};

#define DECLARE_BRUSHCONTEXT(cls)											\
	class cls : public IBrushContext										\
	{																		\
	public:																	\
		cls();																\
		bool	IsInContext(const CEditBrush* pBrush, uint32 nContexts) const;	\
		bool	SetupBrush(CEditBrush* pBrush) const;						\
	};

DECLARE_BRUSHCONTEXT(CBrushContext_All);
DECLARE_BRUSHCONTEXT(CBrushContext_Visibility);
DECLARE_BRUSHCONTEXT(CBrushContext_Solid);
DECLARE_BRUSHCONTEXT(CBrushContext_Visualization);
DECLARE_BRUSHCONTEXT(CBrushContext_AINavMesh);
DECLARE_BRUSHCONTEXT(CBrushContext_AINavMeshCarver);
DECLARE_BRUSHCONTEXT(CBrushContext_StreamingRegion);
DECLARE_BRUSHCONTEXT(CBrushContext_Default);

#undef DECLARE_BRUSHCONTEXT

#endif
