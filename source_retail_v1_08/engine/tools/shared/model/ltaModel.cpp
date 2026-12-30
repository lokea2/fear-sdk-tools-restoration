// --------------------------------------------------------------------
// LTA Packer for ABC style models.
// Convert a read in LTA file to the memory format of lt-models.
// ltaModel.cpp
// lithtech.(c) 2000
//

// get rid of pesky stl warnings
#pragma warning (disable:4786)

#include "bdefs.h"

// LT
#include "model.h"
#include "model_cleanup.h"
#include "resourceextensions.h"

// lta
#include "ltamgr.h"
#include "ltaModel.h"

// packer
#include "newgenlod.h"

// c++
#include <iostream>
#include <fstream>
#include <vector>
#include <map>
#include <list>
#include <string>
#pragma warning (disable:4786)

using namespace std;


// ------------------------------------------------------------------------
// the version of the lt model file for this process.
// ------------------------------------------------------------------------
const uint32 LTA_MODEL_VERSION = 13;
const uint32 LTA_DEFAULT_ANIM_INTERP_TIME = 200 ; // default interp time.

static string s_CurBasePath ; // the current process path.

///////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////
// Meta format to lt-model format
///////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////

// ------------------------------------------------------------------------
// convert a shape to a piece...
// this is really basic, it does not take vertex weight into account.
// note : if there are more normals than 
// ------------------------------------------------------------------------
static void 
ShapeToPiece(	Shape *shape, PieceLOD *pPiece, 
				bool &bGenNorms, CLTATranslStatus & status )
{
	pPiece->SetName( shape->GetName() );
	pPiece->m_bTranslucent = shape->IsTranslucent();
	pPiece->m_bCastShadow = shape->IsCastShadow();
	pPiece->m_nMaterialIndex = (uint8)shape->GetMaterialIndex();
	
	// get tris / get the face set info
	int i ;
	CLTAMesh & mesh = shape->GetMesh() ;
	int nTris = mesh.tri_FaceSet.size()/3;

	if(!pPiece->m_Tris.SetSize(nTris))
	{
		// error outta room
		status.m_status = status.OUT_OF_MEM ;
		return ;
	}

	// collect the u-v texture coords.
	for( int nUVSet = 0; nUVSet < 2; ++nUVSet )
	{
		int tcnt = 0;
		std::vector< int > & uv_fs = mesh.tri_UVSet[nUVSet] ;
		std::vector< LTVector2 > & tcoords = mesh.tcoords[nUVSet] ;
		int bHasTCoords = tcoords.size() != 0 && uv_fs.size() != 0 ;

		for( i = 0; i < nTris; ++i )
		{
			for( int j  = 0 ; j < 3 ; j++ )
			{
				pPiece->m_Tris[i].m_Indices[j] = mesh.tri_FaceSet[tcnt];

				if( bHasTCoords )
				{
					pPiece->m_Tris[i].m_UVs[j][nUVSet].tu = tcoords[ uv_fs[tcnt] ].x ;
					pPiece->m_Tris[i].m_UVs[j][nUVSet].tv = tcoords[ uv_fs[tcnt] ].y ;
				}
				else
				{
					pPiece->m_Tris[i].m_UVs[j][nUVSet].tu = 0.0f ;
					pPiece->m_Tris[i].m_UVs[j][nUVSet].tv = 0.0f ;
				}
				tcnt++ ;
			}
		}
	}

	// get the vecs
	int nVerts = mesh.vertex.size() ;
	int nNorms = mesh.normals.size() ;
	bGenNorms = ( nNorms != nVerts ) ;

	if(!pPiece->m_Verts.SetSize(nVerts))
	{
		status.m_status = status.OUT_OF_MEM ;
		return ;
	}
	
	// Get VERTEX 

	for( i = 0 ; i < nVerts ; i++ )
	{
		ModelVert *pVert = &pPiece->m_Verts[i] ;
		
		pVert->m_nWeights = 0;      // mesh deform

		pVert->m_Vec = mesh.vertex[i] ;
	
		if( !bGenNorms )
			pVert->m_Normal = mesh.normals[i] ;
	}

	status.m_status = status.OK ;
}

// ------------------------------------------------------------------------
// NodeToModelNode( Node* , ModelNode , status )
// recure down Node hier filling up ModelNode hier as we go.
// ------------------------------------------------------------------------
static void
NodeToModelNode( Node* root , ModelNode *mroot , CLTATranslStatus & stat , const LTMatrix &parentGlobalMat )
{
#line 218
	ASSERT(root);
	ASSERT(mroot);
#line 143

	mroot->m_NodeIndex = root->index ;
	mroot->m_Flags = 0;
	mroot->SetBaseTransform( root->mat, parentGlobalMat );
	mroot->SetName( root->GetName() );
	
	// allocate space for children of this node
	if( ! (mroot->m_Children.SetSizeInit(root->children.size(), 
										  LTNULL) ))
	{
		stat.m_status = stat.OUT_OF_MEM ;
		return ;
	}

	for( int i = 0 ;i < (int)root->children.size() ; i++ )
	{
		ModelNode *pChild ;
		pChild = new ModelNode( mroot->GetModel()) ;
		if( !pChild )
		{
			stat.m_status = stat.OUT_OF_MEM ;
			return ;
		}
		pChild->m_iParentNode  = mroot->m_NodeIndex ;
		mroot->m_Children[i] = pChild ;
		NodeToModelNode( root->children[i], mroot->m_Children[i], stat, mroot->GetInvGlobalTransform() );

		if( stat.m_status != stat.OK )
		{
			return ;
		}
	}

}

