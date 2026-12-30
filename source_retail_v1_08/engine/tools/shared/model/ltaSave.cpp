// ------------------------------------------------------------------------
// lithtech (c) 2000
// all rights reserved.
//
// lta saver 
// takes current memory image and saves it out as an lta file.
// keep this file as independent as possible from LT apps and tools
// we want to be able to use this file any where in the LT program space.
// ------------------------------------------------------------------------
#pragma warning (disable:4786)

#include "bdefs.h"
#include "ltaSave.h"
#include "model.h"
#include "ltamgr.h"
#include "assetlibrarysource.h"
#include "projectdirinfo.h"
#include <fstream>
#include <shlwapi.h>

using namespace std ;


void PrettyPrint( ostream & os,  CLTANode * node, int depth );

// (set-node-flags ( ( "name" flag ) ( "name" flag ) ) )

// ------------------------------------------------------------------------
// 
// ------------------------------------------------------------------------
const int kIsString = 1;



void list_build_add( CLTANodeBuilder & lb, unsigned long val )
{
	static char buf[2048];
	LTSNPrintF(buf, LTARRAYSIZE(buf), "%u", val);
	lb.AddValue(buf);
}

static CLTADefaultAlloc m_DefaultAlloc ;

// a node builder that writes real numbers as text (the name is ours)
class CModelNodeBuilder : public CLTANodeBuilder
{
public:
	CModelNodeBuilder(ILTAAllocator* pAllocator) : CLTANodeBuilder(pAllocator) {}

	bool AddValue(const char* pszValue, bool bString = false)	{ return CLTANodeBuilder::AddValue(pszValue, bString); }
	bool AddValue(int32 nVal)									{ return CLTANodeBuilder::AddValue(nVal); }
	bool AddArray(float* pfVal, uint32 nArrSize)				{ return CLTANodeBuilder::AddArray(pfVal, nArrSize, true); }
};

// ------------------------------------------------------------------------
// CLTA_ModelExport
// 
// ------------------------------------------------------------------------
class CLTA_ModelExport {

    int foo;


	Model *m_pModelToExport ;
	CLTANode root ;


	// build sections
	CModelNodeBuilder m_ModelListBuild ;
	CModelNodeBuilder m_OnLoadCmds ;
	CModelNodeBuilder m_AnimBindings ;
	CModelNodeBuilder m_DeformerSpace ;
	CModelNodeBuilder m_FinalBuilder ;
	

public :
	CLTA_ModelExport()
		:m_ModelListBuild(&m_DefaultAlloc),
		m_OnLoadCmds(&m_DefaultAlloc),
		m_AnimBindings(&m_DefaultAlloc),
		m_DeformerSpace(&m_DefaultAlloc),
		m_FinalBuilder(&m_DefaultAlloc){}

	~CLTA_ModelExport() {
	}

	//CLTA_ModelExport() :
		//m_ModelListBuild(&m_Allocator),
		//m_OnLoadCmds(&m_Allocator),
		//m_AnimBindings(&m_Allocator),
		//m_DeformerSpace(&m_Allocator),
		//m_FinalBuilder(&m_Allocator)
	//{
	//}

	// accessor 
	CLTANodeBuilder &GetBuilder() { return m_FinalBuilder ; }

	// export process calls 


	// begin export process 
	void Begin(Model *pTargetModel)
	{
		m_pModelToExport = pTargetModel ;

		if( m_pModelToExport->NumAnims() )
		{
			m_AnimBindings.Push("anim-bindings");
			m_AnimBindings.Push();
		}
			
		
		// if err == 1 ; we screwed up.
	}


	// end export process
	void End()
	{
		if( m_pModelToExport->NumAnims() )
		{
			m_AnimBindings.Pop();
			m_AnimBindings.Pop();
		}

		CModelNodeBuilder CmdsBuilder(&m_DefaultAlloc);

		CmdsBuilder.Push("on-load-cmds");
		CmdsBuilder.Push();
		CmdsBuilder.MoveElements(m_AnimBindings);
		CmdsBuilder.MoveElements(m_OnLoadCmds);
		CmdsBuilder.MoveElements(m_DeformerSpace);

		m_FinalBuilder.MoveElements(CmdsBuilder);
		m_FinalBuilder.MoveElements(m_ModelListBuild);

	
	}


	void FreeParseNodes()
	{
		m_ModelListBuild.AbortBuild();
	}
	
	// ------------------------------------------------------------------------
	// Top LEVEL 
	// pieces to shapes
	// ------------------------------------------------------------------------
	void Build_LTA_ShapesPN(  )
	{
		//CLTANodeBuilder m_DeformerCmds;
		//m_ModelListBuilds.createListBuilderFromCurrentPN( m_DeformerCmds ) ;

		for( int i = 0; i < (int)m_pModelToExport->m_Pieces.GetSize() ; i++ )
		{
			Piece_To_ShapePN( m_ModelListBuild, m_pModelToExport->m_Pieces[i] );
		}
	}

