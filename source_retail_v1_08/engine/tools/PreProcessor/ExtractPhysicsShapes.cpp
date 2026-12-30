#include "bdefs.h"
#include "editregion.h"
#include "FindWorldModel.h"
#include "PrefabRef.h"

static void ReadPhysicsShapeProperties(SPhysicsShapeList& shapes, CWorldNode* pNode,
                                       bool bMainWorld)
{
	if (bMainWorld)
	{
		shapes.m_eShape = ePhysicsShapeMesh;
		shapes.m_fMass = 1.0f;
		shapes.m_fDensity = 1.1f;
		return;
	}

	float fMass = 1.0f;
	EPhysicsShape eShape = ePhysicsShapeNone;
	float fDensity = 1.1f;
	if (pNode)
	{
		CPropList* pProps = pNode->GetPropertyList();
		if (pProps)
		{
			CBaseProp* pProp = pProps->GetPropA("MassKg");
			if (pProp && pProp->GetType() == LT_PT_REAL)
				fMass = static_cast<CRealProp*>(pProp)->m_Value;

			pProp = pProps->GetPropA("DensityG");
			if (pProp && pProp->GetType() == LT_PT_REAL)
				fDensity = static_cast<CRealProp*>(pProp)->m_Value;

			pProp = pProps->GetPropA("PhysicsShape");
			if (pProp && pProp->GetType() == LT_PT_STRING)
			{
				const char* pszShape = static_cast<CStringProp*>(pProp)->GetString();
				if (LTStrIEquals(pszShape, "Mesh"))
					eShape = ePhysicsShapeMesh;
				else if (LTStrIEquals(pszShape, "Hull"))
					eShape = ePhysicsShapeHull;
				else if (LTStrIEquals(pszShape, "Sphere"))
					eShape = ePhysicsShapeSphere;
				else if (LTStrIEquals(pszShape, "OBB"))
					eShape = ePhysicsShapeOBB;
			}

			if (fMass < 0.1f)
				fMass = 0.1f;
		}
	}

	shapes.m_eShape = eShape;
	shapes.m_fMass = fMass;
	shapes.m_fDensity = fDensity;
}

// The physics data has already been extracted from these editor objects.
void RemovePhysicsShapeObjects(CMoArray<CBaseEditObj*>& objects)
{
	for (uint32 i = 0; i < objects.GetSize(); )
	{
		CBaseEditObj* pObject = objects[i];
		if (pObject->GetType() == Node_Object)
		{
			const char* pszType = pObject->GetClassName();
			if (!LTStrICmp(pszType, "PhysicsShapeSphere") ||
			    !LTStrICmp(pszType, "PhysicsShapeOBB") ||
			    !LTStrICmp(pszType, "PhysicsShapeCapsule"))
			{
				delete objects.Get(i);
				objects.Remove(i);
				continue;
			}
		}
		++i;
	}
}

