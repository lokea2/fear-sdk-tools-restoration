

#ifndef __MODEL_H__
#define __MODEL_H__
#pragma warning (disable:4786)

    #ifndef __BDEFS_H__
    #include "bdefs.h"
    #endif

    #ifndef __QUATERNION_H__
    #include "ltrotation.h"
    #endif

    #ifndef __LTANIMTRACKER_H__
    #include "ltanimtracker.h"
    #endif

    #ifndef __LTTRANSFORM_H__
    #include "lttransform.h"
    #endif

    #ifndef __MODELALLOCATIONS_H__
    #include "modelallocations.h"
    #endif

    #ifndef __MODELPHYSICS_H__
    #include "modelphysics.h"
    #endif

    #include "iltoutconverter.h"

	// stl goodies.
	#include <map>
	#include <string>
	#include <vector>   

	// How the vertex weighting works:
	// M = skeleton transform for the given frame
	// r = vertex->skeleton relation for this vertex (vertex->skeleton)
	// v = original (global) vertex position for this vertex
	// w = envelope weight for this vertex (vertex->skeleton)
	// offset = ((M * r) - v) * w
	// offset = (w*(M * r) - w*v)
	// a = w * r  (for each vertex)...
	// b = w * v
	// offset = M * a - b
	// The full equation, with 3 bones
	// n = v + (M1 * a1 - b1) + (M2 * a2 - b2) + (M3 * a3 - b3)
	// s = v - b1 - b2 - b3
	// n = s + M1*a1 + M2*a2 + M3*a3



	//------------------------------------------------------------------ //
	// Defines.
	//------------------------------------------------------------------ //

	#define PIECELOD_BASE			0

	#define MAX_GVP_ANIMS			4

	#define MAX_PIECENAME_LEN		32
	#define MAX_SOCKETNAME_LEN		16
	#define MAX_WEIGHTSETNAME_LEN	16

	#define MAX_PIECE_TEXTURES		4

	#define MODEL_FILE_VERSION		33

	// Model node types.
	#define MNODE_REMOVABLE		(1<<0)	// This node can be removed.
	#define MNODE_ROTATIONONLY	(1<<1)	// Only use rotation info from animation data.

	// Key types.
	#define KEYTYPE_POSITION	0
	#define KEYTYPE_CALLBACK	1

	#define VC_NOTUSED	((uint32)0xFFFFFFFF)
	#define SN_NOTUSED	((uint32)0xFFFFFFFF)

	#define NODEPARENT_NONE		0xFFFFFFFF
	
	#define MODELFLAG_TOUCHED	(1<<0)	// Used by client.
	#define MODELHEADER_SIZE	8
	
	// ------------------------------------------------------------------------
	// oriented bounding box def.
	// ------------------------------------------------------------------------
	struct SOBB  {
		LTVector m_Pos ;
		LTVector m_Size ; // m_Dim ; 
		LTRotation m_Orientation;

		// defaults
		SOBB():m_Pos(0.0f,0.0f,0.0f), m_Size(1.0f,1.0f,1.0f){ m_Orientation.Init();}
		// copy contstr
		SOBB(const SOBB &o ):m_Pos(o.m_Pos),m_Size(o.m_Size), m_Orientation(o.m_Orientation){}

	};

	class ModelNode;
	class ModelAnim;
	class AnimKeyFrame;
	class CAnimationKey;
	class CNodeMap;
	class Model;
	class ModelLoadRequest;
	class SharedTexture;
	class TransformMaker;
	class ModelPiece;
	class PieceLOD ;
	class CDIModelPieceLOD;
	template<class TChar> class CStringTableHashCompare;
	template<class TChar, class THashCompare> class CStringTableTemplate;
	typedef CStringTableTemplate<char, CStringTableHashCompare<char> > TModelStringTable;
	struct LTB_Header;
	
	typedef unsigned char KeyType;
	typedef void (*KeyCallback)(void *pTracker, AnimKeyFrame *pFrame);


	// pRequest is a load request with everything setup except m_pFile.
	// The filename specified only has to be looked for in the same directory that the parent model is in.
	// ppModel is what you should fill in with the model you loaded.
	// Returns LT_OK if the model loaded ok.
	// Returns LT_NOCHANGE if it didn't load the model but it's not a fatal error.
	// Any other return signals an error and means to stop loading.  It will return the given error.
	typedef LTRESULT (*LoadChildFn)(ModelLoadRequest *pRequest, Model **pModel);

	// Default implementation.. just returns LT_NOCHANGE.
	LTRESULT DefaultLoadChildFn(ModelLoadRequest *pRequest, Model **pModel);

	
	// ------------------------------------------------------------------------
	// GVPStruct 
	// render/animation set up structure. Sets up what is sent down to renderer.
	// ------------------------------------------------------------------------
	class GVPStruct
	{
	public:
					GVPStruct()
					{
						m_Vertices = NULL;
						m_VertexStride = 0;
						Mat_Identity(&m_BaseTransform);
						m_nAnims = 1;
						m_iLOD = PIECELOD_BASE;
					}

		
		// What frame we're asking for.
		AnimTimeRef	m_Anims[MAX_GVP_ANIMS];
		uint32		m_nAnims;

		// Here is where the vertices go.  There must be room in here for all the vertices in the model.
		// The vertices are output in order of the m_FlatNodeList nodes (preorder traversal).
		// m_DestVertices points at the first LTVector.  m_VertexStride tells how many
		// bytes are in between each vertex.
		void		*m_Vertices;
		uint32		m_VertexStride;

		// Global transform applied to all verts.
		LTMatrix		m_BaseTransform;

		// What LOD to get the vertex positions for.
		uint32		m_iLOD;
		float		m_CurrentLODDist ;
	};


	// ------------------------------------------------------------------------
	// TVert
	// Output vertex of AlternateGetVertexPositions (position, normal, uv, color).
	// ------------------------------------------------------------------------
	class TVert
	{
	public:
		LTVector		m_vPos;
		LTVector		m_vNormal;
		float			m_UV[2];
		LTVector		m_vColor;
	};


	// ------------------------------------------------------------------------
	// ModelLoadRequest
	// ------------------------------------------------------------------------
	class ModelLoadRequest
	{
	public:
		
							ModelLoadRequest()
							{
								m_pFilename = NULL;
								m_pFile = NULL;
								m_LoadChildFn = DefaultLoadChildFn;
								m_pLoadFnUserData = NULL;
								m_bLoadChildModels = TRUE;
								
								m_bTreesValid = TRUE;
								m_bSaveCountValid = TRUE;
								m_bAllChildrenLoaded = TRUE;
							}

		bool				IsValid() {return m_pFilename && m_pFile && m_LoadChildFn;}


	// Stuff to be set for Model::Load.
	public:
		
		// The file to load from..
		ILTStream				*m_pFile;
		
		// The model loader will call this when it wants a child model.
		LoadChildFn			m_LoadChildFn;
		void				*m_pLoadFnUserData;


	// Stuff automatically set for m_LoadChildFn.
	public:

		// When m_LoadChildFn is called, this is set to the filename it wants.
		char				*m_pFilename;

		// Don't touch this.  The model loader uses it so it doesn't recursively load children.
		bool				m_bLoadChildModels;


	// Return info.
	public:

		// If this is FALSE, there was an error loading a ChildInfo tree.  The model 
		// still loaded but at least one of the ChildInfos has an invalid tree (and can't
		// be used unless it is rebuilt with SetupChildNodes).
		bool				m_bTreesValid;

		// If this is FALSE, then one of the child models is out of date.
		bool				m_bSaveCountValid;

		// If this is FALSE, then one or more child models couldn't load.
		bool				m_bAllChildrenLoaded;
	};

	// ------------------------------------------------------------------------
	// ModelString
	// Cell or node in model string list
	// ------------------------------------------------------------------------
	struct ModelString_t
	{
		uint32					m_AllocSize;
		struct ModelString_t	*m_pNext;
		char					m_String[1];
	} ;
	// backwards compat
	typedef ModelString_t ModelString;

	// ------------------------------------------------------------------------
	//  ModelSphere
	// ------------------------------------------------------------------------
	struct ModelSphere_t
	{
		LTVector	m_Center;
		float	m_Radius;
	} ;
	// backwards compat
	typedef ModelSphere_t ModelSphere;

	// ------------------------------------------------------------------------
	// NewVertexWeight
	// xyz in iNode's local space + weight + matrix 
	// a vertex to matrix association. for doing skeletal deformation
	// ------------------------------------------------------------------------
	class NewVertexWeight
	{
	public:
				NewVertexWeight();
	public:
		float	m_Vec[4];
		uint32	m_iNode;
	};

	
	// ------------------------------------------------------------------------
	// ModelVert
	// Model Vertex. encompasses weight values base pos, and normal
	// ------------------------------------------------------------------------
	class ModelVert
	{
	public:
							ModelVert();

		NewVertexWeight*	AddWeight();


	public:

		NewVertexWeight	*m_Weights;
		uint16			m_nWeights;

		// Vertex position.
		LTVector			m_Vec;

		// The vertex normal.
		LTVector			m_Normal;
	};


	typedef struct UVPair_t
	{
		float tu, tv;
	} UVPair;


	class ModelTri
	{
	public:
		
		unsigned short	m_Indices[3];
	
		UVPair			m_UVs[3][2];
        LTVector        m_Normals[3];
        LTVector        m_Colors[3];
	};

	// ------------------------------------------------------------------------
	// NodeKeyFrame
	// data for AnimNode animation data 
	// ------------------------------------------------------------------------
	class NodeKeyFrame
	{
	public:
		NodeKeyFrame() {
			m_Translation.Init(0.0f,0.0f,0.0f);
			m_Quaternion.Init( 0.0f,0.0f,0.0f,1.0f);
		}

		void		operator=(const NodeKeyFrame &other)
		{
			m_Translation = other.m_Translation;
			m_Quaternion = other.m_Quaternion;
		}
		
		
		void		ConvertFromMatrix(LTMatrix &mat)
		{
			m_Quaternion.ConvertFromMatrix(mat);
			m_Translation.x = mat.m[0][3];
			m_Translation.y = mat.m[1][3];
			m_Translation.z = mat.m[2][3];
		}

		void		Identity()
		{
			m_Quaternion.Init();
			m_Translation.Init();
		}
			
		
		LTVector		m_Translation;
		LTRotation		m_Quaternion;
		uint32			m_Time ;
	};

	// ------------------------------------------------------------------------
	// AnimNode
	// represents a collection of positions/rotations in time associated with 
	// a model node.
	// ------------------------------------------------------------------------
	class AnimNode
	{
	friend class ModelAnim;

	public:

							AnimNode(ModelAnim *pAnim, AnimNode *pParent);
		virtual				~AnimNode();
		
		void				Term();
		void				Clear();

		uint32				NumChildren() {return m_Children.GetSize();}
		AnimNode*			GetChild(uint32 index) {return m_Children[index];}

		Model*				GetModel();

		// Used while precalculating lists..
		bool				FillAnimNodeList(uint32 &curNodeIndex);
		bool				SetNodePointers(ModelNode *pNode);

		uint32				NumKeyFrames();	


	// Clipboard functions.
	public:

		// (This creates the tree in the dest anim node and stores the specified keyframe in it).
		bool				CopyKeyFrame(uint32 iKeyFrame, AnimNode *pDest);

		// Adds pSrc's first keyframe after the specified frame.
		bool				PasteKeyFrame(AnimNode *pSrc, uint32 iBefore);

		// Removes the specified keyframe (and recurses).
		bool IsKeyFrameRedundant(uint32 iKeyFrame, uint32 iPrev, uint32 iNext,
			float fPercent, float fPositionTolerance, float fRotationTolerance);
		bool				RemoveKeyFrame(uint32 iKeyFrame);

		// Save	
		bool				Save(ILTOutConverter &file, uint32 compression_type, uint32& nAnimDataSize);

		// The target for a vertex animation is a model piece.
		void				SetVertexAnimTarget(int iPiece) { m_nVertexAnimTarget = static_cast<uint32>(iPiece) + 1; }

		// get the size of the vertex animation for this node. returns 0 if there
		// are none.
		int					GetVertexAnimMemSize() ; 
		// get all the vert anim size for anim hierarchy.
		int					GetTotalVertexAnimMemSize();
		
	// Overridables.	
	public:

		virtual ModelAnim*	GetAnim() {return m_pAnim;}
		virtual void		SetAnim(ModelAnim *pAnim);
		virtual AnimNode*	AllocateSameKind(ModelAnim *pAnim, AnimNode *pParent);

		
	public:
		
		// Points to its model node.
		ModelNode			*m_pNode;

		NodeKeyFrame *GetKeyFrame( uint32 time );		

		// Parent animnode.  Root has NULL.
		AnimNode			*m_pParentNode;

		// Number of children is m_pNode->m_nChildren.
		CMoArray<AnimNode*,NoCache>	m_Children;

		// private 
		// Number of keyframes is m_pAnim->m_nKeyFrames.
		CMoArray<NodeKeyFrame,NoCache>	m_KeyFrames;

	protected :
		// data pertaining to vertex anim

		// Zero means there is no target. Otherwise this stores the piece index plus one.
		uint32				m_nVertexAnimTarget;

	private:

		// For ModelAnim::m_DefaultRootNode.
							AnimNode();

		// Always must be valid.
		ModelAnim			*m_pAnim;
	};

	
	// ------------------------------------------------------------------------
	// AnimKeyFrame
	// time -> value pair 
	// value is call back and/or string associated with time.
	// ------------------------------------------------------------------------
	class AnimKeyFrame
	{
	public:
						AnimKeyFrame();
						AnimKeyFrame(const AnimKeyFrame &Other);
						~AnimKeyFrame();

		AnimKeyFrame&	operator=(const AnimKeyFrame &Other);

		bool			SetString(const char *pszString);
		const char*		GetString() const;
		
		uint32	m_Time;

		// A string of information about this key..
		char*			m_pString;
	};

	// ------------------------------------------------------------------------
	// CAnimationKey
	// Packed layout of one animation: the data size of its constant channels,
	// the data size of each keyframe and, per node, the offsets of the position
	// and rotation channels.
	// ------------------------------------------------------------------------
	class CAnimationNodeKey
	{
	public:
		uint16 m_nPosition;
		uint16 m_nRotation;
	};

	class CAnimationKey
	{
	public:
		bool operator==(const CAnimationKey& Other) const;

		uint32 m_nIndex;
		uint16 m_nConstantDataSize;
		uint16 m_nFrameDataSize;
		CMoArray<CAnimationNodeKey> m_NodeKeys;
	};

	// ------------------------------------------------------------------------
	// ModelAnim
	// Collection of animations associated with a model.
	// ------------------------------------------------------------------------
	class ModelAnim
	{
	friend class Model;
	public:
		enum ANIMCOMPRESSIONTYPE { 
			NONE=0, RELEVANT, RELEVANT_16, RELEVANT_ROT16_ONLY };

						ModelAnim(Model *pModel);
						~ModelAnim();

		void			Term();

		inline uint32	NumKeyframes()	{return m_KeyFrames.GetSize();}

		// Access the root node.
		AnimNode*		GetRootNode()					{return m_pRootNode;}
		void			SetRootNode(AnimNode *pNode);

		const char*		GetName()	{return m_Name.c_str();}
		void			SetName(const char *pName) {m_Name = pName;}

		Model*			GetModel() {return m_pModel;}

		uint32			NumKeyFrames() {return m_KeyFrames.GetSize();}
	
		bool			PrecalcNodeLists(bool bRebuild=TRUE);

		// Returns how long (in milliseconds) the animation is.
		uint32			GetAnimTime();
		float			CalculateVisibleRadius(bool bMovementEncoding);

		// Copy the animation
		bool			CopyAnim(ModelAnim *pSrc, const CNodeMap& NodeMap);
		bool			CopyAnimNode(AnimNode* pDest, const CNodeMap& NodeMap, ModelAnim* pSrc);

	// 'Clipboard' functions.
	public:

		// These can be used to move keyframes around.
		ModelAnim*	CopyKeyFrame(uint32 iKeyFrame);
		ModelAnim*	CutKeyFrame(uint32 iKeyFrame);
		bool			PasteKeyFrame(ModelAnim *pFrame, uint32 iBefore);

		// Remove the specified keyframe.  There must be at least 3 keyframes in the animation
		// for this to work.
		void RemoveRedundantKeyFrames(float fPositionTolerance, float fRotationTolerance);
		bool			RemoveKeyFrame(uint32 iKeyFrame);

		// Load/save.
		bool			Load(ILTStream &file);
		bool			Save(ILTOutConverter &file, uint32& nAnimDataSize);

		// Packed animation data written by the model packer.
		void			BuildPackedAnimationKey(CAnimationKey& Key, uint32 nCompressionType);
		bool			SavePackedAnimationInfo(ILTOutConverter& file, const CAnimationKey& AnimationKey,
							uint32 nCompressionType, uint32 nAnimationDataOffset, const TModelStringTable& StringTable);
		bool			SavePackedAnimationData(ILTOutConverter& file, const CAnimationKey& AnimationKey, uint32 nCompressionType);


	// Overridables.
	public:
		
		void			SetModel(Model *pModel);
		ModelAnim*		AllocateSameKind(Model *pModel);


		
	public:

		// Fast access to AnimNodes (indexed like the model's node list).
		AnimNode		**m_AnimNodes;

		CMoArray<AnimKeyFrame, NoCache>	m_KeyFrames;

		// Weight set ModelEdit uses while stacking anims.
		uint32			m_ModelEditWeightSet;

		// The time we interpolate into this animation
		uint32			m_InterpolationMS;

		LTVector		m_vDims;
		float			m_fVisRadius;
		LTVector		m_vRotation;
		LTVector		m_vTranslation;
		
	private:

		// Deletes the root node if it's not our default root node.
		void			DeleteRootNode();
		
	
	private:

		// Always must be valid.  Use SetModel() to change.
		Model			*m_pModel;
		
		std::string		m_Name;

		AnimNode		m_DefaultRootNode; // Default root node.
		AnimNode		*m_pRootNode;

	};


	// Used to represent position/rotation for some stuff.
	// basic node transform
	class ModelTransform
	{
	public:

		void		ConvertToMatrixNoScale(LTMatrix &mat)
		{
			m_Rot.ConvertToMatrix(mat);
			mat.SetTranslation(m_Pos);
		}
		
		void		ConvertFromMatrix(LTMatrix &mat)
		{
			m_Scale = mat.GetScale();			
			//mat.Scale(1.0f/m_Scale.x,1.0f/m_Scale.y,1.0f/m_Scale.z); 
			// check for zero scale, if so don't divide by zero ok?
			mat.Scale(
				(m_Scale.x?1.0f/m_Scale.x:0.0f),  
				(m_Scale.y?1.0f/m_Scale.y:0.0f),
				(m_Scale.z?1.0f/m_Scale.z:0.0f)
				); 
			m_Rot.ConvertFromMatrix(mat);
			mat.GetTranslation(m_Pos);
		}

		void ConvertFromMatrixNoScale(LTMatrix &mat)
		{
			m_Rot.ConvertFromMatrix(mat);
			mat.GetTranslation(m_Pos);
		}

		LTVector		m_Pos;
		LTVector		m_Scale ;
		LTRotation		m_Rot;
	};


	// Just a position/rotation.
	class CIRelation : public ModelTransform
	{
	public:

	};


	// A (skeletal) Model contains one ChildInfo for each child model it is bound to.
	// The ChildModel structure contains the mapping from the child's skeleton
	// to the parent's geometry along with the weights from the skeleton to the parent.
	// NOTE: the parent itself has one of these to itself because it is used for all
	//       skeletal animation.
	// For each node of the parent model, the index of the child model's node
	// with the same name (or -1 if the child model doesn't have that node).
	class CNodeMap
	{
	public:

						CNodeMap();
						~CNodeMap();

		bool			Init(Model *pParentModel, Model *pChildModel);
		void			Term() { delete [] m_pNodes; m_pNodes = LTNULL; m_nNumNodes = 0; }

		bool			IsNodeValid(uint32 nNodeIndex) const
		{
#line 554
			LTASSERT(nNodeIndex < m_nNumNodes, "Error: Invalid access into the node map");
			return m_pNodes[nNodeIndex] != SN_NOTUSED;
		}

		uint32			GetMappedNode(uint32 nNodeIndex) const
		{
#line 562
			LTASSERT(nNodeIndex < m_nNumNodes, "Error: Invalid access into the node map");
			return m_pNodes[nNodeIndex];
		}
#line 731

		uint32			m_nNumNodes;
		uint32			*m_pNodes;
	};

	class ChildInfo
	{
	public:

						ChildInfo();
						~ChildInfo();
		void			Term();

		bool			Load(ILTStream &file);
		bool			Save(ILTOutConverter &file);


	public:

		// Maps the parent's nodes to the child model's nodes.
		CNodeMap		m_NodeMap;

		// How far into the parent's m_Anims list this model's anims start.
		uint32			m_AnimOffset;

		std::string		m_sFilename;

		// The parent model.
		Model			*m_pParentModel;

		// The child model itself.  This will be NULL if the child model couldn't be loaded.
		Model			*m_pModel;

		bool			m_bEmbedded;
	};



	// The Model::m_Anims list contains these.
	class AnimInfo
	{
	public:
					AnimInfo();
		
		// Returns the model this animation comes from.
		// Returns NULL if something's wrong.
		Model*		GetAnimOwner();

		// Save the anim info (dims and the animation itself).
		bool		Load(ILTStream &file);
		bool		Save(ILTOutConverter &file, uint32& nAnimDataSize);

		// Returns TRUE if this animation comes from the parent model (ie: if it
		// can be edited in ModelEdit).
		bool		IsParentModel()	{return m_pChildInfo->m_pParentModel == m_pChildInfo->m_pModel;}

	public:
		
		ModelAnim		*m_pAnim;
		ChildInfo		*m_pChildInfo;
	};


	class ModelSocket
	{
	public:
					ModelSocket();
		
		const char*	GetName()	{return m_Name.c_str();}
		void		SetName(const char *pName) {m_Name = pName;}



	public:
		LTTransform	m_Transform;	// Relative to the node.
		uint32		m_iNode;	// Which node it's attached to.
		
		// Only used by modeledit..
		Model		*m_pAttachment;
		std::string	m_Name;
	};

	// ------------------------------------------------------------------------
	// ModelNode
	// hierarchical organization of model. coordinate system for model
	// ------------------------------------------------------------------------
	class ModelNode
	{
	friend class Model;
	
	public:
		enum EEVALSTATE	{ kEval, kDone, kIgnore };

						ModelNode(Model *pModel);
						~ModelNode();

		// Called when it's about to remove a vertex.. gives the exporter a chance to 
		// update its structures.
		void			ChangeVertexReferences(PieceLOD *pPiece, uint32 iFrom, uint32 iTo) {}

		void			Term();
		void			Clear();

		uint32			NumChildren()			{return m_Children.GetSize();}
		ModelNode*		GetChild(uint32 index)	{return m_Children[index];}

		uint32			GetNodeIndex()			{return m_NodeIndex;}
		uint32			GetParentNodeIndex()	{return m_iParentNode;}
		
		const char*		GetName()		{return m_Name.c_str();}
		void			SetName(const char *pName) {m_Name = pName;}

		Model*			GetModel() {return m_pModel;}

		// Scratch data for some of the algorithms.
		uint8			GetScratchData() const {return m_ScratchData;}

		// Calculates the number of nodes in this subtree (including this one).
		uint32			CalcNumNodes();


		// Fills in Model::m_FlatNodeList and sets its transform index.
		bool			FillNodeList(uint32 &curNodeIndex);

		// Sets m_iParentNode and recurses.
		void			SetParent_R(uint32 iNode);

		// Load/save.
		bool			Load(ILTStream &file);
		bool			Save(ILTOutConverter &file);
		bool			Save(ILTOutConverter &file, const TModelStringTable &StringTable);

		// Access the global transform.
		inline LTMatrix&		GetGlobalTransform()	{return m_mGlobalTransform;}
		inline LTMatrix&		GetInvGlobalTransform()	{return m_mInvGlobalTransform;}
		LTVector&		GetLocalTranslation()	{return m_LocalTransform.m_vPos;}
		LTRotation&		GetLocalRotation()		{return m_LocalTransform.m_rRot;}

		// gets transform local to parent. 
		LTMatrix				GetLocalTransform() ;
		
		 
		// this should be SetGlobalTransform( const LTMatrix & mMat ) ...
		inline void			SetGlobalTransform(const LTMatrix &mMat)
		{
			m_mGlobalTransform = mMat;
			m_mInvGlobalTransform = ~mMat;
		}

		void				SetBaseTransform(const LTMatrix &localMat, const LTMatrix &parentGlobalMat);

	// Overridables.	
	public:

		// Allocate the same kind of node.
		ModelNode*			AllocateSameKind(Model *pModel);

		// Change its model pointer.
		virtual void		SetModel(Model *pModel);

	
	public:

		// The node index in all the lists.
		uint16				m_NodeIndex;
		uint8				m_Flags;
		
		CMoArray<ModelNode*, NoCache>	m_Children;

		SNodePhysicsProperties m_Physics;

		// NODEPARENT_NONE if none.
		uint32				m_iParentNode;

		// eval state is used to cache transfroms, or ignore if appropriate.
		EEVALSTATE			m_EvalState;

		LTRigidTransform	m_LocalTransform;
	
	private:

		// For Model::m_DefaultRootNode.
						ModelNode();

		LTMatrix			m_mGlobalTransform;
		LTMatrix			m_mInvGlobalTransform;

		uint8				m_ScratchData;

		Model				*m_pModel;
		std::string			m_Name;
	};

	// ------------------------------------------------------------------------
	// PieceLOD
	// Level of Detail geometry and renderstyle. 
	// ------------------------------------------------------------------------
	class PieceLOD
	{
	public:
							PieceLOD(Model *pModel);
							PieceLOD();
							~PieceLOD();

		void				Init(Model *pModel);

		Model*				GetModel();

		uint32				NumVerts()		{return m_Verts.GetSize();}

	
		const char *		GetName() { return m_name.c_str() ; }
		void				SetName( const char *name ) { m_name = name ; }

	// T.F ModelPiece
		bool			ReplaceVertex(uint32 iVert, uint32 iReplaceWith);

		// remap node indices to match the node indices of destModel
		// returns false if matching nodes aren't found
		bool				RemapNodeIndices( Model* destModel );

		// copy the material info from another piece lod
		bool				SetMaterialInfo( const PieceLOD& sourceLOD );


	public:
		uint8				m_nMaterialIndex;
		bool				m_bTranslucent;
		bool				m_bCastShadow;
	
		// Tris and vertices.
		CMoArray<ModelVert, NoCache>	m_Verts;
		CMoArray<ModelTri, NoCache>		m_Tris;

		// Point back to parent model.
		Model							*m_pModel;

		void				CalcUsedNodeList();
			// list of node index used by this lod.
		
		std::vector<uint32>			m_UsedNodeList ;

	private :
		std::string			m_name ;
	
	};


	// ------------------------------------------------------------------------
	// ModelPiece
	// model piece is a container for a collection of lod stages.
	// each lod stage is a render-object.
	// ------------------------------------------------------------------------
	class ModelPiece 
	{
	public:						
						ModelPiece(Model *pModel);
						~ModelPiece();

		void			Term();

		// If iLOD is PIECELOD_BASE, then it just returns the piece's LOD, otherwise
		// it returns the correct LOD (NULL if iLOD is an invalid index).
		inline uint32	NumLODs()	{return m_LODs.GetSize() ;}
		PieceLOD*		GetLOD(uint32 iLOD);

		// GetLOD( dist ) get the lod based on distance.
		// returns null if there are no lods associated with this modelpiece.
		PieceLOD*		GetLOD( float dist )
		{
			if( !m_LODs.GetSize() )
				return NULL;

			if( dist >= 0 )
			{
				uint32 num_lods = m_LODs.GetSize() - 1;
				for( uint32 i = 0; i < num_lods; i++ )
				{
					if( dist < m_LODDists[i+1] )
						return &m_LODs[i];
				}
				return &m_LODs[num_lods];
			}

			return &m_LODs[0];
		}

		// AddLOD( PieceLOD, at_distance )
		//
		// returns 0 on fail (at_dist < 0) or
		// returns 1 on sucess inserted or appended new lod.
		uint32 AddLOD( PieceLOD &pPiece , float at_dist, bool append_only=false );

		uint32 AddNullLOD(float at_dist, bool append_only=false );

		// removes the specified LOD and slides higher LODs down
		bool RemoveLOD( uint32 iLOD );

		// ModelEdit related funcs 

		
		float GetMaxDist() 
		{  
			if( m_LODDists.GetSize() ) return m_LODDists[ m_LODDists.GetSize()-1] ; 
			else return 0.0f;
		}

		// get the distance value for this lod index
		float GetLODDist( uint32 lod ) { if( lod < m_LODs.GetSize() ) return m_LODDists[ lod ] ; else return 0.0f ;}

		// set the distance for this lod index (doesn't sort the piece lod list)
		// you must call SortLODs to get the piece lods in the correct order
		bool SetLODDist( uint32 lod, float dist );

		// sort the piece lod list
		bool SortLODs();


		// Accessors.
	public:

		const char*		GetName()		{return m_Name.c_str();}
		void			SetName(const char *pName) {m_Name = pName;}

		// make sure every body knows who they belong to...
		Model*			GetModel() { return m_pModel ;}


	// Functions.
	public:
		// Copy the UV coordinates.
		// Returns FALSE if the geometries on the two models don't match.
		// T.F ModelPiece
		bool			CopyUVs(ModelPiece *pSrc);
		// T.F ModelPiece 
		bool			FindTriByPosition(LTVector *pVertPositions, 
			LTVector *pVert1, LTVector *pVert2, LTVector *pVert3, uint32 &triIndex);

		bool			ReplaceVertex(uint32 iVert, uint32 iReplaceWith);


	public:
	
		// Geometry for each LOD.  NEVER access these directly.. use NumLODs()..
		CMoArray<PieceLOD, NoCache>	m_LODs;
		CMoArray<float, NoCache>    m_LODDists ; 


	private:

		Model*			m_pModel ;
		std::string		m_Name;
	};


	// Weight sets are created in order to tell the engine how to blend animations together.
	// There is one weight for each node.
	class WeightSet
	{
	public:
						WeightSet(Model *pModel);
						~WeightSet();

		bool			InitWeights(uint32 nWeights);
	
		bool			Load(ILTStream &file);
		bool			Save(ILTOutConverter &file);
		bool			Save(ILTOutConverter &file, const TModelStringTable &StringTable);	

		const char*		GetName()	{return m_Name.c_str();}
		void			SetName(const char *pName) {m_Name = pName;}

		inline Model*	GetModel()	{return m_pModel;}

	public:
		
		std::string		m_Name;
		CMoArray<float>	m_Weights;
		Model			*m_pModel;
	};


	class LODInfo
	{
	public:

					LODInfo()
					{
						m_Dist = 0.0f;
					}

	public:
		// Desired distance to use this LOD.
		float		m_Dist;
	};


	// ------------------------------------------------------------------------
	// Model
	// Container that holds geometric, material and animation information. 
	// The data contained represents data for character models as well as props 
	// and things.
	// ------------------------------------------------------------------------
	class Model
	{
	public :
		
		uint32 m_RefCount ;
		bool IsFreeable() { return m_RefCount == 0 ; }
		uint32 AddRef()   { return m_RefCount++ ; }
		uint32 DecRef()   { return m_RefCount-- ; }

	public:
						Model();
		virtual			~Model();
		void			Term(bool bDeleteChildModels=FALSE);

		// Deletes all the animations.
		void			TermAnims();

		// Deletes and removes references to the child models.
		void			TermChildModels(bool bDeleteChildModels);

	
		// Access the root node.
		ModelNode*		GetRootNode() {return &m_DefaultRootNode;}

		// The way the lists are built, the root node is always node 0.
		bool			IsRootNode(uint32 iNode) {return iNode == 0;}

		uint32			NumAnims()	{return m_Anims.GetSize();}
		
		// Just gets the anim, skips past the AnimInfo.
		ModelAnim*		GetAnim(uint32 index) {return m_Anims[index].m_pAnim;}

		AnimInfo*		GetAnimInfo(uint32 index) {return &m_Anims[index];}

		// Asserts and returns NULL if the index is invalid.
		ModelAnim*		GetAnimCheck(uint32 index)
		{
			if(index >= m_Anims.GetSize())
			{
#line 1004
				ASSERT(FALSE);
				return NULL;
			}
			return m_Anims[index].m_pAnim;
		}
		
		// Gets the anim, but returns NULL if the animation's parent 
		ModelAnim*		GetAnimIfOwner(uint32 index)
		{
			if(m_Anims[index].GetAnimOwner() == this)
				return m_Anims[index].m_pAnim;
			else
				return NULL;
		}


		// Weight sets..
		uint32			NumWeightSets()			{return m_WeightSets.GetSize();}
		WeightSet*		GetWeightSet(uint32 i)	{return m_WeightSets[i];}
		bool			AddWeightSet(WeightSet *pSet);
		void			RemoveWeightSet(uint32 index);


		uint32			GetTotalNumVerts()	{return m_nTotalVerts;}		
		uint32			GetTotalNumTris()	{return m_nTotalTris;}		
		
		// ------------------------------------------------------------------------
		// NODES 

		// Precalculate the lists of nodes (and figures out how many there are).
		// This should be called whenever a node is added or removed.
		bool			PrecalcNodeLists(bool bRebuild=TRUE);

		ModelNode*		FindNode(const char *pName, uint32 *index=NULL);
		uint32			NumNodes() {return m_Transforms.GetSize();}
		ModelNode*		GetNode(uint32 i) {return m_FlatNodeList[i];}

		// This call gets the transform for node "i" after anim has been applied. So this is the current Global position of that node.
		LTMatrix*		GetTransform(uint32 i) {return &m_Transforms[i];}
		
		// Find the parent of a given node.  Starts recursing at pRoot.
		// Fills in index if it's non-NULL.
		ModelNode*		FindParent(ModelNode *pNode, ModelNode *pRoot, uint32 *index=NULL);

		// Removes rotation from this node.  Adjusts its child nodes so they animate the same.
		// UnrotateNode just calls UnrotateAnimNode for all the animations on this node.
		void			UnrotateAnimNode(ModelAnim *pAnim, AnimNode *pAnimNode);
		void			UnrotateNode(ModelNode *pNode);


		// Removes the node from the tree.  Only works on null nodes currently.
		// NOTE: this function overwrites ModelNode::m_pSoftElem.
		bool			RemoveNode(ModelNode *pNode);

		// Calls RemoveNode on all the removable nodes.
		bool			RemoveRemovableNodes();

		void			ResetNodeEvalState();
		// ------------------------------------------------------------------------
		// PIECES 

		uint32			NumPieces() {return m_Pieces.GetSize();}
		ModelPiece*		GetPiece(uint32 i) {return m_Pieces[i];}
		ModelPiece*		FindPiece(const char *pName, uint32 *index=NULL); 
		WeightSet*		FindWeightSet(const char *pName, uint32 *index=NULL);

		// Swap the two pieces. (note[T.F] must update anims)
		bool			SwapPieces(uint32 iPiece1, uint32 iPiece2);
	
		void			SetupNodeEvalStateFromPieces(float lod_dist);
		void			SetupNodeEvalStateFromNode( uint32 iNode );

		// Marks (ScratchData() = 1) every node that a piece LOD uses.
		void			MarkNodesUsedByPieces();

		// Nodes that no piece uses are always evaluated.
		void			SetupNodeEvalStateFromUnusedNodes();


		// Find an animation by name.
		ModelAnim*		FindAnim(char *pName, uint32 *index=NULL, AnimInfo **ppInfo=NULL);
		ModelAnim*		FindAnim(ModelAnim *pAnim, uint32 *index, AnimInfo **ppInfo);

		// Find an animation with the given model.
		AnimInfo*		FindAnimInfo(char *pAnimName, Model *pOwner, uint32 *index=NULL);

		// Returns the index of the given anim info.
		bool			GetAnimInfoIndex(AnimInfo *pInfo, uint32 &index);

		// Add an animation to the list.  It adds it in the appropriate position given
		// the ChildInfo.
		AnimInfo*		AddAnim(ModelAnim *pAnim, ChildInfo *pInfo);
		AnimInfo*		AddAnimAfter(ModelAnim *pAnim, ModelAnim *pPrevAnim, ChildInfo *pInfo);

		// Add an animation to this model (just calls AddAnim with m_SelfChildModel).
		AnimInfo*		AddAnimToSelf(ModelAnim *pAnim) {return AddAnim(pAnim, &m_SelfChildModel);}

		// Creates a single-frame animation with identity translations and rotations
		// using the vertex positions from the model's geometry.
		// This does NOT support deformation nodes currently (returns FALSE if there are any).
		bool			AddDummyAnimation(char *pName);

		// Load/save.
		bool			LoadAnimBindings(ModelLoadRequest *pRequest, ILTStream &file, bool bAllowUpdates);
		bool			LoadSockets(ILTStream &file);
		bool			LoadWeightSets(ILTStream &file);


		// Used internally.. reads the header.
		bool			ValidateHeader( ILTStream &file, ModelAllocations &allocs);
		
		bool			SaveAnimBindings(ILTOutConverter &file);
		bool			SaveWeightSets(ILTOutConverter &file);
		bool			SaveSockets(ILTOutConverter &file);
		
		// Copy the UV coordinates.
		// Returns FALSE if the geometries on the two models don't match.
		bool			CopyUVs(Model *pSrc);

		// Calculates the total number of vertices in the model.
		uint32			CalcNumTris(uint32 iLOD = PIECELOD_BASE);
		uint32			CalcNumTris(float fDistLOD);
		uint32			CalcNumVerts();

		// Calculates the total number of vertex weights (ie: how expensive it is to 
		// weight all the vertices in the model).
		uint32			CalcNumVertexWeights();

		// Figures out how many animations are in the child models.
		uint32			CalcNumChildModelAnims(bool bIncludeSelf);

		// Returns how many animations in our m_Anims list come from this model.
		uint32			CalcNumParentAnims();

		// Number of weight sets that have a weight for every node (only those are saved).
		uint32			CalcNumValidWeightSets();

		// Save the weight sets and sockets with names from the string table.
		bool			SaveWeightSets(ILTOutConverter &file, const TModelStringTable &StringTable);
		bool			SaveSockets(ILTOutConverter &file, const TModelStringTable &StringTable);

		// Access the filename.
		const char*		GetFilename();
		bool			SetFilename(const char *pFilename);
		void			FreeFilename(); // Free m_pFilename.
		

	// Functions to access child models.
	// NOTE: there is ALWAYS at least one child model and the first child model in the 
	// list is always m_SelfChildModel.
	public:

		ChildInfo*		GetSelfChildModel() {return &m_SelfChildModel;}

		uint32			NumChildModels() {return m_ChildModels.size();}
		bool			BuildChildNodeMaps();
#line 1125
		ChildInfo*		GetChildModel(uint32 index) {ASSERT(index < m_ChildModels.size()); return m_ChildModels[index];}
#line 1316
		
		// Returns if the child model's tree is valid.
		bool			VerifyChildModelTree(Model *pChild, ModelNode* &pErrNode);

		// Setup the relation between the models.  If bScaleSkeleton is TRUE, then it 
		// scales the skeleton to match the other model's skeleton.
		bool			SetupChildModelRelation( ChildInfo *pInfo, 
												 Model *pChild, 
												 bool bScaleSkeleton=FALSE);

		// Used by ModelEdit.. shouldn't be used at runtime.  Adds a new ChildModel
		// with the specified info.
		ChildInfo*		AddChildModel( Model *pChild, const char *pFilename, bool bEmbedded );
		// Creates a reference to a child model, no actually child model is assigned. 
		// This message should only be used by tools that just need the child model filename and 
		// params.
		ChildInfo*		AddChildModelRef( const char *pFilename, bool bEmbedded );

		// Remove the specified child model.
		bool			RemoveChildModel(uint32 index);


		// Just initializes the model and sets our m_ChildModel[index] = pChildModel.
		bool			InitChildInfo(uint32 index, ChildInfo *pChildModel, Model *pModel, char *pFilename);
		
		// Find child models, first one by pointer reference.
		ChildInfo*		FindChildModel(Model *pModel);
		ChildInfo*		FindChildModelByFilename(char *pFilename, uint32 *index=NULL); // Case sensitive.

		// Make a unique animation name.
		bool			MakeUniqueAnimName(char *pBase, char *pName, uint32 nNameLen);

		// Sets ModelNode::m_vOffsetFromParent (and calls it on the children).
		void			SetNodeParentOffsets();


	public:

		// This is the 'reference' function for how to get the vertex positions on a given 
		// frame of animation.
		bool			GetVertexPositions(GVPStruct *pStruct, bool bSetupTransforms=TRUE, bool bWeight=TRUE);
		bool			AlternateGetVertexPositions(GVPStruct *pStruct, bool bSetupTransforms,
							bool bNormals, bool bUnweighted, bool bMovementEncoding, void **ppEnd);

		// Fix for a bug in ModelEdit where it sometimes saves animations in an order
		// different from animation bindings.
		bool			ForceAnimOrder();


	private:

		// These are used during precalculation.
		bool			BuildTransformList(bool bRebuild=TRUE);
		bool			BuildFlatNodeList(bool bRebuild=TRUE);

		// Not always set.. the engine uses this to determine if it has already
		// been loaded.  Use Get/SetFilename.
		char			*m_pFilename;


	public:

	// Geometry data.

		// The node list, generated by PREORDER traversal of the node tree.
		CMoArray<ModelNode*, NoCache>	m_FlatNodeList;
		
		// Geometry pieces.. these are where the verts and tris are stored.
		CMoArray<ModelPiece*, NoCache>	m_Pieces;

		// Weight sets..
		CMoArray<WeightSet*, NoCache>	m_WeightSets;

		CMoArray<NewVertexWeight, NoCache>	m_VertexWeights;


		// Setup with CalcNumVerts() in PrecalcNodeLists.
		// This is the total number of vertices in all the nodes.
		uint32			m_nTotalVerts;
		uint32			m_nTotalTris;

		CModelPhysics	m_Physics;

		// These are allocated when you load the model.  You can use these
		// this is the result of the animation update.
		CMoArray<LTMatrix, NoCache>	m_Transforms;

	// Sockets.
	public:

		uint32			NumSockets() {return m_Sockets.GetSize();}
		ModelSocket*	GetSocket(uint32 index) {return m_Sockets[index];}
		ModelSocket*	FindSocket(const char *pName, uint32 *index=NULL);

		bool			AddSocket(ModelSocket *pSocket);
		bool			RemoveSocket(uint32 index);
		
		// Gets the socket's transform, assumes the transforms for the model are already setup.
		bool			GetSocketTransform(ModelSocket *pSocket, LTMatrix *pSocketTransform);
		
		CMoArray<ModelSocket*,NoCache>	m_Sockets;
		

	// Other...
	public:

		bool			AnyVertsWeightedToNode(uint32 iNode);

	
	// Animation data.
	public:

		// Note: with skeletal models, some of these anims may not be from this model,
		// it should never assume that they are.
		CMoArray<AnimInfo, NoCache>		m_Anims;

	// Misc.
	public:
		uint32			m_CompressionType;
		bool			m_bExcludeGeom;
		float			m_fMinBoneWeight;
		float			m_fAdditiveVisibleRadius;



	// Child model list.
	private:

		// The list of child models.
		// The model itself (m_SelfChildModel) is ALWAYS first.
		std::vector<ChildInfo*>			m_ChildModels;
		
		// Saves an allocation.
		ChildInfo						m_SelfChildModel;

		
		// Default root node.. setup so it can be subclassed.
		ModelNode		m_DefaultRootNode;
	};



	//------------------------------------------------------------------ //
	// Functions.
	//------------------------------------------------------------------ //

	// This is used to find tokens in node and socket names.  Tokens start with _z.
	// Returns a pointer to the first character in the token.  So if the token you're
	// looking for is "Tex" and it finds _zTex, it'll return "Tex".
	// The comparison is case-insensitive.
	// Current tokens:
	// _zN  = don't remove this node
	// _zT0	= texture 0...
	const char* model_FindExporterToken(const char *pName, const char *pToken);


	//------------------------------------------------------------------ //
	// Inlines.
	//------------------------------------------------------------------ //

	// ------------------------------------------------------------------------
	//	GetLocalTransform()
	// ------------------------------------------------------------------------
	inline LTMatrix	ModelNode::GetLocalTransform() 
	{ 
		if( m_iParentNode != NODEPARENT_NONE && m_pModel != NULL)
		{
			LTMatrix mat ;
			mat.Identity();
			ModelNode *parent = m_pModel->GetNode( m_iParentNode );
			if( parent!=NULL )
				mat = parent->GetInvGlobalTransform() * m_mGlobalTransform  ;
			else 
				mat = m_mGlobalTransform ;
			return mat;
		}
		return m_mGlobalTransform ;
	}

	inline Model* PieceLOD::GetModel()
	{
		return m_pModel;
	}

	inline PieceLOD* ModelPiece::GetLOD(uint32 i)
	{
		if(i < m_LODs.GetSize())
			return &m_LODs[i];

		// Invalid LOD index.
#line 1287
		ASSERT(FALSE);
#line 1498
		return NULL;
	}

	//inline LODInfo* Model::GetLOD(uint32 i)
	//{
		//if(i == 0)
			//return &m_BaseLODInfo;
//
		//--i;
		//if(i < m_LODs.GetSize())
			//return &m_LODs[i];
//
		//ASSERT(FALSE);
		//return NULL;
	//}


#endif  // __MODEL_H__

