#ifndef __MODELALLOCATIONS_H__
#define __MODELALLOCATIONS_H__

class ModelAllocations;
class ILTOutConverter;

#ifndef __MODEL_H__
#include "model.h"
#endif



// --------------------------------------------------------------------------
// ModelAllocations
// Utility class that counts the size of a model.
// (The engine needs to know how big a model is going to be.)
// --------------------------------------------------------------------------
	class ModelAllocations
	{
	public:

					ModelAllocations();

		// Zero out all counts.
		void		Clear();

		// Count everything in the model.  The packed sizes come from the exporter.
		bool		InitFromModel(Model *pModel, uint32 nSubPieces, uint32 nStringTableSize,
						uint32 nAnimKeys, uint32 nAnimData);

		// Save the counts.
		void		Save(ILTOutConverter &str);

	public:

		uint32		m_nKeyFrames;			// Number of keyframes.
		uint32		m_nParentAnims;			// Number of animations (that come from us).
		uint32		m_nNodes;				// Number of nodes.
		uint32		m_nPieces;				// Number of pieces.
		uint32		m_nChildModels;			// Number of child models (including the self child model).
		uint32		m_nLODs;				// Number of LODs.
		uint32		m_nSockets;				// Number of sockets.
		uint32		m_nWeightSets;			// Number of (valid) weight sets.
		uint32		m_nAnimKeys;			// Number of distinct packed animation keys.
		uint32		m_nStringTableSize;		// Size of the string table.
		uint32		m_nPhysicsWeightSets;	// Number of physics weight sets.
		uint32		m_nPhysicsNodes;		// Number of nodes with physics shapes.
		uint32		m_nSubPieces;			// Number of packed sub pieces.

		// Number of physics constraints of each type.
		uint32		m_nBallAndSocketConstraints;
		uint32		m_nStiffSpringConstraints;
		uint32		m_nHingeConstraints;
		uint32		m_nLimitedHingeConstraints;
		uint32		m_nRagdollConstraints;
		uint32		m_nWheelConstraints;
		uint32		m_nPrismaticConstraints;

		uint32		m_nAnimData;			// Size of the packed animation data.
	};


#endif