// ------------------------------------------------------------------------
// ModelNodeToAnimNode( AnimNode *Parent, ModelNode *Cur, AnimNode*Cur )
// 1. Create AnimNodes from ModelNodes. 
// 2. Convert animation data from the AnimSet to animnode's keyframe data.
// 
// ------------------------------------------------------------------------
static void
ModelNodeToAnimNode(  AnimNode  * pParentAnimNode,
					  ModelNode * pModelNode, 
					  AnimNode  * pAnimNode, 
					  CAnimSet  * pAnimSet,
					  CLTATranslStatus &status )
{
	uint32 numKF = pAnimNode->GetAnim()->NumKeyFrames();	

#line 451
	ASSERT(!pAnimNode->m_KeyFrames);
#line 195
	if(!pAnimNode->m_KeyFrames.SetSize( numKF ) )
	{
		status = status.OUT_OF_MEM ;
		status.m_msg = "m_KeyFrames.SetSize2 failed ...  ";

		return ;
	}

	// setup hierarchical linkage
	pAnimNode->m_pNode = pModelNode;
	pAnimNode->m_pParentNode = pParentAnimNode;

	// note: you should really fill this if  apropriate
	if( pAnimSet != NULL )
	{
		CAnim *pltaAnim  = pAnimSet->FindAnimByTargetName( pModelNode->GetName() );
		
		if( pltaAnim == NULL )
		{
			
		}
		if ( pltaAnim != NULL && pltaAnim->GetType() == CAnim::POSQUAT )
		{
			CPosQuatAnim *pPQAnim = (CPosQuatAnim*)pltaAnim ;
			// for now fill all the kfs with first frame data.	
			for( uint32 iframe = 0 ; iframe < numKF ; iframe++ ){
				pPQAnim->Get( iframe, pAnimNode->m_KeyFrames[iframe].m_Translation ,
									  pAnimNode->m_KeyFrames[iframe].m_Quaternion.m_Quat);					
			}
		} 
		else 
		{
			// either there is no animation for this node or one that's not
			// recognized by this lta reader.
			// we'll just generate pos-quat values for this animation from
			// the original node value.

			CLTATranslStatus status ;
			if( pltaAnim == NULL ){
				status.m_msg = "could not find anim for ";
				status.m_msg += string(pModelNode->GetName()) ;
				status.m_msg += " in AnimSet : " ;
				status.m_msg += string(pAnimSet->GetName());
			}else { 
				status.m_msg = "invalid animation type serious error";
			}
			status.OnError("in ModelNodeToAnimNode", LT_FALSE);

			ModelNode *pNode = pAnimNode->m_pNode ;
			LTVector pos = pNode->m_LocalTransform.m_vPos ;
			LTRotation quat = pNode->m_LocalTransform.m_rRot ;
			
			for( uint32 iframe = 0; iframe < numKF ; iframe++ )
			{
				pAnimNode->m_KeyFrames[iframe].m_Translation = pos;
				pAnimNode->m_KeyFrames[iframe].m_Quaternion  = quat;
			}
		}
	}
		

	// Load child nodes.
	if(!pAnimNode->m_Children.SetSizeInit(pModelNode->NumChildren(), LTNULL))
	{
		status = status.OUT_OF_MEM ;
		status.m_msg = "m_Children.SetSizeInit4 failed ...  ";
		status.OnError("ModelNodeToAnimNode");
		return ;
	}

	for( int i = 0; i < static_cast<int>(pModelNode->NumChildren()); ++i )
	{
		AnimNode *pChild = new AnimNode(pAnimNode->GetAnim(), pAnimNode);
		if(!pChild)
		{
			status = status.OUT_OF_MEM ;
			status.m_msg = " LNew_2P failed Out of memory" ;
			status.OnError("ModelNodeToAnimNode");
			return ;
		}
			
		pChild->m_pNode = pModelNode->m_Children[i];
		ModelNodeToAnimNode(  pAnimNode, pModelNode->m_Children[i], pChild, pAnimSet, status );
		
		if( status != status.OK )
		{
			// should free pChild 
			return ;
		}

		pAnimNode->m_Children[i] = pChild;
	}
}


// ------------------------------------------------------------------------
// AnimSetToModelAnim( AnimSet , ModelAnim )
// convert from CAnimSet to ModelAnim
// ------------------------------------------------------------------------
static 
void AnimSetToModelAnim( MetaModel & metaModel, int cur_set,  ModelAnim *pModelAnim )
{
	CAnimSet *pAnimSet = metaModel.GetAnimSet(cur_set);

	const CKeyFrame &KeyFrame = *pAnimSet->GetKeyFrame() ;

	 //set manim->m_pName ;
	pModelAnim->SetName( pAnimSet->GetName() );
	// model weight sets ?
	// m_InterpolationMS  // attack time
	// int nKeyFrames = aset->
	int nKeyFrames =KeyFrame.Size();
	if (!pModelAnim->m_KeyFrames.SetSize(nKeyFrames))
	{
		CLTATranslStatus( "could not alloc keys ", "AnimSetToModelAnim" );
		return;
	}

	for( int i = 0 ;i < nKeyFrames ; i++ )
	{
		pModelAnim->m_KeyFrames[i].m_Time = KeyFrame.GetTime( i ) ;

		// if there's a string dup it, other wise ... 
		string str = KeyFrame.GetVal( i );
		if( str.size() > 0 )		
			pModelAnim->m_KeyFrames[i].SetString(str.c_str());
		else
			pModelAnim->m_KeyFrames[i].SetString("");

	}

	AnimNode *pAnimNodeRoot = pModelAnim->GetRootNode();
	
	CLTATranslStatus ModelNodeToAnimNodeConv_status ;
	// create anin data from model data.
	ModelNodeToAnimNode( pAnimNodeRoot, 
						 pModelAnim->GetRootNode()->m_pNode, 
						 pAnimNodeRoot , 
						 pAnimSet,
						 ModelNodeToAnimNodeConv_status );

	if(ModelNodeToAnimNodeConv_status != ModelNodeToAnimNodeConv_status.OK )
	{
		ModelNodeToAnimNodeConv_status.OnError("AnimSetToModelAnim");
	}

	//// now that we've set up the animnode hierarchy....

}

///////////////////////////////////////////////////////////////////////////

// container for keeping track of skeletal deformation info comming in from lta.
// ------------------------------------------------------------------------
struct Deformer {
	
	// weight item = index into influence and weight of vertex 
	typedef std::pair< int, float > weight_item_t ;

	typedef std::vector< weight_item_t > weightset_t ;
	
	std::vector< std::string > influences ;
	// a list of lists of weight pairs
	std::vector< weightset_t > weightsets ;

	std::string target_name  ;

};




// ------------------------------------------------------------------------
// Parse The data out 
/*
	(add-deformer (skel-deformer "name" (target "name" ) (infuences ( "" ))
								 (weightsets ( ( i w i w ) ( i w i w ) ) )
								 */
// ------------------------------------------------------------------------
static 
void CreateDeformersFromPN( std::vector< Deformer* > &deformers, 
						    std::vector< CLTANode *> &add_deformers_cmds,							
							int & numWeights )
{

	numWeights = 0;
	CLTANode *cur_pn ;
	int WtCnt = 0;
	CLTATranslStatus errors ;

	for( int i = 0 ;i < (int)add_deformers_cmds.size() ; i++ )
	{
		cur_pn = add_deformers_cmds[i] ; // get the lsit (add-deformer ... 

		
		if( cur_pn->GetNumElements() > 1 )  // we have something in there ... 
		{
			// get the skel-deformer node 
			cur_pn = cur_pn->GetElement( 1 ) ;
			CLTANode *target, *influences, *weightsets ;


			target =     CLTAUtil::ShallowFindList( cur_pn, "target");
			influences = CLTAUtil::ShallowFindList( cur_pn, "influences");
			weightsets = CLTAUtil::ShallowFindList( cur_pn, "weightsets" ); // (ws ( ( i w i w  ) ... )

			if( target == NULL )
			{
				errors << " found deformer a null target! syntax error in file ??" ;
				errors.OnError(" CrateDeformersFromPN " , 0 );
				continue ;
			}

			// get the current ;
			deformers.push_back( new Deformer() );
			Deformer *curDeformer = deformers.back();

			// set target name
			curDeformer->target_name = target->GetElement(1)->GetValue();
			
	
			influences = influences->GetElement(1) ;// pop

			curDeformer->influences.reserve( influences->GetNumElements() ) ;
			for( int iInfls = 0 ; iInfls < (int)influences->GetNumElements() ; iInfls ++ )
			{
				curDeformer->influences.push_back( influences->GetElement(iInfls)->GetValue());		
			}
		
			// pop (weightsets 
			weightsets = weightsets->GetElement(1) ;
			// alloc weight sets array
			curDeformer->weightsets.reserve( weightsets->GetNumElements() );
			CLTANode *weights ;
			int nVerts = weightsets->GetNumElements() ;

			// for every 
			for( int iWS = 0 ; iWS < nVerts ; iWS ++ )
			{
				// weights = ( i w i w i w )
				weights = weightsets->GetElement( iWS );
				int ws_size = weights->GetNumElements() /2 ; // remember list of  i w sets

				WtCnt += ws_size ;

				// add a new vector of weight pairs
			
				curDeformer->weightsets.push_back( Deformer::weightset_t(ws_size) );
				
				int   weight_list_size = weights->GetNumElements() ;

				// iNumweights index into the weights index for the vertex 
				for( int iWtElem = 0, cnt=0 ; iWtElem < weight_list_size ; iWtElem+=2 , cnt++)
				{
					numWeights++ ;
					int   NodeIndex = atoi( weights->GetElement( iWtElem ) ->GetValue() ) ;
					float NodeWeight= GetFloat( weights->GetElement( iWtElem+1) ) ;
	
					Deformer::weight_item_t WeightItem( NodeIndex, NodeWeight );

					curDeformer->weightsets[iWS][cnt] =  WeightItem ;
				}
			} 
		}
	}
}

