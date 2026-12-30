#ifndef __BRUSHHULL_H__
#define __BRUSHHULL_H__

#include "editvert.h"
#include "ltvector.h"
#include "boundingbox.h"

class CEditBrush;
class CEditPoly;
class ILTOutConverter;

class CBrushHull
{
public:
	CBrushHull();
	CBrushHull(const CBrushHull& other);
	CBrushHull& operator=(const CBrushHull& other);
	~CBrushHull();

	void	BuildFromBrush( CEditBrush* pBrush );
	void	Write( ILTOutConverter* pOut );
	uint32 GetNumHullVerts() const { return m_nHullVerts; }

private:
	void Copy(const CBrushHull& other);
	void BuildHull(CEditBrush* pBrush);
	bool FindSharedEdge(CEditPoly* pFirst, CEditPoly* pSecond, uint32& nStart, uint32& nEnd);

	CMoArray<CEditVert>	m_Verts;
	float				m_fHeight;
	uint32				m_nHullVerts;
	CBoundingBox		m_Bounds;
	uint32				m_anHullVerts[32];
};

#endif