	// ------------------------------------------------------------------------
	// Top Level 
	// ------------------------------------------------------------------------
	void Build_LTA_HierarchyPN( )
	{
        m_OnLoadCmds.Push("set-node-flags");
        m_OnLoadCmds.Push();
        
		m_ModelListBuild.Push("hierarchy");
			m_ModelListBuild.Push("children");
			m_ModelListBuild.Push();

			ModelNode *RootNode = m_pModelToExport->GetRootNode();
			if( RootNode  )
			{
					ModelNode_To_TransformPN( m_ModelListBuild, RootNode );
			
			}

			m_ModelListBuild.Pop(); // children list
		m_ModelListBuild.Pop(); // children
		m_ModelListBuild.Pop(); // hierarchy

        m_OnLoadCmds.Pop();
        m_OnLoadCmds.Pop();
        
	}

	// make the tool info node.
	void Build_Tool_Info()
	{
		m_ModelListBuild.Push("tools-info");
		m_ModelListBuild.Push();
		
		m_ModelListBuild.Push("compile-options");
		m_ModelListBuild.Push();

		m_ModelListBuild.Push("compression-type");
		m_ModelListBuild.AddValue( (int32)m_pModelToExport->m_CompressionType );
		m_ModelListBuild.Pop();

		m_ModelListBuild.Push("exclude-geom");
		m_ModelListBuild.AddValue( (int32)m_pModelToExport->m_bExcludeGeom );
		m_ModelListBuild.Pop();

		m_ModelListBuild.Push("min-bone-weight");
		m_ModelListBuild.AddTextValue( m_pModelToExport->m_fMinBoneWeight );
		m_ModelListBuild.Pop();

		m_ModelListBuild.Push("additive-visible-radius");
		m_ModelListBuild.AddTextValue( m_pModelToExport->m_fAdditiveVisibleRadius );
		m_ModelListBuild.Pop();

		m_ModelListBuild.Pop();
		m_ModelListBuild.Pop();

		// tools-info
		m_ModelListBuild.Pop();
		m_ModelListBuild.Pop();
	}

	// ------------------------------------------------------------------------
	// the physics of the model (the name is ours)
	// ------------------------------------------------------------------------
	void Build_LTA_PhysicsPN()
	{
		m_ModelListBuild.Push("model-physics");

			m_ModelListBuild.Push("physics-properties");
				m_pModelToExport->m_Physics.WriteProperties(m_ModelListBuild);
			m_ModelListBuild.Pop();

			m_ModelListBuild.Push("physics-shapes");
			for( uint32 iNode = 0 ; iNode < m_pModelToExport->NumNodes() ; iNode++ )
			{
				ModelNode *pNode = m_pModelToExport->GetNode(iNode);

				m_ModelListBuild.Push("node-shape-list");

					m_ModelListBuild.Push("node-name");
						m_ModelListBuild.AddValue( pNode->GetName(), kIsString );
					m_ModelListBuild.Pop();

					pNode->m_Physics.Write(m_ModelListBuild);

					m_ModelListBuild.Push("node-shapes");
						pNode->m_Physics.WriteShapes(m_ModelListBuild);
					m_ModelListBuild.Pop();

				m_ModelListBuild.Pop();
			}
			m_ModelListBuild.Pop();

			m_ModelListBuild.Push("physics-constraints");
				m_pModelToExport->m_Physics.WriteConstraints(m_ModelListBuild);
			m_ModelListBuild.Pop();

			m_ModelListBuild.Push("physics-weight-sets");
				m_pModelToExport->m_Physics.WriteWeightSets(m_pModelToExport, m_ModelListBuild);
			m_ModelListBuild.Pop();

		m_ModelListBuild.Pop();
	}

	// ------------------------------------------------------------------------
	// AnimSets
	// ------------------------------------------------------------------------
	void Build_LTA_AnimSetsPN()
	{
		// for each model anim export it as an anim set
		for(int i = 0 ;i < (int)m_pModelToExport->m_Anims.GetSize() ; i++ )
		{
			AnimInfo_To_AnimSetPN( m_pModelToExport->m_Anims[i] );
		}

	}

	// ------------------------------------------------------------------------
	// AnimSets
	// ------------------------------------------------------------------------
	void DirectDumpAnimSets( CLTAWriter& OutFile )
	{
		// for each model anim export it as an anim set
		for(int i = 0 ;i < (int)m_pModelToExport->m_Anims.GetSize() ; i++ )
		{
			DirectAnimDump( OutFile ,  m_pModelToExport->m_Anims[i] );
		}

	}