// ------------------------------------------------------------------------
// create localized vertex from global.
// ------------------------------------------------------------------------
static
void LocalizeVertex ( Model *pModel, PieceLOD *pModelPiece, int node_index, 
					 int Vertex,  float Weight, float *result_vec )
{
	//ModelPiece *pModelPiece = pModel->GetPiece(cur_piece_index);

	LTMatrix mat = pModel->m_FlatNodeList[ node_index ]->GetInvGlobalTransform();

	LTVector vec =  pModelPiece->m_Verts[ Vertex ].m_Vec;
	LTVector new_vec ;

	mat.Apply( vec, new_vec ); 

	result_vec[0] = new_vec.x  * Weight ;
	result_vec[1] = new_vec.y  * Weight ;
	result_vec[2] = new_vec.z  * Weight ;
	result_vec[3] = Weight ;

}



// ------------------------------------------------------------------------
// cmd_ApplyDeformers( parse-node-root, target-model )
// apply the lta deformers onto the current lt-model
// ------------------------------------------------------------------------
static 
void cmd_ApplyDeformers( CLTANode *pnroot, 
						 Model *pModel, 
						 CMoArray<PieceLOD*,NoCache> &PieceList,
						 CLTATranslStatus &status  )
{	
	std::vector< CLTANode * > add_deformer_cmds ;
	std::map< string, uint32, less<string> > NodeNameToIndexMap ;

	CLTAUtil::FindAll( add_deformer_cmds , pnroot, "add-deformer");

	if( add_deformer_cmds.size() )
	{
		int numWeights=0;
		int weight_vert_cnt = 0;
		std::vector< Deformer *> deformers ;
		
		CreateDeformersFromPN( deformers, add_deformer_cmds , numWeights);
			
		// generate name->index map from nodes 
		for( int nNode = 0 ; nNode < (int)pModel->m_FlatNodeList.GetSize() ; nNode++ )
		{
			const char *pctmp = pModel->GetNode( nNode )->GetName() ;
			NodeNameToIndexMap[ pctmp ] = nNode ;
		}
		
		// allocate on numWeights for the model
		if(!pModel->m_VertexWeights.SetSize(numWeights))
		{
			// error out of mem, crash/burn
			status = status.OUT_OF_MEM ;
			status.m_msg = "out of mem allocating weights ... " ;
			return ;
		}

		// iterate through deformers setting the pieces up
		for( int DefCnt = 0; DefCnt < (int)deformers.size() ; DefCnt ++ )
		{
			 uint32 cur_piece_index ;
			// find the piece 
			ModelVert *cur_vert ;
			PieceLOD *cur_piece = NULL ;
		
			// Find the piece that corresponds to the deformer 
			for( uint32 piece_search = 0 ; piece_search < PieceList.GetSize() ; ++piece_search)
			{
				if( strcmp(deformers[DefCnt]->target_name.c_str(), 
						   PieceList[piece_search]->GetName()) == 0)
				{
					cur_piece = PieceList[piece_search] ;
					cur_piece_index = piece_search;
					break;
				}
			}

			if( cur_piece == NULL )
			{
				//this deformer's target does not exist!!
				status.m_msg = "deformer found without target shape... " ;
			}
			else
			{
				Deformer * cur_def = deformers[DefCnt];

				for( int VertCnt = 0 ; VertCnt < (int)cur_piece->m_Verts.GetSize() ; VertCnt ++ ) 
				{
					cur_vert = &cur_piece->m_Verts[ VertCnt ];

					cur_vert->m_nWeights = cur_def->weightsets[ VertCnt ].size();

					if(cur_vert->m_nWeights > 0)
					{
						cur_vert->m_Weights = &pModel->m_VertexWeights[ weight_vert_cnt ];
						weight_vert_cnt += cur_vert->m_nWeights;

						for( int j=0; j < cur_vert->m_nWeights; j++)
						{	
							float weight ;
							// find the node index from the map 
							uint32 wt_idx = cur_def->weightsets[ VertCnt ][ j ].first ;
							uint32 node_index = NodeNameToIndexMap[ cur_def->influences[ wt_idx ].c_str() ];

							//cur_vert->m_Weights[j].m_iNode  = cur_def->weightsets[ VertCnt ][ j ].first ;
							cur_vert->m_Weights[j].m_iNode = node_index;

							weight = cur_def->weightsets[ VertCnt ][ j ].second ;
							// localize the vertex, lt expects this.
							LocalizeVertex( pModel, cur_piece, cur_vert->m_Weights[j].m_iNode,
											VertCnt, weight,   cur_vert->m_Weights[j].m_Vec  );
						}
					}
				}
				// for transform caches.
				cur_piece->CalcUsedNodeList();
			}
		}

		// Free Deformers here.
		{ 
			int num_defs = deformers.size() ;
			for( int i = 0 ;i < num_defs ; i++ )
			{
				delete deformers[i] ;
			}
			// let scope fall out deal with the rest 
		}
	}
	else  // rats no deformers create default weights set ?.
	{
		status = status.FAIL;
		return ;
	}
}


// ------------------------------------------------------------------------
//  (socket "sock_name" 
	     //(parent "node-name")
	     //(pos ( x y z )) 
	     //(quat ( a b c d ))))
//
//		 ==> ModelSocket
// ------------------------------------------------------------------------
static 
void ParseSocketPN( CLTANode *socketPN, Model *pModel, ModelSocket *pSocket )
{
	CLTANode *parent ;
	const char *name = socketPN->GetElement(1)->GetValue() ;
	const char *parent_name ;

	if( name != NULL )
	{
		// set the name 
		pSocket->m_Name = name ;

		// get the parent node 
		parent = CLTAUtil::ShallowFindList( socketPN, "parent");
		parent_name = parent->GetElement(1)->GetValue() ; // ( parent "name " )

		pModel->FindNode( parent_name , &pSocket->m_iNode );

		// get the pos / quat 
		CLTANode *ParseNode = CLTAUtil::ShallowFindList( socketPN, "pos");
		LTA::ParseVector( ParseNode->GetElement(1), &(pSocket->m_Transform.m_vPos.x), 3);

		ParseNode = CLTAUtil::ShallowFindList( socketPN, "quat") ;
		LTA::ParseVector( ParseNode->GetElement(1), pSocket->m_Transform.m_rRot.m_Quat, 4);
		
		ParseNode = CLTAUtil::ShallowFindList( socketPN, "scale");
		if( ParseNode != NULL )
			LTA::ParseVector( ParseNode->GetElement(1), &pSocket->m_Transform.m_fScale, 1 );

	}else 
	{
		// error socket requires a name 
		CLTATranslStatus error ;
		error << " error socket requires a name " ; 
		error.OnError("parse socket nodes" ,0);
	}
	
}


