// @flags /O2 /GL-
// Havok (third-party physics library): three pointers to 16-bit vertex ids,
// put in ascending order of the ids they point at.
#include "hkgeomhull.h"

template <typename T>
static inline void swap_values(T &a, T &b)
{
	T t = a;
	a = b;
	b = t;
}

// @retail 0x100667b0
void hkGeomConvexHullBuilder::PlaneAndPoints::sort()
{
	if (m_v0->m_vertex > m_v1->m_vertex)
	{
		swap_values(m_v0, m_v1);
	}
	if (m_v1->m_vertex > m_v2->m_vertex)
	{
		swap_values(m_v1, m_v2);
	}
	if (m_v0->m_vertex > m_v1->m_vertex)
	{
		swap_values(m_v0, m_v1);
	}
}