	// ------------------------------------------------------------------------
	//  build the on_load_cmd node
	// ------------------------------------------------------------------------
	void Build_Additional_LTA_OnLoadCmds() 
	{
		Add_Create_lod_group_PN();

		Add_SocketsCmds();

		Add_AddChildCmds();

		Add_WeightSetCmd();
	}


private :

// ------------------------------------------------------------------------
// 	(transform name 
//		(matrix ( () ()()() ) )
//		(children ( ... ) )
//		)
// ------------------------------------------------------------------------

void LTMatrix_To_MatrixPN( CLTANodeBuilder & list_build, LTMatrix & mat )
{
	list_build.Push();
	for( int i = 0 ; i < 4 ; i ++ )
	{
		list_build.Push();
		list_build.AddArray(mat.m[i], 4, true );
		list_build.Pop();
	}
	list_build.Pop();
}

// ------------------------------------------------------------------------
// 	(transform name 

//		(matrix ( () ()()() ) )
//		(children ( ... ) )
//		)
// ------------------------------------------------------------------------
void ModelNode_To_TransformPN( CLTANodeBuilder & list_build, ModelNode *curNode )
{
	list_build.Push("transform");
	list_build.AddValue( curNode->GetName(), kIsString  );

	list_build.Push("matrix");
	LTMatrix_To_MatrixPN( list_build, curNode->GetGlobalTransform() );
	list_build.Pop();// matrix ;

    m_OnLoadCmds.Push();
    m_OnLoadCmds.AddValue( curNode->GetName() , kIsString );
    m_OnLoadCmds.AddValue( (int32)curNode->m_Flags );
    m_OnLoadCmds.Pop();
    
	
	if( curNode->m_Children )
	{
		list_build.Push("children");
		list_build.Push();
		for( int i = 0 ;i < (int)curNode->m_Children.GetSize() ; i++ )
			ModelNode_To_TransformPN( list_build, curNode->m_Children[i] );
		list_build.Pop();// list
		list_build.Pop();//children
	}

	list_build.Pop();
}




// ------------------------------------------------------------------------
// lt-vector -> ( x y z )
// ------------------------------------------------------------------------
inline
void VecList_From_LTVector( CLTANodeBuilder & list_build, LTVector & vec )
{
	list_build.Push();
		list_build.AddArray( &(vec.x) , 3, true );
	list_build.Pop();
}

// ------------------------------------------------------------------------
// float_arryay -> ( x y z )
// ------------------------------------------------------------------------
inline
void VecList_From_FloatArr( CLTANodeBuilder & list_build, float *float_array, int size )
{
	list_build.Push();
		list_build.AddArray( float_array, size, true );
	list_build.Pop();
}



// ------------------------------------------------------------------------
// MeshGeom_From_Piece
// (mesh "name"
		//(vertex  ( ( x y z ) ( x y z )) )
		//(normals ( ( x y z ) ( x y z )) )
		//(uvs     ( ( u v )   ( u v   )) )
		//(tri-fs  ( a b c d e f ))
		//(tex-fs  ( a b c d e f )))
// ------------------------------------------------------------------------
void MeshGeom_From_Piece( CLTANodeBuilder & list_build, 
						  ModelPiece *pPiece,
						  uint32 lod_level,
						  const char *name )
{
	uint32 i;
	char buf[1024];
	PieceLOD *pLOD = pPiece->GetLOD(lod_level);

	list_build.Push("mesh");
		list_build.AddValue( name , kIsString );

		// vertex
		list_build.Push("vertex");
			list_build.Push();
			for( i = 0 ; i < pLOD->m_Verts.GetSize() ; i++ )
			{
				VecList_From_LTVector( list_build, pLOD->m_Verts[i].m_Vec );
			}
			list_build.Pop();

		list_build.Pop();// vertex 

		// Normals
		list_build.Push("normals");
			list_build.Push();
			for( i = 0 ; i < pLOD->m_Verts.GetSize() ; i++ )
			{
				VecList_From_LTVector( list_build, pLOD->m_Verts[i].m_Normal );
			}
			list_build.Pop();
		list_build.Pop();

		// UVs Texture Coords 		
		for( uint32 iUV = 0 ; iUV < 2 ; iUV++ )
		{
			LTSNPrintF(buf, LTARRAYSIZE(buf), "uvs_%d", iUV);
			list_build.Push(buf);
			list_build.Push();
		
			for( i = 0 ; i < pLOD->m_Tris.GetSize() ; i++ )
			{
				for( int cnt = 0 ; cnt < 3 ; cnt++ )
				{
					list_build.Push();
					LTSNPrintF(buf, LTARRAYSIZE(buf), "%f" , pLOD->m_Tris[i].m_UVs[cnt][iUV].tu);
					list_build.AddValue( buf ); 
					LTSNPrintF(buf, LTARRAYSIZE(buf), "%f" , pLOD->m_Tris[i].m_UVs[cnt][iUV].tv);
					list_build.AddValue( buf );
					list_build.Pop();
				}
			}
			list_build.Pop();
			list_build.Pop();
		}

		// Texture triangle face set
		for( uint32 iTexFS = 0 ; iTexFS < 2 ; iTexFS++ )
		{
			LTSNPrintF(buf, LTARRAYSIZE(buf), "tex-fs_%d", iTexFS);
			list_build.Push(buf);
			list_build.Push();
			int tcnt = 0;
			for( i = 0 ; i < pLOD->m_Tris.GetSize() ; i++ )
			{
				for( int cnt = 0 ; cnt < 3 ; cnt++ )
				{
					LTSNPrintF(buf, LTARRAYSIZE(buf), "%d", tcnt);
					list_build.AddValue( buf );
					tcnt++;
				}
			}
			list_build.Pop();
			list_build.Pop();
		}

		// Triangle Face set
		list_build.Push("tri-fs");
			list_build.Push();
			
			for( i = 0 ; i < pLOD->m_Tris.GetSize() ; i++ )
			{
				for( int cnt = 0 ; cnt < 3 ; cnt++ )
				{
					LTSNPrintF(buf, LTARRAYSIZE(buf), "%d" , pLOD->m_Tris[i].m_Indices[cnt]);
					list_build.AddValue( buf );
					
				}
			}
			list_build.Pop();
		list_build.Pop();
	list_build.Pop();// mesh
	
}