// ------------------------------------------------------------------------
// read :
/*
(add-sockets (
 (socket (socket "sock_name" 
	     (parent "node-name")
	     (pos ( x y z )) 
	     (quat ( a b c d ))))
	)
)
*/
// ------------------------------------------------------------------------
static 
void cmd_ApplyAddSockets( CLTANode *pnroot, Model *pModel, CLTATranslStatus & status )
{
	CLTANode *cmd ;
	std::vector< CLTANode *> add_sock_cmds ;
	
	cmd = CLTAUtil::FindList( pnroot, "add-sockets");

	if( cmd == NULL )
		return ; // no add-sockets commands .

	CLTAUtil::FindAll( add_sock_cmds, cmd, "socket" );

	int numSocks = add_sock_cmds.size() ;

	// no socks no go
	if( numSocks == 0 )
		return ;

	// allocate model's sockets 
	if(!pModel->m_Sockets.SetSizeInit(numSocks, LTNULL))
	{
		status = status.OUT_OF_MEM ;
		status.m_msg = "if(!pModel->m_Sockets.SetSizeInit4(numSocks, NULL, pModel->GetAlloc())) FAILED";
		return ;
	}
	
	// go through the add-socket commands; build the sockets
	for( int i = 0 ;i < (int)add_sock_cmds.size() ; i++ )
	{
		CLTANode *add_sock = add_sock_cmds[i] ; 
		ModelSocket *pSocket = new ModelSocket;
		
		if(!pSocket)
		{
			status = status.OUT_OF_MEM ;
			status.m_msg = " LNew on ModelSocket FAILED " ;
			return ;
		}

		ParseSocketPN( add_sock, pModel, pSocket );
		pModel->m_Sockets[i] = pSocket;
	}
}


// ------------------------------------------------------------------------
// child model info structure used in loading child models
// ------------------------------------------------------------------------
struct ChildModel {

	ChildModel() : bEmbedded(false) {}

	string file_name ;
	bool bEmbedded;
};

//determines if this is a list that starts with the given name
static bool IsNamedList(CLTANode* pNode, const char* pszName)
{
	if (!pNode || !pNode->IsList() || pNode->GetNumElements() <= 0)
		return false;

	CLTANode* pName = pNode->GetElement(0);
	if (!pName->IsAtom() || !LTStrIEquals(pszName, pName->GetValue()))
		return false;

	return true;
}

static const char* PairCdr(CLTANode *pNode, const char *pszDefault = "")
{
	if (!pNode || !pNode->IsList() || pNode->GetNumElements() <= 1 || !pNode->GetElement(1)->IsAtom())
		return pszDefault;
	return pNode->GetElement(1)->GetValue();
}

// ------------------------------------------------------------------------
// 
// ------------------------------------------------------------------------
static
void ChildModelFromPN( ChildModel & cm, CLTANode *pn_cm )
{
	CLTANode *pn_list ;
	pn_list = CLTAUtil::ShallowFindList( pn_cm, "filename");
			
	if( pn_list == NULL )
	{
		CLTATranslStatus::AddToLog("Warning: child model node missing filename ... skipping\r\n");
		return ;
	}
				
	cm.file_name = PairCdr( pn_list );

	pn_list = CLTAUtil::ShallowFindList( pn_cm, "embedded" );
	if( pn_list )
		cm.bEmbedded = atoi( PairCdr( pn_list, "0" ) ) != 0;
}

// The original name is not known: ModelEdit 1.08 (built without inlining) calls this helper three times from
// ResolveChildModelPath; ModelPacker inlines it.
static bool DoesFileExist( const char *pszFileName )
{
	FILE *pFile = fopen( pszFileName, "rb" );
	if( pFile )
	{
		fclose( pFile );
		return true;
	}
	return false;
}

static bool ResolveChildModelPath( const string & sBasePath, const char *pszInName, string & sOutFullPath, string & sOutRelName )
{
	sOutRelName = pszInName;
	sOutFullPath = sBasePath + pszInName;
	if( !DoesFileExist( sOutFullPath.c_str() ) )
	{
		CResExtUtil::SetFileExtension( sOutFullPath, RESEXT_MODEL_COMPRESSED );
		if( DoesFileExist( sOutFullPath.c_str() ) )
		{
			CResExtUtil::SetFileExtension( sOutRelName, RESEXT_MODEL_COMPRESSED );
		}
		else
		{
			CResExtUtil::SetFileExtension( sOutFullPath, RESEXT_MODEL_UNCOMPRESSED );
			if( DoesFileExist( sOutFullPath.c_str() ) )
			{
				CResExtUtil::SetFileExtension( sOutRelName, RESEXT_MODEL_UNCOMPRESSED );
			}
			else
			{
				sOutRelName = pszInName;
				sOutFullPath = sBasePath + pszInName;
				return false;
			}
		}
	}
	return true;
}


// ------------------------------------------------------------------------
// apply the add-child-models cmd
// ------------------------------------------------------------------------
static
void cmd_ApplyAddChildModels(	CLTANode *pnroot, Model *pModel, 
								CLTATranslStatus & status )
{
	CLTANode *add_childmodels ;
	uint32		list_size ;
	uint32		i ;

	ChildInfo *pChildInfo = pModel->GetSelfChildModel();

	add_childmodels = CLTAUtil::FindList( pnroot, "add-childmodels");

	// no childmodels? ok move along.. 
	if( add_childmodels == NULL )
	{
		return ;
	}
		
	add_childmodels = add_childmodels->GetElement(1) ; // cdr on (add-childmodels 
	
	list_size = add_childmodels->GetNumElements() ;
	
	pModel->InitChildInfo( 0, pChildInfo, pModel, "SELF");

	for(  i = 0 ;i < list_size ; i++ )
	{
		string tmp_filename;
		ChildModel cm;
		ChildModelFromPN( cm, add_childmodels->GetElement(i));

		CLTATranslStatus::AddToLog( "\tLoading Child Model :" );
		CLTATranslStatus::AddToLog( cm.file_name );
		CLTATranslStatus::AddToLog( "\r\n" );

		string fullPath;
		string relName;
		ResolveChildModelPath( s_CurBasePath, cm.file_name.c_str(), fullPath, relName );

		Model *child_model = ltaLoadChildModel( fullPath.c_str() );
		if( child_model == NULL )
		{
			CLTATranslStatus::AddToLog( "Error: ");
			CLTATranslStatus::AddToLog( fullPath.c_str());
			CLTATranslStatus::AddToLog( " ChildModel Load Failed...\r\n" );
			continue;
		}

		if( !pModel->AddChildModel( child_model, relName.c_str(), cm.bEmbedded ) )
		{
			CLTATranslStatus::AddToLog( "Error : adding child model " );
			CLTATranslStatus::AddToLog( child_model->GetFilename() );
			CLTATranslStatus::AddToLog( "\r\n" );
		}
	} // for create new ChildInfos
}


