// polyclip.h: clips polygons that are given by their vertices
// (The name of the file is ours.)

#ifndef __POLYCLIP_H__
#define __POLYCLIP_H__

#include "ltvector.h"
#include "ltplane.h"
#include <vector>

// Clips a polygon to the front side of a plane. Returns if something was left.
inline bool ClipPoly(const LTPlane& Plane, const std::vector<LTVector>& InVerts, std::vector<LTVector>& OutVerts)
{
	OutVerts.resize(0);

	uint32 nNumVerts = InVerts.size();
	for(uint32 i = 0; i < nNumVerts; i++)
	{
		const LTVector& v1 = InVerts[i];
		const LTVector& v2 = InVerts[(i + 1) % nNumVerts];

		float fDist1 = Plane.DistTo(v1);
		float fDist2 = Plane.DistTo(v2);

		bool bIn1 = (fDist1 > 0.0f);
		bool bIn2 = (fDist2 > 0.0f);

		if(bIn1 && bIn2)
		{
			OutVerts.push_back(v1);
		}
		else if(bIn1)
		{
			OutVerts.push_back(v1);
			OutVerts.push_back(v1 + (v2 - v1) * fDist1 / (fDist1 - fDist2));
		}
		else if(bIn2)
		{
			OutVerts.push_back(v1 + (v2 - v1) * fDist1 / (fDist1 - fDist2));
		}
	}

	return OutVerts.size() > 3;
}

#endif  // __POLYCLIP_H__
