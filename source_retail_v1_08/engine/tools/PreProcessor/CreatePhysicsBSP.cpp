#include "bdefs.h"
#include "BrushToWorld.h"
#include "Processing.h"

bool CreatePhysicsBSP(CEditRegion*, CWorldModelDef* pModel, CPreWorld* pWorld,
                      bool bMainWorld, TPhysicalNormalMap& normals, COcclusionGroupTable* pGroups)
{
	if (bMainWorld)
		ActivateSubTask("Converting Brushes");
	if (!BrushToWorld(pModel->m_Brushes, pWorld, normals, *pGroups))
		return false;

	if (bMainWorld)
		ActivateSubTask("Physics BSP");
	if (!MakeBsp(pWorld))
	{
		ReportError("Failed to create BSP for world model: %s. Make sure that there are some non-render only brushes beneath this world model.",
		            pWorld->m_WorldName);
		return false;
	}

	LTVector vMax, vMin;
	pWorld->GetBoundingBox(&vMin, &vMax);
	pWorld->m_WorldTranslation = (vMin + vMax) * 0.5f;
	return true;
}
