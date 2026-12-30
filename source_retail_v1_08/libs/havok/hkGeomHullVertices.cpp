// @flags /O2 /GL-
// Havok (third-party physics library): the vertex passes of the convex hull
// builder.
#include "hkgeomhull.h"
#include "hklocalarray.h"

// @retail 0x100657b0: the bounding box of the vertices (left untouched when
// there are none)
void hkGeomConvexHullBuilder::getAabb(const hkArray<hkVector4> &vertices, hkAabb &aabb)
{
	if (vertices.getSize() <= 0)
	{
		return;
	}
	aabb.m_min = vertices[0];
	aabb.m_max = vertices[0];
	for (int i = 0; i < vertices.getSize(); i++)
	{
		for (int k = 0; k < 3; k++)
		{
			aabb.m_min(k) = hkMath::min2(aabb.m_min(k), vertices[i](k));
			aabb.m_max(k) = hkMath::max2(aabb.m_max(k), vertices[i](k));
		}
	}
}

// @retail 0x100658d0: moves the vertices into a unit box around the origin;
// offset is the box centre and scale its extent
void hkGeomConvexHullBuilder::convertToUnitCube(hkArray<hkVector4> &vertices, hkVector4 &scale, hkVector4 &offset)
{
	hkAabb aabb;
	getAabb(vertices, aabb);
	offset.setAdd4(aabb.m_max, aabb.m_min);
	for (int k = 0; k < 4; k++)
	{
		offset(k) *= 0.5f;
	}
	scale.setSub4(aabb.m_max, aabb.m_min);

	hkMatrix3 scaling;
	scaling.setDiagonal(
		scale(0) > HK_REAL_EPSILON ? 1.0f / scale(0) : 1.0f,
		scale(1) > HK_REAL_EPSILON ? 1.0f / scale(1) : 1.0f,
		scale(2) > HK_REAL_EPSILON ? 1.0f / scale(2) : 1.0f);
	for (int i = 0; i < vertices.getSize(); i++)
	{
		hkVector4 row;
		row.setSub4(vertices[i], offset);
		hkMatrix3 m;
		m.setRows(row, hkVector4Zero, hkVector4Zero);
		m.mul(scaling);
		m.getRow(0, vertices[i]);
	}
}

// @retail 0x10066800: drops each vertex that lies within the tolerance of a
// vertex already kept, and the run of vertices after it that do too; the
// vertices are sorted by x, so the search stops 0.01 below the vertex's x
void hkGeomConvexHullBuilder::weldXsortedVertices(hkReal toleranceSquared, hkArray<hkVector4> &vertices, int &numVerticesOut)
{
	hkVector4 *src = vertices.m_data;
	hkVector4 *dst = vertices.m_data;
	for (int i = vertices.getSize() - 1; i >= 0; src++, i--)
	{
		hkVector4 *match = 0;
		for (hkVector4 *k = dst - 1; k >= vertices.m_data; k--)
		{
			if ((*k)(0) < (*src)(0) - 0.01f)
			{
				break;
			}
			hkVector4 d;
			d.setSub4(*k, *src);
			if (d.lengthSquared3() < toleranceSquared)
			{
				match = k;
				break;
			}
		}
		if (match)
		{
			for (int j = i - 1; j >= 0; j--)
			{
				hkVector4 d;
				d.setSub4(*match, src[1]);
				if (!(d.lengthSquared3() < toleranceSquared))
				{
					break;
				}
				src++;
				i--;
			}
		}
		else
		{
			*dst++ = *src;
		}
	}
	numVerticesOut = int(dst - vertices.m_data);
	vertices.setSize(numVerticesOut);
}

// @retail 0x10066bf0: drops the vertices marked (a nonzero w) by the last pass
void hkGeomConvexHullBuilder::removeFlaggedVertices(hkArray<hkVector4> &vertices)
{
	const hkVector4 *src = vertices.m_data;
	hkVector4 *dst = vertices.m_data;
	for (int i = vertices.getSize() - 1; i >= 0; src++, i--)
	{
		if ((*src)(3) == 0.0f)
		{
			*dst++ = *src;
		}
	}
	vertices.setSize(dst - vertices.m_data);
}

// @retail 0x10065b00: undoes convertToUnitCube, through the SDK's matrix
// form of a per-axis scale
void hkGeomConvexHullBuilder::convertFromUnitCube(hkArray<hkVector4> &vertices, const hkVector4 &scale, const hkVector4 &offset)
{
	hkMatrix3 scaling;
	scaling.setDiagonal(scale(0), scale(1), scale(2));
	for (int i = 0; i < vertices.getSize(); i++)
	{
		hkMatrix3 m;
		m.setRows(vertices[i], hkVector4Zero, hkVector4Zero);
		m.mul(scaling);
		m.getRow(0, vertices[i]);
		vertices[i].add4(offset);
	}
}

// @retail 0x10068550: keeps only the vertices the hull's edges use, and
// renumbers the edges to match
void hkGeomConvexHullBuilder::removeUnusedVertices(hkGeomHull &hull, hkArray<hkVector4> &vertices)
{
	// the vertices the hull still uses are marked in their w
	int i;
	for (i = 0; i < hull.m_edges.getSize(); i++)
	{
		vertices[hull.m_edges[i].m_vertex](3) = 2.0f;
	}

	{
		hkLocalArray<int> remap(vertices.getSize());
		int numKept = 0;
		for (i = 0; i < vertices.getSize(); i++)
		{
			hkVector4 &test = vertices[i];
			if (test(3) == 2.0f)
			{
				vertices[numKept] = test;
				remap[i] = numKept;
				numKept++;
			}
			else
			{
				remap[i] = -1;
			}
		}
		vertices.setSize(numKept);

		for (i = 0; i < hull.m_edges.getSize(); i++)
		{
			hull.m_edges[i].m_vertex = (unsigned short)remap[hull.m_edges[i].m_vertex];
		}
	}
	for (i = 0; i < hull.m_edges.getSize(); i++)
	{
		vertices[hull.m_edges[i].m_vertex](3) = 0.0f;
	}
}