// ------------------------------------------------------------------------
// Apply addchildmodels as references
// add the child models to the model db as references not as real child model data.
// Normally this would break anything trying to get animation information out of the 
// parent model db, but we are only going to load up the model to save it out again, and
// we don't need the child info data.
// ------------------------------------------------------------------------
static
void cmd_ApplyAddChildModelsAsReferences(	
								CLTANode *pnroot, Model *pModel, 
								CLTATranslStatus & status )
{
	CLTANode *add_childmodels ;
	uint32		list_size ;
	uint32		i ;

	ChildInfo *pChildInfo = pModel->GetSelfChildModel();

	add_childmodels = CLTAUtil::FindList( pnroot, "add-childmodels");

	// no childmodels? ok move along.. 
	if( add_childmodels == NULL )
	{
		return ;
	}
		
	add_childmodels = add_childmodels->GetElement(1) ; // cdr on (add-childmodels 
	
	list_size = add_childmodels->GetNumElements() ;
	
	pModel->InitChildInfo( 0, pChildInfo, pModel, "SELF");

	for(  i = 0 ;i < list_size ; i++ )
	{
		string tmp_filename;
		ChildModel cm ;
		ChildModelFromPN( cm, add_childmodels->GetElement(i));

		string fullPath;
		string relName;
		ResolveChildModelPath( s_CurBasePath, cm.file_name.c_str(), fullPath, relName );

		CLTATranslStatus::AddToLog( "\tAdding Child Model Reference:" );
		CLTATranslStatus::AddToLog( relName );
		CLTATranslStatus::AddToLog( "\r\n" );

		pModel->AddChildModelRef( relName.c_str(), cm.bEmbedded );
		
	} // for create new ChildInfos
}

// ------------------------------------------------------------------------
// set the weight set from the lta to the model
// read in :
// (anim-weightsets (
//   (anim-weightset (name "name" ) (weights ( a b c ... ))
//   .. 
// ))	
// ------------------------------------------------------------------------
static
void cmd_SetWeightSets( CLTANode * pnroot, Model *pModel, CLTATranslStatus &status )
{

	CLTANode *anim_ws = CLTAUtil::FindList(pnroot, "anim-weightsets");
	
	// if anim-weightsets does not exists check for add-animweightsets ... 
	// if that's not there either move on.
	if( anim_ws == NULL)
	{
		anim_ws = CLTAUtil::FindList( pnroot, "add-animweightsets" );
		if( anim_ws == NULL )
			return ;
	}
	

	anim_ws = anim_ws->GetElement(1) ; // cdr on list 

	 
//	pModel->m_WeightSets.SetSize2(anim_ws->GetNumElements(), pModel->GetAlloc() );

	for( int iWsCnt = 0 ; iWsCnt < (int)anim_ws->GetNumElements() ; iWsCnt++ )
	{
		const char *name = NULL ;
		CLTANode *wspn ;
		CLTANode *pn ;

		wspn = anim_ws->GetElement( iWsCnt );

		pn = CLTAUtil::FindList(wspn, "name");
		name = pn ? pn->GetElement(1)->GetValue() : NULL;

		pn = CLTAUtil::FindList( wspn, "weights" );

		if( pn ) 
			pn = pn ->GetElement(1) ; // cdr the weights lst

		WeightSet* pWtSet = new WeightSet( pModel ) ;

		pWtSet->SetName( name );
		int nWeights = pn->GetNumElements();

		pWtSet->m_Weights.SetSize(nWeights);


		for( int iwsvals = 0 ; iwsvals < (int)pn->GetNumElements() ; iwsvals++ )
		{
			float val = GetFloat( pn->GetElement(iwsvals) );
			pWtSet->m_Weights[ iwsvals ] = val ;
		}
		
		if( pModel->NumNodes() != pWtSet->m_Weights.GetSize() )
		{
			
			status.AddToLog( string("Error adding Weight set.") + "\r\n");
			char err_str[256];
			sprintf(err_str,"Weight set \"%s\" node mismatch  ", pWtSet->GetName() );
			status.AddToLog( string("\t") + string(err_str) + "\r\n");
		}

		pModel->AddWeightSet( pWtSet );
	}

}


// ------------------------------------------------------------------------
// for every anim-binding in the lta set the model- anim data to it
// (anim-bindings  (
//    (anim-binding (name "name" ) (dims ( x y z ) ) (translation ( x y z )) (interp-time x))
// )
// ------------------------------------------------------------------------
static
void cmd_SetAnimBindings( CLTANode *pnroot, Model *pModel, CLTATranslStatus &status )
{
	CLTANode *anim_bindings = CLTAUtil::FindList(pnroot, "anim-bindings" );
	
	if( anim_bindings )
	{
		anim_bindings = anim_bindings->GetElement(1) ; // cdr the node

		if( anim_bindings )
		{
			for( int iCurBind = 0 ; iCurBind < (int)anim_bindings->GetNumElements() ; iCurBind++ )
			{
				const char	*model_anim_name  = NULL ;
				const char  *weight_set_name  = NULL ;

				LTVector dim( 0.0f , 0.0f , 0.0f);
				LTVector trans( 0.0f , 0.0f , 0.0f);
				LTVector rot( 0.0f , 0.0f , 0.0f);
				uint32   interp_time = LTA_DEFAULT_ANIM_INTERP_TIME  ; 
				float vis_radius = 100.0f;

				CLTANode *abPN = anim_bindings->GetElement(iCurBind);
				CLTANode *tmp ;
				
				// slurp up data 
				// get (name "name")
				model_anim_name = NULL ;
				tmp = CLTAUtil::ShallowFindList( abPN, "name"); 
				if( tmp  && tmp->GetElement(1)->IsString() )
				{
					model_anim_name = tmp->GetElement(1)->GetValue();
				}
				else {
					continue ; // why bother, bad name 
				}

				// get (dims ( x y z ))
				tmp = CLTAUtil::ShallowFindList( abPN, "dims" ); 
				if( tmp )
				{
					tmp = tmp->GetElement(1);
					LTA::ParseVector( tmp, &dim.x, 3);				
				}

				tmp = CLTAUtil::ShallowFindList( abPN, "visible-radius" );
				if( tmp )
				{
					tmp = tmp->GetElement(1);
					LTA::ParseVector( tmp, &vis_radius, 1 );
				}

				tmp = CLTAUtil::ShallowFindList( abPN, "translation" );
				if( tmp )
				{
					tmp = tmp->GetElement(1);
					LTA::ParseVector( tmp, &trans.x, 3);				
				}

				tmp = CLTAUtil::ShallowFindList( abPN, "rotation" );
				if( tmp )
				{
					tmp = tmp->GetElement(1);
					LTA::ParseVector( tmp, &rot.x, 3);
				}

				tmp = CLTAUtil::ShallowFindList( abPN, "interp-time" );
				if( tmp )
				{
					interp_time = atoi( tmp->GetElement(1)->GetValue() );
				}

				// get associated weight set if there's one
				tmp = CLTAUtil::ShallowFindList( abPN, "weight-set");
				if( tmp )
				{
					weight_set_name = tmp->GetElement(1)->GetValue() ;
				}


				//- spit 
				uint32 index ;
				AnimInfo *anim_info = pModel->FindAnimInfo( (char*)model_anim_name, pModel, &index );

				if( anim_info == NULL )
				{
					// woops... no model anim
					continue ;
				}

				if( anim_info->m_pAnim )
					anim_info->m_pAnim->m_InterpolationMS = interp_time ;
				anim_info->m_pAnim->m_vDims = dim ;
				anim_info->m_pAnim->m_fVisRadius = vis_radius ;
				anim_info->m_pAnim->m_vTranslation = trans ;
				anim_info->m_pAnim->m_vRotation = rot ;

				if( weight_set_name != NULL ) 
				{
					uint32 index ;
					WeightSet *WtSet = pModel->FindWeightSet( (char*)weight_set_name, &index );
					
					if(WtSet && anim_info->m_pAnim)
					{
						anim_info->m_pAnim->m_ModelEditWeightSet = index ;
					}
				}
				// ok, next one
			}// for each binding

		}// if there's a bindings list
	}// if there's a binding node
}

