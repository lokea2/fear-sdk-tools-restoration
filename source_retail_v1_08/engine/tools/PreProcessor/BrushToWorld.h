//------------------------------------------------------------------
//
//	FILE	  : BrushToWorld.h
//
//	PURPOSE	  : Defines the class that converts a brush list (CEditRegion)
//              to a nonintersecting polygon list (CPreWorld).
//
//	CREATED	  : February 5, 1997
//
//	COPYRIGHT : Microsoft 1996 All Rights Reserved
//
//------------------------------------------------------------------

#ifndef __BRUSH_TO_WORLD_H__
	#define __BRUSH_TO_WORLD_H__


	// ----------------------------------------------------------------------- //
	// Includes....
	// ----------------------------------------------------------------------- //

	#include "editpoly.h"
	#include "editregion.h"	
	#include "preworld.h"
	#include "FindWorldModel.h"
	#include <map>


	// ----------------------------------------------------------------------- //
	// Functions.
	// ----------------------------------------------------------------------- //

struct SNormalKey
{
	explicit SNormalKey(const LTVector& vNormal)
	{
		m_Components[0] = LTCLAMP((int32)(vNormal.x * 500.0f + 0.5f), -500, 500);
		m_Components[1] = LTCLAMP((int32)(vNormal.y * 500.0f + 0.5f), -500, 500);
		m_Components[2] = LTCLAMP((int32)(vNormal.z * 500.0f + 0.5f), -500, 500);
	}

	bool operator<(const SNormalKey& rhs) const
	{
		for (uint32 i = 0; i < 3; ++i)
		{
			if (m_Components[i] != rhs.m_Components[i])
				return m_Components[i] < rhs.m_Components[i];
		}
		return false;
	}

	int32 m_Components[3];
};

typedef std::map<SNormalKey, CPrePlane*> TPhysicalNormalMap;

class COcclusionGroupTable
{
public:
	COcclusionGroupTable() : m_nGroups(0) {}
	~COcclusionGroupTable() { m_nGroups = 0; }
	bool Load(HCLASSMODULE hClassModule);
	uint32 FindGroup(const char* pName) const;

private:
	struct SOcclusionGroup
	{
		char m_Name[100];
		int32 m_ID;
		uint32 m_Color;
		char m_Description[100];
	};

	SOcclusionGroup m_Groups[256];
	uint32 m_nGroups;
};

bool BrushToWorld(const TWorldModelBrushList& brushes, CPreWorld* pWorld,
                  TPhysicalNormalMap& normals, const COcclusionGroupTable& occlusionGroups);


#endif  // __BRUSH_TO_WORLD_H__
