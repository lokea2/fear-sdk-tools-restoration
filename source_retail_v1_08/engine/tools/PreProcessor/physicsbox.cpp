#include "bdefs.h"

void CalcPhysicsBoxDimensions(const LTVector& vHalfExtents, float fInflation,
                              LTVector& vCoreHalfExtents, float& fBoxInflation)
{
	vCoreHalfExtents = vHalfExtents;
	vCoreHalfExtents.Max(0.5f);

	const float fMaxInflation = LTMIN(vCoreHalfExtents.x - 2.5f,
		LTMIN(vCoreHalfExtents.y - 2.5f, vCoreHalfExtents.z - 2.5f));
	fBoxInflation = LTCLAMP(fInflation, 0.0f, fMaxInflation);
	vCoreHalfExtents -= LTVector(fBoxInflation, fBoxInflation, fBoxInflation);
}
