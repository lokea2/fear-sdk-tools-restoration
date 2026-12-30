// physicsshapeutil.cpp : size limits applied to the physics shapes before they
// are packed. Retail places these two helpers in their own object file after
// the shared string table code, so the packers call them out of line.
// The file name is not known.

#include "ltbasetypes.h"
#include "ltmath.h"
#include "modelphysics.h"

float ClampPhysicsRadius(float fRadius)
{
	if (fRadius < 0.5f)
		return 0.5f;
	return fRadius;
}

void AdjustPhysicsBox(const LTVector& vHalfDims, float fRadius, LTVector& vCoreHalfDims, float& fCoreRadius)
{
	vCoreHalfDims = vHalfDims;
	vCoreHalfDims.Init(LTMAX(vCoreHalfDims.x, 0.5f),
		LTMAX(vCoreHalfDims.y, 0.5f), LTMAX(vCoreHalfDims.z, 0.5f));
	const float fInset = 2.5f;
	const float fMaxRadius = LTMIN(vCoreHalfDims.x - fInset,
		LTMIN(vCoreHalfDims.y - fInset, vCoreHalfDims.z - fInset));
	fCoreRadius = LTCLAMP(fRadius, 0.0f, fMaxRadius);
	vCoreHalfDims -= LTVector(fCoreRadius, fCoreRadius, fCoreRadius);
}