// ------------------------------------------------------------------------
// : (set-node-flags ( ("node-name" flag) ("node-name" flag ) ))
// ------------------------------------------------------------------------
static
void cmd_SetNodeFlags( CLTANode *pnroot, Model *pModel, CLTATranslStatus &status )
{

	CLTANode *node_flags = CLTAUtil::FindList(pnroot, "set-node-flags" );
	
	if( node_flags == NULL )
		return ;

	node_flags = node_flags->GetElement(1) ;

	if( node_flags->GetNumElements() > 0)
	{
		for( int iNode = 0 ;iNode < (int)node_flags->GetNumElements() ; iNode++ )
		{
			ModelNode *pNode ;
			CLTANode *n_f_pair = node_flags->GetElement( iNode ) ;
			const char *str = n_f_pair->GetElement(0)->GetValue();
			int value = atoi(n_f_pair->GetElement(1)->GetValue());

			pNode = pModel->FindNode( str );
			pNode->m_Flags = value ;
		}
	}
}


// ------------------------------------------------------------------------
// cmd_ApplyCreateLodGroup. 
// apply the create-lod-group command from the lta file to the model db.
// returns 0 on no-work.
//         1 on ok.
// ------------------------------------------------------------------------
static uint32
cmd_ApplyCreateLodGroup(CLTANode *cmd_root, 
						Model    *pModel, 
						CMoArray<PieceLOD*,NoCache> & PieceList,
						CLTATranslStatus & status )
{
	CLTANode *clg = CLTAUtil::FindList(cmd_root, "lod-groups");
	uint32 i, model_piece_cnt = 0 ;
	
	// no lod groups jump out 
	if( clg == NULL ) 
		return 0;

	status.AddToLog("Assembling custom LODS\r\n");

	clg = clg->GetElement(1); // get the list 

	pModel->m_Pieces.SetCacheSize( clg->GetNumElements() );

	// for every lod group
	for( uint32 list_elem = 0 ; list_elem < clg->GetNumElements() ; list_elem++)
	{
		string grp_name ;
		vector<float> dists ;
		vector<string> names ;
		CLTANode *create_lod_grouppn, *distspn, *shapespn;
		
		// ------------------------------------------------------------------------
		// parse the create-lod-group node.
		// ------------------------------------------------------------------------

		// get (create-lod-group) node
		create_lod_grouppn = clg->GetElement(list_elem);
		// get the lod group name
		grp_name = create_lod_grouppn->GetElement(1)->GetValue();
		status.AddToLog(grp_name + "\r\n");

		// get the lod-dist node
		distspn				= CLTAUtil::ShallowFindList(create_lod_grouppn, "lod-dists");
		shapespn			= CLTAUtil::ShallowFindList(create_lod_grouppn, "shapes");
	
		if( distspn && shapespn )
		{
			distspn = distspn->GetElement(1); // pop the data list 
			shapespn = shapespn->GetElement(1); // pop the data list 

			// get the dist&shape values
			for( uint32 j = 0 ; j <distspn->GetNumElements() ; j++ )
			{
				dists.push_back( GetFloat( distspn->GetElement(j) ));
				names.push_back( shapespn->GetElement(j)->GetValue() );
			}
		}
		else 
		{
			// error ; need both dists and shapes 
		}
		
		// ------------------------------------------------------------------------
		// Transfer the parsed data to model data-base.
		// Go through the pieces. Find the piece-lod that matches the lod group 
		// name. Then go through all the names in the lod group, getting
		// the pieces out of the master list and adding them to the model-piece.
		// ------------------------------------------------------------------------
		
		ModelPiece *model_piece = new ModelPiece(pModel );
		model_piece->SetName( grp_name.c_str());

		model_piece->m_LODs.SetCacheSize(names.size());

		// find the lod geoms that belong to this piece, addit it the model-piece
		for( uint32 ilod = 0 ; ilod < names.size() ; ilod++ )
		{
			//see if we have a NULL LOD, in which case we can just add our own 0 vert LOD
			if(stricmp(names[ilod].c_str(), "NULL") == 0)
			{
				//it is a null LOD piece, so just add a dummy one
				model_piece->AddNullLOD(dists[ilod]);
				continue;
			}

			PieceLOD *pLOD =NULL ;
			
			// search for the lod-geom by name in the list of all already read-in shapes.
			// if a piece is null, then its been used.
			for( i = 0 ; i < PieceList.GetSize() ; i++ )
			{
				if( PieceList[i] != NULL &&
					strcmp(names[ilod].c_str(), PieceList[i]->GetName()) == 0)
				{
					pLOD = PieceList[i];
					// we've transfered the piece over to the model-piece db. 
					// Remove it from the list.
					PieceList[i] = NULL ;
					break;
				}
			}
			if (!pLOD)
			{
				status.AddToLog("WARNING: Could not find SHAPE " + names[ilod] + " for group " + grp_name);
			}
			else
			{
				model_piece->AddLOD(*pLOD,dists[ilod]);
				delete pLOD;
			}
		}

		// add the new model piece to the model data-base.
		pModel->m_Pieces.Append( model_piece );	
	}// endfor

	status.AddToLog(" done ");
	return 1; 
}

// ------------------------------------------------------------------------
// apply modifiers
// apply stuff from the on_load_cmds node.
// ------------------------------------------------------------------------
static 
void ApplyModifiers( CLTANode *pnroot, Model *pModel, bool bChildRefs=false )
{
	CLTATranslStatus status ;
	
	status.reset();
	CLTATranslStatus::AddToLog( "Apply Sockets\r\n");
	cmd_ApplyAddSockets( pnroot, pModel, status );

	if( status != status.OK )
	{
		status.OnError("ApplyModifiers Failed");
		//return ;
	}

	status.reset();
	CLTATranslStatus::AddToLog( "ChildModels:\r\n------------------------\r\n");

	// if we are loading in the child models as references do so, otherwise
	// really load them up.
	if( bChildRefs )
		cmd_ApplyAddChildModelsAsReferences( pnroot, pModel, status );
	else
		cmd_ApplyAddChildModels( pnroot, pModel, status );
	
	if( status != status.OK )
	{
		status.OnError("Failed To Load ChildModels");
		// This is really ok, so we failed to load childmodels...
		// they probably weren't there.
		//return ;
	}

	CLTATranslStatus::AddToLog( "\r\n------------------------\r\n");

	status.reset();
	CLTATranslStatus::AddToLog( "Setting AnimBindings\r\n");
	cmd_SetAnimBindings( pnroot, pModel, status  );

	if( status != status.OK )
	{
		status.OnError( "ApplyModifiers Failed");
		//return ;
	}

	status.reset();
	CLTATranslStatus::AddToLog( "Setting Weights Sets\r\n");
	cmd_SetWeightSets( pnroot, pModel, status );
	 
	if( status != status.OK )
	{
		status.OnError( "cmd_SetWeightSets Failed");
		//return ;
	}

	status.reset();
	CLTATranslStatus::AddToLog( "Setting Model Node Flags.\r\n" );

	cmd_SetNodeFlags( pnroot, pModel, status );

	if( status != status.OK )
	{
		status.OnError( "cmd_SetNodeFlags Failed");
		return ;
	}
}



