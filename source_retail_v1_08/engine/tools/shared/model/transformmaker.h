
#ifndef __TRANSFORMMAKER_H__
#define __TRANSFORMMAKER_H__


    #ifndef __LTBASEDEFS_H__
	#include "ltbasedefs.h"
    #endif

    #ifndef __ILTMODEL_H__
	#include "iltmodel.h"
    #endif

    #ifndef __MODEL_H__
	#include "model.h"
    #endif


	class TransformMaker
	{
	public:

						TransformMaker()
						{
							m_pStartMat = LTNULL;
							m_pOutput = LTNULL;
							m_nAnims = 0;
						}

		// Copies m_Anims, m_nAnims, and sets m_pStartMat to GVPStruct::m_BaseTransform.
		void			SetupFromGVPStruct(GVPStruct *pStruct);

		bool			IsValid();
		void			CopyTimes(TransformMaker &other);

		bool			SetupTransforms();

		bool			SetupMovementEncoding();


	// Set all these up before calling SetupTransforms or GetNodeTransform.
	public:

		// All the animations.
		AnimTimeRef		m_Anims[MAX_GVP_ANIMS];
		uint32			m_nAnims;

		LTMatrix		*m_pStartMat;	// If null, then identity is used.
		LTMatrix		*m_pOutput;		// Output list.. if null, then Model::m_Transforms is used.
		
	// Used internally.
	protected:

		bool			SetupCall();

		void			GetPreviousKey(uint32 iAnim, uint32 iNode, uint32 iFrame, LTVector &outVec, LTRotation &outQuat);
		void			GetCurrentKey(uint32 iAnim, uint32 iNode, uint32 iFrame, LTVector &outVec, LTRotation &outQuat);

		void			InitTransform(uint32 iAnim, uint32 iNode, LTRotation &outQuat, LTVector &outVec);
		void			InitTransformAdditive(uint32 iAnim, uint32 iNode, LTRotation &outQuat, LTVector &outVec);
		void			BlendTransform(uint32 iAnim, uint32 iNode, LTRotation &outQuat, LTVector &outVec);

		template <bool bVisitChildren>
		void			Recurse(uint32 iNode, LTMatrix *pParentT);

	protected:

		Model			*m_pModel;
		LTMatrix		m_mIdent;
		WeightSet		*m_pWeightSets[MAX_GVP_ANIMS];
		ModelAnim		*m_pPreviousAnims[MAX_GVP_ANIMS];
		const CNodeMap	*m_pPreviousNodeMaps[MAX_GVP_ANIMS];
		ModelAnim		*m_pCurrentAnims[MAX_GVP_ANIMS];
		const CNodeMap	*m_pCurrentNodeMaps[MAX_GVP_ANIMS];
	};


#endif
