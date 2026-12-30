
#ifndef __NODE_H__
#define __NODE_H__


	#include "prepoly.h"

	// Special node indices.
	#define NODE_IN		((CNode*)-1)
	#define NODE_OUT	((CNode*)-2)

	class CNode : public CGLLNode
	{
		public:

			CNode() : m_pPoly(NULL)
			{
				m_Sides[0] = NULL;
				m_Sides[1] = NULL;
				m_bPostRemove = 0;
			}

			const CPrePlane *GetPlane() const { return m_pPoly ? m_pPoly->GetPlane() : NULL; }
			const PVector &Normal() const { ASSERT(GetPlane()); return m_pPoly->Normal(); }
			PReal Dist() const { ASSERT(GetPlane()); return m_pPoly->Dist(); }

			void			ClearPolyPostRemove();
			void			ClearNodePostRemove();

			// Used while saving.
			uint32			m_Index;

			uint8			m_bPostRemove;

			CPrePoly		*m_pPoly;

			CNode			*m_Sides[2];

	};

	typedef CGLinkedList<CNode*>	CNodeList;
	typedef CNode*					NODEREF;

	inline BOOL IsValidNode(NODEREF node) {return !!node && node!=NODE_IN && node!=NODE_OUT;}


#endif  // __NODE_H__