// ------------------------------------------------------------------------
// apply modifiers
// apply stuff from the on_load_cmds node that's needed. Don't 
// bother with things that are not going to be seen/used.
// ------------------------------------------------------------------------
static 
void ApplyChildModelModifiers( CLTANode *pnroot, Model *pModel )
{
	CLTATranslStatus status ;

	//cmd_ApplyDeformers( pnroot, pModel, status) ;
	//status.AddToLog( "deformers\r\n");
	//if( status != status.OK )
	//{
		//status.OnError("ApplyModifiers Failed");
		//return ;
	//}
	
	//status.reset();
	//CLTATranslStatus::AddToLog( "Building LOD\r\n");
//
	//cmd_BuildLOD( pnroot, pModel, status );
//
	//if( status!= status.OK ) 
	//{
		//status.OnError("ApplyModifiers Failed");
		//return ;
	//}
	
	status.reset();
	CLTATranslStatus::AddToLog( "Apply Sockets\r\n");
	cmd_ApplyAddSockets( pnroot, pModel, status );

	if( status != status.OK )
	{
		status.OnError("ApplyModifiers Failed");
		return ;
	}

	//status.reset();
	//CLTATranslStatus::AddToLog( "ChildModels\r\n");
//
	//cmd_ApplyAddChildModels( pnroot, pModel, status );
//
	//if( status != status.OK )
	//{
		//status.OnError("ApplyModifiers Failed");
		//return ;
	//}


	status.reset();
	CLTATranslStatus::AddToLog( "AnimBindings\r\n");
	cmd_SetAnimBindings( pnroot, pModel, status  );

	if( status != status.OK )
	{
		status.OnError( "ApplyModifiers Failed");
		return ;
	}

	status.reset();
	CLTATranslStatus::AddToLog( "Set Weights Sets\r\n");
	cmd_SetWeightSets( pnroot, pModel, status );
	 
	if( status != status.OK )
	{
		status.OnError( "ApplyModifiers Failed");
		return ;
	}
}


// ------------------------------------------------------------------------
// ParseTreeToModel
// notes :
// 1. convert the parse tree to an lt model 
// The hierarchy node is not a node in itself, its the model. 
// 2. we're doing something funky here, if the hierarchy has more than 
// one child, then the siblings of the first node in the list becomes
// its children. 
// ------------------------------------------------------------------------
static
void ParseTreeToModel(	MetaModel & metaModel, 
						CLTANode *pnroot, CLTANode *load_modifiers,
						Model      *pModel,
						bool       bChildModel,
						CLTATranslStatus &status )
{
	int i ;
	
	CLTATranslStatus::AddToLog( "Creating Model \r\n" );
	
	// Convert hierarchy nodes from lta in memory format to lt-model 
	CLTATranslStatus nstat ;
	LTMatrix mIdentity;
	mIdentity.Identity();
	NodeToModelNode( metaModel.rootNode , pModel->GetRootNode(), nstat, mIdentity );

	if( nstat.m_status != nstat.OK )
	{
		nstat.OnError( "->NodeToModelNode error " );
		return ;
	}

	// required for later processing, sets up flatlists and such.
	pModel->PrecalcNodeLists(true);

	// ------------------------------------------------------------------------
	//  Process animation sets into ModelAnims, stick them into new LT model.
	// ------------------------------------------------------------------------
	vector<ModelAnim*> vAnimsToAdd ;
	CLTATranslStatus::AddToLog( "Creating AnimNodes \r\n" );

	for( uint32 ai = 0 ; ai < metaModel.NumAnimSets() ; ai++ )
	{
		ModelAnim *pAnim = new ModelAnim(pModel);
		vAnimsToAdd.push_back( pAnim );

		pAnim->GetRootNode()->m_pNode = pModel->GetRootNode() ;
		AnimSetToModelAnim( metaModel, ai, pAnim );
	}

	// Add the collected 
	// after collecting anims add it to model 
	for( i = 0 ; i < (int)vAnimsToAdd.size() ; i++ )
	{
		ModelAnim *pAnim = vAnimsToAdd[i] ;
		if(	pModel->AddAnim(pAnim, pModel->GetSelfChildModel()) == NULL )
		{
			MessageBox(NULL, "ERROR ADDING ANIM", "in ParseTreeToModel",MB_OK);
		}
	}

	if( !bChildModel )
	{
		// ------------------------------------------------------------------------
		// shapes to pieces 
		int nPieces = metaModel.shapes.size();
		PieceLOD *pLOD;

		// shapes read in, used to assemble explict lod groups.
		CMoArray<PieceLOD*,NoCache> PieceList ;

		PieceList.SetSizeInit(nPieces, LTNULL );

		CLTATranslStatus shp2pce_stat ;
		CLTATranslStatus::AddToLog( "Creating Pieces \r\n" );
		// convert each shape into a piece.
		for( i = 0 ; i < nPieces ; i++ )
		{
			pLOD = new PieceLOD;
			if( !pLOD )
			{
				status.m_status = status.FAIL ;
				status.m_msg    = " out of mem ... " ;
				status.OnError("CRITICAL ERROR");
				return ;
			}
			pLOD->Init(pModel);
			PieceList[i] = pLOD ;
			bool bGenNorms = false;
			ShapeToPiece(metaModel.shapes[i], pLOD, bGenNorms, shp2pce_stat);
			
			if( shp2pce_stat.m_status != CLTATranslStatus::OK )
			{
				shp2pce_stat.OnError("error converting shape to piece " );
				
				return ;
			}
			if( bGenNorms )
			{
				gn_BuildModelVertexNormals( pLOD );
			}
		}

		// get the deformers for each peice from the on load commands.
		cmd_ApplyDeformers( load_modifiers, pModel, PieceList, status) ;
		status.AddToLog( "Applying Deformers\r\n");

		if( status != status.OK )
		{
			status.OnError("ApplyDeformers Failed",false);
			status.reset();
		}

		// reshuffle the pieces based on the create-lod-group load command.
		if(load_modifiers == NULL || 
			cmd_ApplyCreateLodGroup( load_modifiers, pModel, PieceList, status ) == 0)
		{
			// if we didn't do this, then set up parser to manage the procedural build-lod.
			//allocate space for pieces
			if(!pModel->m_Pieces.SetSizeInit(nPieces, LTNULL ) )
			{
				status.m_status = status.FAIL ;
				status.m_msg    = " out of mem ... " ;
				status.OnError("CRITICAL ERROR");
				return ;
			}
			// turn the shapes into model piece with the shape as the first lod
			for( i = 0 ; i < nPieces ; i++ )
			{
				pModel->m_Pieces[i] = new ModelPiece(pModel );
				pModel->m_Pieces[i]->SetName( PieceList[i]->GetName() );
				pModel->m_Pieces[i]->AddLOD( *PieceList[i], 0.0f );
				delete PieceList[i];
			}
		}
	}

	// must do this flatten (create index arrays) for anims
	pModel->PrecalcNodeLists(true);
	pModel->BuildChildNodeMaps();

	pModel->m_bExcludeGeom    = metaModel.m_ToolsInfo.m_bExcludeGeom ;
	pModel->m_CompressionType = metaModel.m_ToolsInfo.m_CompressionType ;
	pModel->m_fMinBoneWeight  = metaModel.m_ToolsInfo.m_fMinBoneWeight ;
	pModel->m_fAdditiveVisibleRadius = metaModel.m_ToolsInfo.m_fAdditiveVisibleRadius ;
}