	// ------------	------------------------------------------------------------
	// (add-deformer (skel-deformer "name"
	//						(target "shape_name")
	//						(influences ( "node_name" "node_name" ... ))
	//                      (weightsets (  ( i w i w )  ( i w i w) )
	//
    // note this should be fixed a little. influences is the complete set of nodes
    // in the model. It should just be a list of the name of the nodes that 
    // influence the vertex only. This means changing the index of the weights
     // while outputting.
	// ------------	------------------------------------------------------------
	void AddDeformerNode( PieceLOD *pPiece, const char *name, Model *pModel  )
	{
		uint32 i;

		// if this pPiece skip the deformer.
		//if( isVertexAnimPiece( pPiece->GetName()) )
			//return ;

		m_DeformerSpace.Push( "add-deformer" );
			m_DeformerSpace.Push( "skel-deformer");
				m_DeformerSpace.Push( "target");
					m_DeformerSpace.AddValue( name, kIsString ) ;
				m_DeformerSpace.Pop();

			
			m_DeformerSpace.Push("influences" );
				m_DeformerSpace.Push();
				for(  i = 0 ; i < pModel->NumNodes() ; i++ )
				{
					m_DeformerSpace.AddValue( pModel->GetNode(i)->GetName(), kIsString );
				}
				m_DeformerSpace.Pop();
			m_DeformerSpace.Pop();
			

			m_DeformerSpace.Push("weightsets" );
				m_DeformerSpace.Push();
				for(  i = 0 ;i < pPiece->m_Verts.GetSize() ; i++ )
				{
					m_DeformerSpace.Push();
					NewVertexWeight *nvw = pPiece->m_Verts[i].m_Weights;
					for( int j = 0 ; j < pPiece->m_Verts[i].m_nWeights ; j++ )
					{
						m_DeformerSpace.AddValue((int32)nvw[j].m_iNode );
						m_DeformerSpace.AddTextValue( nvw[j].m_Vec[3] );	
					}
					m_DeformerSpace.Pop();
				
				}
				m_DeformerSpace.Pop();
			m_DeformerSpace.Pop(); // weightset
			

			m_DeformerSpace.Pop(); // deformer
		m_DeformerSpace.Pop(); // add-defomrer

		
	}

	// ------------------------------------------------------------------------

	/* Add_Create_lod_group_PN
	;; dump out explicit lod levels for every model piece.
	(create-lod-group "group-name"
		(lod-dists ( 0 100 200 300 ))
		(shapes ("shape1" "shape2" "shape3" )))

	*/
	// ------------------------------------------------------------------------
	void Add_Create_lod_group_PN()
	{

		// go through every piece in the model create a lod group for each
		// indicating the dists at every lod and make up a name for every 
		// shape in the lods group some thing like model_piece_lod#

		m_OnLoadCmds.Push("lod-groups");
		m_OnLoadCmds.Push();
		for( uint32 iPiece = 0 ; iPiece < m_pModelToExport->NumPieces() ; ++iPiece)
		{
			CModelNodeBuilder ShapeNames(&m_DefaultAlloc) ;
			CModelNodeBuilder Distances(&m_DefaultAlloc) ;
			const char *piece_name = m_pModelToExport->GetPiece(iPiece)->GetName();
			char name_buf[256];
			m_OnLoadCmds.Push("create-lod-group");

			m_OnLoadCmds.AddValue( piece_name , kIsString);

			// export the shapes and distances
			ShapeNames.Push("shapes");
			ShapeNames.Push();
			Distances.Push("lod-dists");
			Distances.Push();
			
			for(uint32 iLods = 0;
				iLods < m_pModelToExport->GetPiece(iPiece)->NumLODs();
				++iLods)
			{
				if(m_pModelToExport->GetPiece(iPiece)->GetLOD(iLods)->NumVerts() == 0)
				{
					//we have a NULL LOD piece
					ShapeNames.AddValue("NULL", kIsString);
				}
				else
				{
					if(iLods == 0 )
						LTSNPrintF(name_buf, LTARRAYSIZE(name_buf), "%s",piece_name);
					else 
						LTSNPrintF(name_buf, LTARRAYSIZE(name_buf), "%s_%d",piece_name,iLods-1);
	
					ShapeNames.AddValue(name_buf, kIsString );
				}

				Distances.AddTextValue( m_pModelToExport->GetPiece(iPiece)->GetLODDist(iLods));
			}

			Distances.Pop(); Distances.Pop(); 
			ShapeNames.Pop();ShapeNames.Pop();

			m_OnLoadCmds.AddElement( Distances.DetachHead() );
			m_OnLoadCmds.AddElement( ShapeNames.DetachHead() );
			m_OnLoadCmds.Pop();
		}


		m_OnLoadCmds.Pop(); m_OnLoadCmds.Pop(); // lod-groups

	}

