//------------------------------------------------------------------
// LineBuffer.h
//
// Collects the lines so that they can be drawn with one call
//------------------------------------------------------------------
#ifndef __LINEBUFFER_H__
#define __LINEBUFFER_H__

#include "d3dvertex.h"

class CLineBuffer
{
public:

	CLineBuffer()
	{
		InitMembers();
	}



	~CLineBuffer()
	{
		Free();
	}

	//allocates the memory for the lines
	bool Init(uint32 nMaxLines)
	{
		Free();

		m_pVerts = new CLineVertex[nMaxLines * 2];
		if(!m_pVerts)
			return false;

		m_nMaxLines = nMaxLines;
		return true;
	}

	void Free()
	{
		delete [] m_pVerts;
		m_pVerts = NULL;
		m_nNumLines = 0;
		m_nMaxLines = 0;
	}

	//removes all the lines
	void		Clear()						{ m_nNumLines = 0; }

	bool		IsFull() const				{ return m_nNumLines >= m_nMaxLines; }
	uint32		GetNumLines() const			{ return m_nNumLines; }

	CLineVertex*	GetVerts()				{ return m_pVerts; }
	//adds a line, the buffer must not be full
	void AddLine(const LTVector& vStart, const LTVector& vEnd, uint32 nColor)
	{
		ASSERT(!IsFull());

		CLineVertex* pVert = &m_pVerts[m_nNumLines * 2];
		pVert->m_vPos = vStart;
		pVert->m_nColor = nColor;
		pVert++;
		pVert->m_vPos = vEnd;
		pVert->m_nColor = nColor;

		m_nNumLines++;
	}

private:

	void InitMembers()
	{
		m_pVerts = NULL;
		m_nNumLines = 0;
		m_nMaxLines = 0;
	}

	uint32			m_nNumLines;
	uint32			m_nMaxLines;
	CLineVertex*	m_pVerts;
};

#endif