static bool ConvertShape(CWorldNode* pNode, const LTRigidTransform& tParent,
                         SPhysicsShapeList& shapes)
{
	SPrePhysicsShape shape;
	const LTVector vAngles = pNode->GetOr();
	LTRotation rRotation(vAngles.x, vAngles.y, vAngles.z);
	const LTRigidTransform tNode(pNode->GetPos(), rRotation);
	shape.m_tTransform = tParent * tNode;

	shape.m_fMass = 1.0f;
	shape.m_fDensity = 1.1f;
	CPropList* pProps = pNode->GetPropertyList();

	CBaseProp* pProp = pProps->GetPropA("MassKg");
	if (pProp && pProp->GetType() == LT_PT_REAL)
		shape.m_fMass = static_cast<CRealProp*>(pProp)->m_Value;

	pProp = pProps->GetPropA("DensityG");
	if (pProp && pProp->GetType() == LT_PT_REAL)
		shape.m_fDensity = static_cast<CRealProp*>(pProp)->m_Value;

	const char* pszType = pNode->GetClassName();
	if (!LTStrICmp(pszType, "PhysicsShapeSphere"))
	{
		shape.m_eShape = eExplicitSphere;
		shape.m_vDimensions.Init(100.0f, 0.0f, 0.0f);
		pProp = pProps->GetPropA("Radius");
		if (pProp && pProp->GetType() == LT_PT_REAL)
			shape.m_vDimensions.x = static_cast<CRealProp*>(pProp)->m_Value;
	}
	else if (!LTStrICmp(pszType, "PhysicsShapeOBB"))
	{
		shape.m_eShape = eExplicitOBB;
		shape.m_vDimensions.Init(100.0f, 100.0f, 100.0f);
		pProp = pProps->GetPropA("Dims");
		if (pProp && pProp->GetType() == LT_PT_VECTOR)
			shape.m_vDimensions = static_cast<CVectorProp*>(pProp)->m_Vector;
	}
	else if (!LTStrICmp(pszType, "PhysicsShapeCapsule"))
	{
		shape.m_eShape = eExplicitCapsule;
		shape.m_vDimensions.Init(100.0f, 100.0f, 0.0f);
		pProp = pProps->GetPropA("Radius");
		if (pProp && pProp->GetType() == LT_PT_REAL)
			shape.m_vDimensions.x = static_cast<CRealProp*>(pProp)->m_Value;
		pProp = pProps->GetPropA("Length");
		if (pProp && pProp->GetType() == LT_PT_REAL)
			shape.m_vDimensions.y = static_cast<CRealProp*>(pProp)->m_Value;
	}
	else
	{
#line 94 "c:\\proj\\fear\\source_retail_v1_08\\engine\\tools\\PreProcessor\\ExtractPhysicsShapes.cpp"
		LTERROR("Error: Physics shape validation does not match conversion");
		return false;
	}

	shapes.m_ShapeList.push_back(shape);
	return true;
}

static bool ExtractNodePhysicsShapes(const LTRigidTransform& tParent, CWorldNode* pNode,
                                     SPhysicsShapeList& shapes)
{
	if (pNode->GetType() == Node_Object &&
	    (!LTStrICmp(pNode->GetClassName(), "PhysicsShapeSphere") ||
	     !LTStrICmp(pNode->GetClassName(), "PhysicsShapeOBB") ||
	     !LTStrICmp(pNode->GetClassName(), "PhysicsShapeCapsule")))
	{
		if (!ConvertShape(pNode, tParent, shapes))
			return false;
	}
	else if (pNode->GetType() == Node_Object)
	{
		return true;
	}
	else if (pNode->GetType() == Node_PrefabRef)
	{
		const CWorldNode* pPrefabRoot = static_cast<CPrefabRef*>(pNode)->GetPrefabTree();
		if (!pPrefabRoot)
			return true;
		const LTVector vAngles = pNode->GetOr();
		LTRotation rRotation(vAngles.x, vAngles.y, vAngles.z);
		const LTRigidTransform tNode(pNode->GetPos(), rRotation);
		const LTRigidTransform tPrefab = tParent * tNode;
		return ExtractNodePhysicsShapes(tPrefab, const_cast<CWorldNode*>(pPrefabRoot), shapes);
	}

	GPOS pos = pNode->m_Children.GetHeadPosition();
	while (pos)
	{
		if (!ExtractNodePhysicsShapes(tParent, pNode->m_Children.GetNext(pos), shapes))
			return false;
	}
	return true;
}

bool ExtractPhysicsShapes(CEditRegion* pRegion, CMoArray<CWorldModelDef*>& models)
{
	for (uint32 i = 0; i < models.GetSize(); ++i)
	{
		CWorldModelDef* pModel = models[i];
		const bool bMainWorld = (pModel->m_WorldInfoFlags & WMDEF_PHYSICSBSP) != 0;
		SPhysicsShapeList& shapes = pModel->m_PhysicsShapeList;
		ReadPhysicsShapeProperties(shapes, pModel->m_pSourceNode, bMainWorld);

		CWorldNode* pRoot = pModel->m_pSourceNode;
		if (!pRoot)
			pRoot = pRegion->GetRootNode();

		const LTRigidTransform tWorldToModel(pModel->m_tTransform.GetInverse());
		GPOS pos = pRoot->m_Children.GetHeadPosition();
		while (pos)
		{
			if (!ExtractNodePhysicsShapes(tWorldToModel, pRoot->m_Children.GetNext(pos),
			                             shapes))
				return false;
		}
	}
	return true;
}