	// ------------------------------------------------------------------------
	// add socket commands 
	// (add-socket (socket "sock_name" 
	//    (parent "node-name")
	//       (pos ( x y z )) 
	//       (quat ( a b c d ))))
	//)
	// ------------------------------------------------------------------------
	void Add_SocketsCmds()
	{
		ModelSocket *pSocket ;

		if( m_pModelToExport->NumSockets() == 0 ) 
			return ;


		m_OnLoadCmds.Push("add-sockets");
		m_OnLoadCmds.Push();				

		for( int i=0; i < (int)m_pModelToExport->NumSockets(); i++)
		{
			pSocket = m_pModelToExport->GetSocket(i );
			m_OnLoadCmds.Push("socket");
					m_OnLoadCmds.AddValue( pSocket->GetName(), kIsString );

					m_OnLoadCmds.Push("parent");
						m_OnLoadCmds.AddValue( m_pModelToExport->GetNode( pSocket->m_iNode )->GetName() , kIsString );
					m_OnLoadCmds.Pop();

					m_OnLoadCmds.Push("pos");
						m_OnLoadCmds.Push();
							m_OnLoadCmds.AddArray( &pSocket->m_Transform.m_vPos.x , 3 );
						m_OnLoadCmds.Pop();
					m_OnLoadCmds.Pop();

					m_OnLoadCmds.Push("quat");
						m_OnLoadCmds.Push();
							m_OnLoadCmds.AddArray( pSocket->m_Transform.m_rRot.m_Quat , 4 );
						m_OnLoadCmds.Pop();
					m_OnLoadCmds.Pop();

					m_OnLoadCmds.Push("scale");
						m_OnLoadCmds.Push();
							m_OnLoadCmds.AddArray( &pSocket->m_Transform.m_fScale , 1 );
						m_OnLoadCmds.Pop();
					m_OnLoadCmds.Pop();
	
				m_OnLoadCmds.Pop(); // socket 
			
		}
		m_OnLoadCmds.Pop(); // list
		m_OnLoadCmds.Pop(); // add-slciet
	}

	

	// ------------------------------------------------------------------------
	// 
	// (add-childmodels (
	//			(child-model (filename "name") (node-relations ( (... )) ))))
	// ------------------------------------------------------------------------
	void Add_AddChildCmds() 
	{

		if( m_pModelToExport->NumChildModels() > 1 )
		{
			m_OnLoadCmds.Push("add-childmodels");
			m_OnLoadCmds.Push();

			// the first child model is self
			for( uint32 iChildModels = 1 ; iChildModels < m_pModelToExport->NumChildModels() ; iChildModels++ )
			{
					ChildInfo *pChildInfo = m_pModelToExport->GetChildModel(iChildModels);

					// skip if the child info is self
					if( LTStrEquals( pChildInfo->m_sFilename.c_str(), "SELF" ) ) 
						continue ;

					m_OnLoadCmds.Push("child-model");
						m_OnLoadCmds.Push("filename" );
						string filename = pChildInfo->m_sFilename ;

						m_OnLoadCmds.AddValue( filename.c_str() , kIsString );
						m_OnLoadCmds.Pop();

						m_OnLoadCmds.Push("embedded");
						m_OnLoadCmds.AddValue( (int32)(pChildInfo->m_bEmbedded ? 1 : 0) );
						m_OnLoadCmds.Pop();

					m_OnLoadCmds.Pop(); // child models
			}

			m_OnLoadCmds.Pop(); // -list 
			m_OnLoadCmds.Pop(); // add childmodels

		}
	}


