//------------------------------------------------------------------
//
//	FILE	  : FindWorldModel.h
//
//	PURPOSE	  : Finds the world models and the brushes that belong
//				to them (FEAR layout, recovered from WorldPacker.dll)
//
//------------------------------------------------------------------

#ifndef __FINDWORLDMODEL_H__
#define __FINDWORLDMODEL_H__

	#include <vector>
	#include <string>
	#include "classbind.h"
	#include "PhysicsShapeTypes.h"

	class CEditBrush;
	class CPropList;
	class CEditRegion;
	class CWorldNode;

	#define MAX_WORLD_NAME_LEN			64

	// World info flag values used by FEAR's world model definitions
	#define WMDEF_PHYSICSBSP			1
	#define WMDEF_WORLDMODEL			2

	// A brush along with the transform that takes it into the space of its world model
	struct SWorldModelBrush
	{
		SWorldModelBrush() :
			m_pBrush(NULL),
			m_tTransform(LTVector(0.0f, 0.0f, 0.0f), LTRotation(0.0f, 0.0f, 0.0f, 1.0f))
		{
		}

		SWorldModelBrush(CEditBrush* pBrush, const LTRigidTransform& tTransform) :
			m_pBrush(pBrush),
			m_tTransform(tTransform)
		{
		}

		CEditBrush*				m_pBrush;
		LTRigidTransform		m_tTransform;
	};

	typedef std::vector<SWorldModelBrush> TWorldModelBrushList;

	class CWorldModelDef
	{
	public:
								CWorldModelDef();
		uint32					CalcNumPolies();






	public:

		TWorldModelBrushList	m_Brushes;			// 0x00
		uint32					m_WorldInfoFlags;	// 0x10 (WMDEF_ values)
		char					m_WorldName[MAX_WORLD_NAME_LEN]; // 0x14
		LTRigidTransform		m_tTransform;		// 0x54
		CWorldNode*				m_pSourceNode;		// 0x70
		SPhysicsShapeList		m_PhysicsShapeList;	// 0x74

	};

	// Maps the name of a world model object to the index of its definition
	class CWMToPreWorld
	{
	public:
		CWMToPreWorld() :
			m_nWorldModel((uint32)-1)
		{
		}

		std::string				m_sName;			// 0x00
		uint32					m_nWorldModel;		// 0x1C
	};

	bool FindWorldModels(CEditRegion *pRegion, HCLASSMODULE hClassModule, CMoArray<CWorldModelDef*> &worldModels, CMoArray<CWMToPreWorld*> &WMToPreWorld);
	uint32 GetBrushType(CEditBrush *pBrush);

#endif  // __FINDWORLDMODEL_H__