// ------------------------------------------------------------------------
// Read one (node-shape-list ...) entry: the node's physics properties and shapes.
// ------------------------------------------------------------------------
static void ReadNodePhysics(Model* pModel, CLTANode* pEntry)
{
	CLTANode* pName = CLTAUtil::ShallowFindList(pEntry, "node-name");
	if (!pName)
		return;

	ModelNode* pNode = pModel->FindNode(PairCdr(pName));
	if (!pNode)
		return;

	pNode->m_Physics.Read(pEntry);

	CLTANode* pShapes = CLTAUtil::ShallowFindList(pEntry, "node-shapes");
	if (!pShapes)
		return;

	for (uint32 i = 1; i < pShapes->GetNumElements(); ++i)
	{
		CLTANode* pShape = pShapes->GetElement(i);
		if (IsNamedList(pShape, "physics-shape"))
			pNode->m_Physics.ReadShape(pShape);
	}
}

// ------------------------------------------------------------------------
// Read the model-level physics data once the model's node list is available.
// ------------------------------------------------------------------------
static void ReadModelPhysics(Model* pModel, CLTANode* pRoot)
{
	CLTANode* pModelNode = CLTAUtil::ShallowFindList(pRoot, "lt-model-0");
	if (!pModelNode)
		return;

	CLTANode* pPhysics = CLTAUtil::ShallowFindList(pModelNode, "model-physics");
	if (!pPhysics)
		return;

	CLTANode* pProperties = CLTAUtil::ShallowFindList(pPhysics, "physics-properties");
	if (pProperties)
		pModel->m_Physics.ReadProperties(pProperties);

	CLTANode* pShapes = CLTAUtil::ShallowFindList(pPhysics, "physics-shapes");
	if (pShapes)
	{
		for (uint32 i = 1; i < pShapes->GetNumElements(); ++i)
		{
			CLTANode* pEntry = pShapes->GetElement(i);
			if (IsNamedList(pEntry, "node-shape-list"))
				ReadNodePhysics(pModel, pEntry);
		}
	}

	CLTANode* pConstraints = CLTAUtil::ShallowFindList(pPhysics, "physics-constraints");
	if (pConstraints)
	{
		for (uint32 i = 1; i < pConstraints->GetNumElements(); ++i)
		{
			CLTANode* pEntry = pConstraints->GetElement(i);
			if (IsNamedList(pEntry, "constraint"))
				pModel->m_Physics.ReadConstraint(pEntry);
		}
	}

	CLTANode* pWeightSets = CLTAUtil::ShallowFindList(pPhysics, "physics-weight-sets");
	if (pWeightSets)
		pModel->m_Physics.ReadWeightSets(pModel, pWeightSets);
}

// ------------------------------------------------------------------------
// Model = ltaModelLoad( instream , allocation )
// ------------------------------------------------------------------------
Model*  ltaModelLoad( CLTAReader & InFile , bool bChildRefs )
{
	MetaModel  *metaModel = new MetaModel;
	CLTATranslStatus status ;	
	
	if( !InFile.IsValid() )
	{
		cerr << " error opening file " << endl;
		return NULL ;
	}

	CLTATranslStatus::AddToLog("loading lta file\r\n");

	//load the file into a tree
	CLTALoadOnlyAlloc Allocator(1024 * 256);

	CLTANode ModelFile;
	if(CLTANodeReader::LoadEntireFile( InFile, &ModelFile, &Allocator) == false)
	{
		return NULL;
	}

	// Create The meta model from the parse tree
	LTA::InitMetaModelFromPN( *metaModel, &ModelFile, status );
	if ( status != status.OK )
		return NULL;

	// NOTE: Assumes first element is the type lt-model-0
	Model *pModel = new Model() ;
	
	if( pModel == NULL ) 
	{
		return NULL ;
	}

	// get the on load commands from parse tree.
	CLTANode *on_load_cmds = CLTAUtil::FindList( &ModelFile, "on-load-cmds");

	// converter the meta model into the lt internal format.
	ParseTreeToModel( *metaModel, &ModelFile,on_load_cmds, pModel , false, status );
	ReadModelPhysics(pModel, &ModelFile);

	// apply modifiers.
	if( on_load_cmds != NULL )
		ApplyModifiers( on_load_cmds, pModel, bChildRefs );

	if( status != status.OK  )
	{
		status.OnError(" error Reading in LTA file " );
		return NULL;
	}

	CLTATranslStatus::AddToLog( "--- done --- \r\n" );

	delete metaModel;

	//clean up the LTA 
	ModelFile.Free(&Allocator);
	Allocator.FreeAllMemory();

	return pModel;
}


// ------------------------------------------------------------------------
// Model = ltaModelLoad( instream , allocation )
// creates a new model from an lta file.
// ------------------------------------------------------------------------
Model*  ltaModelLoad( const char * filename, bool bChildRefs  )
{
	CLTAReader InFile;
	InFile.Open(filename, CLTAUtil::IsFileCompressed(filename));

	if( !InFile.IsValid() )
	{
		CLTATranslStatus status ;
		status << " could not open model file : " ;
		status << filename ;
		status.OnError( "ltaModelLoad",0);
		return NULL ;
	}

	Model *pModel = ltaModelLoad(InFile, bChildRefs);
	if (pModel)
		pModel->SetFilename(filename);

	return pModel;

}


// ------------------------------------------------------------------------
// ltaLoadChildModel
// Child models don't need to be as complete as main models.
// so all we're going to load is the base model and some of the anim bindings.
// returns NULL if some sort of error has occured
// this is a little redundant but what is programming really but the unwinding of the great mystery which curls uppon
// itself like a snake in its lair, 
// ------------------------------------------------------------------------
Model *ltaLoadChildModel( const char* filename  )
{
	MetaModel  *metaModel = new MetaModel;
	CLTATranslStatus status ;	

	//the allocator for the child model
	CLTALoadOnlyAlloc Allocator(1024 * 256);

	CLTANode ModelFile;
	
	if( CLTANodeReader::LoadEntireFile(filename, CLTAUtil::IsFileCompressed(filename), &ModelFile, &Allocator) == false)
	{
		status.m_msg = "could not open file " ;
		status.m_msg += filename ;
		status.OnError("Opening ChildModel",0);
		delete metaModel ;
		return NULL ;
	}
		
	Model *pModel = new Model() ;
	
	if( pModel == NULL )
	{
		status.m_msg ="Error : Out of memory, failed new in ltaLoadChildModel";
		status.OnError("ltaLoadChildModel",0);
		delete metaModel ;
		return NULL ;
	}

	LTA::InitMetaModelFromPN(*metaModel, &ModelFile, status);

	// on load commands 
	// important ...
	CLTANode *on_load_cmds = CLTAUtil::FindList( &ModelFile, "on-load-cmds");

	ParseTreeToModel( *metaModel, &ModelFile,on_load_cmds, pModel , true, status );

	if( status != status.OK  )
	{
		status.OnError(" error Reading in LTA file " );
		
		delete metaModel ;
		return NULL;
	}

	// on load commands 
	// important ...
	if( on_load_cmds )
		ApplyChildModelModifiers( on_load_cmds, pModel );
	else { status.AddToLog("WARNING: lta file contains no on-load-cmds node.\n\r");}

	delete metaModel ;

	ModelFile.Free(&Allocator);
	Allocator.FreeAllMemory();

	return pModel;

}
////////////////////////////////////////////////////////////////////////////////////////////////