	// ------------------------------------------------------------------------
	// (add-animweightsets (
	//   (anim-weightset (name "name" ) (weights ( a b c ... ))
	//   .. 
	// ))
	// ------------------------------------------------------------------------
	void Add_WeightSetCmd() 
	{
		if( m_pModelToExport->NumWeightSets() < 1 ) 
			return;


		m_OnLoadCmds.Push("anim-weightsets");
		m_OnLoadCmds.Push();
	
		for( uint32 iWtSet = 0 ; iWtSet < m_pModelToExport->NumWeightSets() ; iWtSet++)
		{
			WeightSet *ws = m_pModelToExport->GetWeightSet( iWtSet );
			//m_OnLoadCmds.Push("weightset");
			m_OnLoadCmds.Push( "anim-weightset");
			m_OnLoadCmds.Push("name" );
			m_OnLoadCmds.AddValue( ws->GetName() , kIsString );
			m_OnLoadCmds.Pop();
			
			m_OnLoadCmds.Push("weights");
			m_OnLoadCmds.Push();
			for( int wtcnt = 0 ; wtcnt < (int)ws->m_Weights.GetSize() ; wtcnt ++ )
			{
				m_OnLoadCmds.AddTextValue( ws->m_Weights[ wtcnt ] );
			}
			m_OnLoadCmds.Pop();
			m_OnLoadCmds.Pop();

			m_OnLoadCmds.Pop();
		}


		m_OnLoadCmds.Pop();
		m_OnLoadCmds.Pop();



	}


	// ------------------------------------------------------------------------
	// (shape "name"
	//		(geometry ... )
	//	    (appearance ... ))
	// ------------------------------------------------------------------------
	void Piece_To_ShapePN( CLTANodeBuilder & list_build, ModelPiece *pPiece )
	{

		// for each lod level in the piece dump out a shape. 
		// the shape name should be the model piece and _lod number appended
		uint32 iLOD;
		const char *piece_name = pPiece->GetName();
		char name_buffer[256];

		for( iLOD = 0 ; iLOD < pPiece->NumLODs() ; ++iLOD )
		{
			PieceLOD *pLOD = pPiece->GetLOD(iLOD);

			list_build.Push( "shape" );

			// make it so that the first shape-name isn't mangled.
			if(iLOD == 0 )
				LTSNPrintF(name_buffer, LTARRAYSIZE(name_buffer), "%s",piece_name);
			else 
				LTSNPrintF(name_buffer, LTARRAYSIZE(name_buffer), "%s_%d",piece_name,iLOD-1);
			
				
			list_build.AddValue( name_buffer, kIsString );


			list_build.Push("geometry");
				MeshGeom_From_Piece( list_build, pPiece, iLOD, name_buffer );
			list_build.Pop();

			list_build.Push( "material-index" );
				list_build.AddValue( (int32)pLOD->m_nMaterialIndex );
			list_build.Pop();
			list_build.Push( "translucent" );
				list_build.AddValue( (int32)(pLOD->m_bTranslucent ? 1 : 0) );
			list_build.Pop();
			list_build.Push( "cast-shadow" );
				list_build.AddValue( (int32)(pLOD->m_bCastShadow ? 1 : 0) );
			list_build.Pop();

			list_build.Pop(); // close shape

			// create deformer node
			AddDeformerNode( pLOD, name_buffer, pPiece->GetModel() );
		}
		
	}





	void KeyFrame_From_ModelAnim(  CLTANodeBuilder &list_build, ModelAnim & model_anim )
	{
		CModelNodeBuilder Times(&m_DefaultAlloc),Value(&m_DefaultAlloc);

		Times.Push("times");
		Times.Push();
		Value.Push("values");
		Value.Push();

		for( int i = 0; i < (int)model_anim.m_KeyFrames.GetSize() ; i++ )
		{
			AnimKeyFrame &pKF = model_anim.m_KeyFrames[i];
			//Times.AddValue( pKF.m_Time );
			list_build_add( Times, pKF.m_Time );
			const char *pString = pKF.GetString();
			Value.AddValue( pString, kIsString );
			//Value.AddValue( (int)pKF.m_KeyType );
		}
		Value.Pop();
		Value.Pop();

		Times.Pop();
		Times.Pop();

		list_build.Push( "keyframe");
		list_build.AddElement(Times.DetachHead());
		list_build.AddElement(Value.DetachHead());
		list_build.Pop();
	}

		// pos quat anim data
	// ( ( (x y z ) ( a b c d ) ) ( ( X y Z ) ( A b c D ) ) ... )
	void GeneratePosQuatPN( CLTANodeBuilder &list_build, AnimNode *pAnimNode )
	{
		list_build.Push(); // list
	
		for( int i = 0 ;i < (int)pAnimNode->m_KeyFrames.GetSize() ; i++ )
		{
			NodeKeyFrame &pKF = pAnimNode->m_KeyFrames[i] ;
			list_build.Push(); // list
			VecList_From_LTVector( list_build, pKF.m_Translation );
			VecList_From_FloatArr( list_build, pKF.m_Quaternion.m_Quat, 4);
			list_build.Pop(); // list

		}

		list_build.Pop(); // list
	}

		// create an anim container from the lt animnode
	void Anim_From_AnimNode( CLTANodeBuilder &list_build, AnimNode *pAnimNode )
	{
		list_build.Push("anim");
		
		list_build.Push("parent");
		list_build.AddValue( pAnimNode->m_pNode->GetName(), kIsString );
		list_build.Pop();

		list_build.Push("frames");

		list_build.Push("posquat");
		
		GeneratePosQuatPN( list_build, pAnimNode );

		list_build.Pop();//posquat
		
		list_build.Pop();// frames
		list_build.Pop();// anim

		// do this for all the children
		for( int i = 0 ;i < (int)pAnimNode->m_Children.GetSize() ; i++ )
			Anim_From_AnimNode( list_build, pAnimNode->m_Children[i] );

	}

	// ------------------------------------------------------------------------
	// 
	// ------------------------------------------------------------------------
	void AnimInfo_To_AnimSetPN( AnimInfo & anim_info )
	{
		// if this anim info node is does not belong to model
		// just move on. The model belongs to a child model.
		if(  (!anim_info.IsParentModel()) )
			return ;

		ModelAnim &model_anim = *(anim_info.m_pAnim) ; // gahrg, ref or deref ptr
				
		m_AnimBindings.Push("anim-binding");
	
		m_AnimBindings.Push("name" );
		m_AnimBindings.AddValue(model_anim.GetName(), kIsString );
		m_AnimBindings.Pop();

		m_AnimBindings.Push("dims");
		m_AnimBindings.Push();
		m_AnimBindings.AddArray(  &model_anim.m_vDims.x , 3 );
		m_AnimBindings.Pop();
		m_AnimBindings.Pop();

		m_AnimBindings.Push("visible-radius");
		m_AnimBindings.Push();
		m_AnimBindings.AddArray(  &model_anim.m_fVisRadius , 1 );
		m_AnimBindings.Pop();
		m_AnimBindings.Pop();

		m_AnimBindings.Push("translation");
		m_AnimBindings.Push();
		m_AnimBindings.AddArray(  &model_anim.m_vTranslation.x , 3 );
		m_AnimBindings.Pop();
		m_AnimBindings.Pop();

		m_AnimBindings.Push("rotation");
		m_AnimBindings.Push();
		m_AnimBindings.AddArray(  &model_anim.m_vRotation.x , 3 );
		m_AnimBindings.Pop();
		m_AnimBindings.Pop();

		m_AnimBindings.Push("interp-time");
		m_AnimBindings.AddValue( (int32)model_anim.m_InterpolationMS );
		m_AnimBindings.Pop();

		if( (model_anim.m_ModelEditWeightSet != INVALID_MODEL_WEIGHTSET) &&  
			( model_anim.m_ModelEditWeightSet < m_pModelToExport->NumWeightSets())   )
		{
			m_AnimBindings.Push("weight-set");
			const char *name = m_pModelToExport->GetWeightSet( model_anim.m_ModelEditWeightSet )->GetName();
			m_AnimBindings.AddValue( name , kIsString);
			m_AnimBindings.Pop();
		}

		// some error reporting here if the weightset number is 
		if(	(model_anim.m_ModelEditWeightSet != INVALID_MODEL_WEIGHTSET) &&  
			m_pModelToExport->NumWeightSets() <= model_anim.m_ModelEditWeightSet )
		{
			char buf[256];
			LTSNPrintF(buf, LTARRAYSIZE(buf), "ERROR: Weight set index %d for anim ", model_anim.m_ModelEditWeightSet);
			CLTATranslStatus::AddToLog(buf);
			CLTATranslStatus::AddToLog(model_anim.GetName());
			CLTATranslStatus::AddToLog("\n\r");
		}

		m_AnimBindings.Pop();
	}


	// ------------------------------------------------------------------------
	// This method dumps out the animation data to out stream without buffering
	// into memory.
	// ------------------------------------------------------------------------
	void DirectAnimDump( CLTAWriter& OutFile, AnimInfo & anim_info )
	{
		// if this anim info node is does not belong to model
		// just move on. The model belongs to a child model.
		if(  (!anim_info.IsParentModel()) )
			return ;
	
		ModelAnim &model_anim = *(anim_info.m_pAnim) ; // gahrg, ref or deref ptr
		
		CModelNodeBuilder list_build(&m_DefaultAlloc) ;
	
		list_build.Push("animset");
		list_build.AddValue( model_anim.GetName() , kIsString );
		

		list_build.Push("keyframe" );
		KeyFrame_From_ModelAnim( list_build, model_anim );
		list_build.Pop( );
	
		list_build.Push("anims");
		list_build.Push();// list

		Anim_From_AnimNode( list_build, model_anim.GetRootNode() );
		

		list_build.Pop();// list
		list_build.Pop();// anims
		
		list_build.Pop(); // close out animset
		
		CLTANode* pRoot = list_build.DetachHead();

		// dump to output buffer the animation
		CLTANodeWriter::SaveNode( pRoot, &OutFile );

        m_DefaultAlloc.FreeNode(pRoot);
//		list_build.GetAllocator()->FreeNode( pRoot );
	}

}; // class end


// ------------------------------------------------------------------------
// the resources that the model needs, for the asset library
// ------------------------------------------------------------------------
static bool SaveDependencyLTA( CLTAWriter& OutFile, Model *pExportModel, const CProjectDirInfo& ProjectDirInfo )
{
#line 1170
	LTASSERT( pExportModel, "Invalid model pointer" );
	if( !pExportModel )
		return false;

	CAssetLibrarySource AssetLibrary;

	CAssetLibrarySource::SResource* pResource = AssetLibrary.AddResource( "%CurrentFile%", "Model" );
	if( !pResource )
		return false;

	AssetLibrary.AddParameterInt( pResource, "compression-type", "String", NULL, pExportModel->m_CompressionType );
	AssetLibrary.AddParameterBool( pResource, "exclude-geom", "String", NULL, pExportModel->m_bExcludeGeom );

	// the animations of the model itself
	uint32 nNumAnims = pExportModel->NumAnims();
	for( uint32 nCurrAnim = 0; nCurrAnim < nNumAnims; nCurrAnim++ )
	{
		AnimInfo* pAnimInfo = pExportModel->GetAnimInfo( nCurrAnim );
		if( !pAnimInfo || !pAnimInfo->IsParentModel() )
			continue;

		ModelAnim* pAnim = pAnimInfo->m_pAnim;
		if( !pAnim )
			continue;

		if( !LTStrEmpty( pAnim->GetName() ) )
			AssetLibrary.AddResource( pAnim->GetName(), "Animation" );
	}

	// the child models are found from the directory of the model
	CString sModelDir( pExportModel->GetFilename() );
	sModelDir.Replace( '/', '\\' );

	int nSlash = sModelDir.ReverseFind( '\\' );
	if( nSlash != -1 )
		sModelDir.Delete( nSlash + 1, sModelDir.GetLength() );

	uint32 nNumChildModels = pExportModel->NumChildModels();
	for( uint32 nCurrChild = 0; nCurrChild < nNumChildModels; nCurrChild++ )
	{
		ChildInfo* pChildInfo = pExportModel->GetChildModel( nCurrChild );
		if( !pChildInfo )
			continue;

		if( LTStrEquals( pChildInfo->m_sFilename.c_str(), "SELF" ) || pChildInfo->m_sFilename.empty() )
			continue;

		char szFullPath[256];
		PathCanonicalize( szFullPath, sModelDir + pChildInfo->m_sFilename.c_str() );

		char szRelativePath[256];
		ProjectDirInfo.MakeRelativePath( szFullPath, szRelativePath, LTARRAYSIZE(szRelativePath) );

		AssetLibrary.AddDependency( "%CurrentFile%", szRelativePath, "Model", NULL, NULL, 1 );
	}

	CLTADefaultAlloc Alloc;
	CLTANodeBuilder Builder( &Alloc );
	AssetLibrary.ExportLTAData( Builder );

	CLTANode* pRoot = Builder.DetachHead();
	if( !CLTANodeWriter::SaveNode( pRoot, &OutFile ) )
		return false;

	return true;
}


// ------------------------------------------------------------------------
// ltaSave( filename , model )
// ------------------------------------------------------------------------
bool ltaSave( const char *filename , Model *pExportModel, CLTATranslStatus& status, const CProjectDirInfo& ProjectDirInfo )
{

	CLTA_ModelExport lta_modelExporter ;

	CLTAWriter OutFile(filename, CLTAUtil::IsFileCompressed(filename));

	if( !OutFile.IsValid() )
	{
		status = status.FAIL ;
		status << "could not open " << filename ;
		
		return false;
	}

	if( !SaveDependencyLTA( OutFile, pExportModel, ProjectDirInfo ) )
	{
		status = status.FAIL ;
		status << "could not save dependencies for " << filename ;
		
		return false;
	}

	// process the export model
	lta_modelExporter.Begin( pExportModel );
	
	lta_modelExporter.Build_LTA_HierarchyPN();
	lta_modelExporter.Build_LTA_PhysicsPN();
	lta_modelExporter.Build_LTA_ShapesPN();
	lta_modelExporter.Build_LTA_AnimSetsPN();
	lta_modelExporter.Build_Additional_LTA_OnLoadCmds();
	lta_modelExporter.Build_Tool_Info() ;
	lta_modelExporter.End();

	CLTANodeBuilder&  Builder = lta_modelExporter.GetBuilder();

	//create a node to hold all the nodes in the builder
	CLTANode list;
	Builder.DetachHeadsTo( &list );

	OutFile.BeginNode();

	const char* name="lt-model-0";
	OutFile.Write(name, strlen(name), false);

	//write out all the heads
	for(uint32 nCurrElement = 0; nCurrElement < list.GetNumElements(); nCurrElement++)
	{
		CLTANodeWriter::SaveNode( list.GetElement( nCurrElement ), &OutFile);
	}

 	//list.Free( Builder.GetAllocator() );
	list.Free(&m_DefaultAlloc);
	// export the animations seperately because of the memory required.	
	lta_modelExporter.DirectDumpAnimSets( OutFile );

	OutFile.EndNode();

	return OutFile.Close();

    
}

