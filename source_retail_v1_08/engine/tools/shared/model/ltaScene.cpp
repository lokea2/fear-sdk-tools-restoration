// ------------------------------------------------------------------------
// lithtech (c) 2000
// ltaScene.cpp
// contains operations for translating a parse node tree into a lta scene.
// which is an in-mem representation of the lta ascii file.
// ------------------------------------------------------------------------

#include <assert.h>
#pragma warning (disable:4786)

#include "ltaScene.h"
#include "ltamgr.h"
#include "ltaparseutils.h"

using namespace std;

ostream *CLTATranslStatus::s_CurErrorLog = NULL ;
void (*CLTATranslStatus::s_fnLoadLogCallBack)( const char *) = NULL ;


///////////////////////////////////////////////////////////////////////////
/// NODE 
///////////////////////////////////////////////////////////////////////////

// ------------------------------------------------------------------------
// Node Default constr
// ------------------------------------------------------------------------
Node::	Node() {
	shape=NULL ; // reference to shape, don't belong to node.
	index = 0 ; // ltmodel
	parent=NULL ;
	
		 mat.Identity();
	}

// ------------------------------------------------------------------------
// Node name constr
// ------------------------------------------------------------------------
Node::Node( const char* pszName ){
	mat.Identity();
	shape=NULL ; // reference to shape, don't belong to node.
	index = 0 ; // ltmodel
	parent=NULL ;
	
	SetName(pszName);
}

// ------------------------------------------------------------------------
// deconstr
// ------------------------------------------------------------------------
Node::~Node()
{
	for( int i = 0 ; i < (int)children.size() ;i++ )
	{
		Node *child = children[i] ;
		delete child ;
		children[i] = NULL;
	}
	children.resize(0);
}

// finds the node with the name sname ...
Node *Node::FindName( const char* pszName )
{
	if( LTStrEquals( pszName, GetName() ) )
		return this ;
	else 
	{
		for( int i = 0 ;i < (int)children.size() ; i++ )
		{
			Node *node = children[i]->FindName( pszName );
			if( node != NULL )
				return node ;
		}
	}
	return NULL ;
}

///////////////////////////////////////////////////////////////////////////
/// NODE 
///////////////////////////////////////////////////////////////////////////


// (FEAR) CLTA_ABC_PC_MAT and CLTARenderStyle removed.

Shape::Shape() : m_bTranslucent(false), m_bCastShadow(true), m_nMaterialIndex(0) {}
Shape::~Shape() {}


CAnimSet::~CAnimSet() {
	// delete m_vAnims ...
	for( uint32 i = 0 ;i < m_vAnims.size() ;i++ )
	{
		delete m_vAnims[i] ;
	}
	m_vAnims.clear();
}

MetaModel::MetaModel() 		:rootNode(NULL) 
	{}

MetaModel::~MetaModel()
	{
		for( uint32 i = 0 ; i < shapes.size() ; i++ )
		{
			Shape * shape = shapes[i] ;
			delete shape ;
			shapes[i] = NULL;
		}
		shapes.clear();

		for ( i = 0 ; i < m_vAnimSets.size() ; i++ )
		{
			CAnimSet *pAnimSet = m_vAnimSets[i];
			delete pAnimSet ;
			m_vAnimSets[i] = NULL ;
		}
		m_vAnimSets.clear();

		if( rootNode != NULL )
			delete rootNode ;
	}


	
///////////////////////////////////////////////////////////////////////////
/*************************************************************************/
///////////////////////////////////////////////////////////////////////////

// ------------------------------------------------------------------------
// KeyFrameTimeSlideToZero
// if the first key frame does not start at 0, slide down the rest of the 
// values.
// ------------------------------------------------------------------------
void KeyFrameTimeSlideToZero( CKeyFrame & kf )
{
	int num_times = kf.Size();
	
	if( num_times < 1 )
		return ;

	int base_time  = kf.GetTime( 0 ) ;

	if( base_time == 0 )
		return ;

	// shift the times values
	for( int i = 0 ;i < num_times ; i++ )
	{
		int new_time = kf.GetTime( i ) - base_time ;
		kf.SetTime( i , new_time );

	}
}

///////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////
// Parse tree to Meta Format 
///////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////

// ------------------------------------------------------------------------
// ParseVector( ParseNode *vertex, float *array )
// reads an lta node in ( x y z ... ) format into a float array.
// array must be alloc'd & the same length as vrt->GetNumElements()
// ------------------------------------------------------------------------
void
LTA::ParseVector( CLTANode *vrt, float * vert, uint32 nMaxElements )
{
	uint32 nNumElements = LTMIN( nMaxElements, vrt->GetNumElements() );
	for( uint32 i = 0 ; i < nNumElements ; i++ )
	{
		vert[i] = GetFloat( vrt->GetElement(i) );
	}
}

// ------------------------------------------------------------------------
// ParseShapeNode( shape, root )
// convert the parse node that's really a shape into a c++ -struct shape.
// pnroot = (shape name  
//             (parent name )
//             (geometry 
//				(mesh name ( vertex ( (v1) (v2) ... ) ) (tri-ifs < a b c>>)
//
// ------------------------------------------------------------------------
void
ParseShapeNode( Shape *shape, CLTANode *pnroot )
{
	CLTANode *tmp,*mesh ;
	uint32 i ;
	// tmp = (shape name ... 
	shape->SetName( pnroot->GetElement(1)->GetValue()  );
	CLTATranslStatus::AddToLog( " - " );
	CLTATranslStatus::AddToLog( shape->GetName() );
	CLTATranslStatus::AddToLog( "\r\n" );
	tmp = CLTAUtil::ShallowFindList(pnroot,"parent" );	
	// tmp = (parent name)
	if( tmp != NULL )
		shape->SetParentName(tmp->GetElement(1)->GetValue());


	// ------------------------------------------------
	tmp = CLTAUtil::ShallowFindList( pnroot , "geometry" );

	// mesh = ( mesh name (vertex ... ) (tri-fs ... ))
	mesh = CLTAUtil::ShallowFindList( tmp, "mesh");
	
	
	// if there is no mesh skip
	if( mesh != NULL )
	{
		// get the mesh name, if its there
		if( mesh->GetElement(1)->IsAtom() )
			shape->SetMeshName ( mesh->GetElement(1)->GetValue() );

		
		tmp = CLTAUtil::ShallowFindList( mesh , "vertex" );
		if(tmp )
		{
			// tmp = ( vertex ( (v1) (v2) .. )) 
			tmp = tmp->GetElement(1);// tmp = ( (v2) (v2) .. )

			float vert[3] ;
			// load up the vertex
			for( i = 0 ;i < tmp->GetNumElements() ; i++ )
			{
				
				LTA::ParseVector( tmp->GetElement(i), vert, 3 );
				// shape->vertex[i] = new vert
				shape->GetMesh().vertex.push_back( 
						LTVector(vert[0],vert[1],vert[2]));
			}
		}

		tmp = CLTAUtil::ShallowFindList( mesh , "normals" );
		
		if(tmp )
		{
			// tmp = ( vertex ( (v1) (v2) .. )) 
			tmp = tmp->GetElement(1);// tmp = ( (v2) (v2) .. )
			float vert[3] ;
			// load up the vertex
			for( i = 0 ;i < tmp->GetNumElements() ; i++ )
			{	
				LTA::ParseVector( tmp->GetElement(i), vert, 3 );
				shape->GetMesh().normals.push_back(
						LTVector(vert[0],vert[1],vert[2]));	
			}

			tmp = CLTAUtil::ShallowFindList( mesh, "nrm-fs") ;
			if(tmp){
				tmp = tmp->GetElement(1) ; // get the list 
				for( i = 0 ;i < tmp->GetNumElements() ; i++ )
				{
					int val = atoi(tmp->GetElement(i)->GetValue());
					//shape->uv_fs.push_back( val );
					shape->GetMesh().tri_NormSet.push_back( val );
				}
			}

		}

		tmp = CLTAUtil::ShallowFindList( mesh, "tri-fs");
		if(tmp)
		{
			// tmp = ( 1 2 3... )
			tmp = tmp->GetElement(1) ; // get the index list
			for( i =  0 ; i < tmp->GetNumElements() ; i++ )
			{
				int val = atoi( tmp->GetElement(i)->GetValue() ) ;
				//shape->triangles.push_back( val );
				shape->GetMesh().tri_FaceSet.push_back( val ) ;
			}
		}

		// get the uv coords
		tmp = CLTAUtil::ShallowFindList( mesh, "uvs" );
		if( tmp )
		{
			tmp = tmp->GetElement(1) ; // get the param
			for( i = 0 ; i < tmp->GetNumElements() ; i++ )
			{
				LTVector2 vUV( 0.0f, 0.0f );
				LTA::ParseVector( tmp->GetElement(i), &vUV.x, 2 );
				shape->GetMesh().tcoords[0].push_back( vUV );
			}

			tmp = CLTAUtil::ShallowFindList( mesh, "tex-fs") ;
			if(tmp){
				tmp = tmp->GetElement(1) ; // get the list 
				for( i = 0 ;i < tmp->GetNumElements() ; i++ )
				{
					int val = atoi(tmp->GetElement(i)->GetValue());
					shape->GetMesh().tri_UVSet[0].push_back( val );
				}
			}
			else 
			{
				CLTATranslStatus::AddToLog("WARNING : " );
				CLTATranslStatus::AddToLog(shape->GetName());
				CLTATranslStatus::AddToLog(" has no texture coords/index\r\n");
			}
		}
		else
		{
			// multiple uv sets
			for( uint32 nUVSet = 0; nUVSet < 2; nUVSet++ )
			{
				char szListName[256];
				LTSNPrintF( szListName, LTARRAYSIZE(szListName), "uvs_%d", nUVSet );
				tmp = CLTAUtil::ShallowFindList( mesh, szListName );
				if( tmp )
				{
					tmp = tmp->GetElement(1) ; // get the param
					for( i = 0 ; i < tmp->GetNumElements() ; i++ )
					{
						LTVector2 vUV( 0.0f, 0.0f );
						LTA::ParseVector( tmp->GetElement(i), &vUV.x, 2 );
						shape->GetMesh().tcoords[nUVSet].push_back( vUV );
					}

					LTSNPrintF( szListName, LTARRAYSIZE(szListName), "tex-fs_%d", nUVSet );
					tmp = CLTAUtil::ShallowFindList( mesh, szListName ) ;
					if(tmp){
						tmp = tmp->GetElement(1) ; // get the list 
						for( i = 0 ;i < tmp->GetNumElements() ; i++ )
						{
							int val = atoi(tmp->GetElement(i)->GetValue());
							shape->GetMesh().tri_UVSet[nUVSet].push_back( val );
						}
					}
					else 
					{
						CLTATranslStatus::AddToLog("WARNING : " );
						CLTATranslStatus::AddToLog(shape->GetName());
						CLTATranslStatus::AddToLog(" missing texture coords/index\r\n");
					}
				}
			}
		}

		tmp = CLTAUtil::ShallowFindList( mesh , "colors" );
		if(tmp )
		{
			// tmp = ( vertex ( (v1) (v2) .. )) 
			tmp = tmp->GetElement(1);// tmp = ( (v2) (v2) .. )

			float vert[3] ;
			// load up the vertex
			for( i = 0 ;i < tmp->GetNumElements() ; i++ )
			{
				LTA::ParseVector( tmp->GetElement(i), vert, 3 );
				shape->GetMesh().colors.push_back( 
						LTVector(vert[0],vert[1],vert[2]));
			}
		}

		// material index
		tmp = CLTAUtil::ShallowFindList( pnroot, "material-index" );
		if( tmp )
			shape->SetMaterialIndex( LTMAX( 0, LTMIN( 255, atoi( tmp->GetElement(1)->GetValue() ) ) ) );

		tmp = CLTAUtil::ShallowFindList( pnroot, "translucent" );
		if( tmp )
			shape->SetTranslucent( atoi( tmp->GetElement(1)->GetValue() ) != 0 );

		tmp = CLTAUtil::ShallowFindList( pnroot, "cast-shadow" );
		if( tmp )
			shape->SetCastShadow( atoi( tmp->GetElement(1)->GetValue() ) != 0 );

	}// if there's a mesh node 
}

// (FEAR) FixVertexAnimatedOrphans removed.

// ------------------------------------------------------------------------
// GetShapesFromPN( metaModel, CLTANode )
// get all the shapes from the ParseNode tree, stuff it into metaModel
// ------------------------------------------------------------------------
 void 
LTA::GetShapesFromPN( MetaModel & metaModel, CLTANode *pnroot )
{
	vector<CLTANode*> vshapes ;

	CLTAUtil::FindAll( vshapes, pnroot, "shape" );

	for( int i = 0 ;i < (int)vshapes.size() ; i++ )
	{
		ShapeFromPN( metaModel, vshapes[i] );
		//Shape *shape = new Shape ;
		//ParseShapeNode( shape, vshapes[i] );
		//metaModel.hookShapeToParent( shape );
		//metaModel.shapes.push_back(shape);
	}

}


// ------------------------------------------------------------------------
// ShapeFromPN
// ------------------------------------------------------------------------
void 
LTA::ShapeFromPN( MetaModel & metaModel, CLTANode *pnroot )
{
	Shape *shape = new Shape ;
	ParseShapeNode( shape, pnroot );
	metaModel.HookShapeToParent( shape );
	metaModel.shapes.push_back( shape );
}


// ------------------------------------------------------------------------
// GetLODGroupsFromPN
// must be called after all the shapes are in.
// ------------------------------------------------------------------------
void 
LTA::GetLODGroupsFromPN( MetaModel & metaModel, CLTANode *pnroot, CLTATranslStatus &status )
{
	vector<CLTANode*> create_lod_groups ;
	CLTANode * finder = CLTAUtil::FindList(pnroot,"on-load-cmds");
	if( finder )
	{
		finder = CLTAUtil::FindList(finder, "lod-groups");
		if( finder )
		{
			finder = finder->GetElement(1) ; // get data-list from lod-groups node
		
			for ( uint32 i = 0 ; i < finder->GetNumElements() ; i++ )
			{
				LTA::LODGroupFromPN( metaModel, finder->GetElement(i),  status );
			}
		}
	}
}



// ------------------------------------------------------------------------
// (create-lod-group name 
//		(lod-dists ( ... ) )
//		(shapes ( ... ) ))
// ------------------------------------------------------------------------
void 
LTA::LODGroupFromPN(  MetaModel &metaModel, CLTANode *create_lod_group, CLTATranslStatus &status )
{
	if( create_lod_group )
	{
		string name = "UNNAMED";
		if( create_lod_group->GetElement(1)->IsAtom())
			name = create_lod_group->GetElement(1)->GetValue();
		else {
			status.AddToLog("WARNING: create-lod-group without name \r");
		}
		
		CLTANode *dists=  CLTAUtil::ShallowFindList( create_lod_group, "lod-dists");
		CLTANode *shapes= CLTAUtil::ShallowFindList( create_lod_group, "shapes");

		if( !shapes || !dists )
		{
			status.AddToLog("ERROR: create-lod-group without 'lod-dists' or 'shapes' elements\r");
			return;
		}

		// make a lod set
		metaModel.AddLODGroup( name.c_str() );

		dists = dists->GetElement(1) ; // pop
		shapes= shapes->GetElement(1); 

		// get dist-shape relations
		bool bValidShape = false;
		for( uint32 i = 0 ; i < shapes->GetNumElements() ; i++ )
		{
			string err_str ;
			float dist = GetFloat(dists->GetElement(i));

			string shape_name = shapes->GetElement(i)->GetValue() ;
			
			if( !metaModel.AddToLODGroup(name.c_str(), shape_name.c_str(), dist, err_str ) )
			{
				status.AddToLog( string("ERROR : ") + err_str + "\r\n" );
			}
			else
			{
				bValidShape = true;
			}
		}

		// a lod group without any shape is of no use
		if( !bValidShape )
		{
			string sError = "ERROR: create-lod-group without valid shapes. LOD Group '";
			sError += name;
			sError += "' not loaded!\r\n";
			status.AddToLog( sError.c_str() );
			metaModel.RemoveLODGroup( name.c_str() );
		}
	}
}

// ------------------------------------------------------------------------
// parse hierarchy node's children
// types processed :
/*
children :
	(children ( (children ()) (transform ... ))) 
	would result in
	null -> null 
		 \> transform 

transform :
	(transform name 
		(matrix ( () ()()() ) )
		(children ( ... ) )
		)
shapes :
	(transform name 
		(matrix 
		(children ( (shape ... ) (shape ... ) ))
  */
// ------------------------------------------------------------------------
static int
GetTransformFromPN( Node *node, CLTANode *pnroot )
{
	CLTANode *children=NULL, *matrix ;

	// set up node
	node->mat.Identity();

	// check if the list is a transform 
	if( LTStrEquals( pnroot->GetElement(0)->GetValue() , "transform" ))
	{
		// get the transform's name if there is one
		if( pnroot->GetNumElements() > 1 && pnroot->GetElement(1)->IsAtom() )
		{
			node->SetName( pnroot->GetElement(1)->GetValue() );	
		}

		// get the matrix from this transform
		matrix = CLTAUtil::ShallowFindList( pnroot, "matrix" );

		// plow through matrix list to get the basis
		if( matrix != NULL && matrix->IsList())
		{
			matrix = matrix->GetElement(1) ;
			// matrix = ( (...) (...) (...) (...) ) 

			LTMatrix mat;

			for( int i = 0 ; i < 4 ; i ++ )
			{
				LTA::ParseVector( matrix->GetElement(i),mat.m[i], 4);
			}
		
			node->mat  = mat ;
		}
		// get transform's children
		children = CLTAUtil::ShallowFindList( pnroot, "children");
	}
	// this node is a 'null' node 
	else  	if(LTStrEquals( pnroot->GetElement(0)->GetValue() , "children" ) )
	{
		node->SetName("null");
		children = pnroot ;
	}
	// we have a child shape
	else if( LTStrEquals( pnroot->GetElement(0)->GetValue() , "shape" ) )
	{
		CLTATranslStatus status;
		status.m_msg = "Shapes in hier not tested ... " ;
		status.OnError("Parsing Hierarchy",0);
	
		Shape *shape = new Shape ;
		ParseShapeNode( shape, pnroot );
		node->AddShape( shape );
	}

	// if children 
	if( children != NULL && children->GetNumElements() > 0)
	{
		// pop the children list to the list of transforms
		children = children->GetElement(1) ;// ( (t ...) (t ...) (t ...) )
		int index = node->index +1;
		for( int i = 0 ;i < (int)children->GetNumElements() ; i++ )
		{
			Node *chld = new Node ;
			chld->parent = node ;
			chld->index = index ;
			
			if(GetTransformFromPN(chld, children->GetElement(i) ))
			{
				node->children.push_back( chld );
				index++;
			}
			else {
				delete chld ;
			}	
		}
	}
	return 1;
}



// ------------------------------------------------------------------------
// KeyFrameFromPN
// KeyFrame from a parsenode 
// keyframe format : the name is optional.
//	(keyframe name 
//	         (times ( val val val )) 
//	         (value ( val val val )))
// ------------------------------------------------------------------------
static 
void KeyFrameFromPN( CLTANode *kf , CKeyFrame & KF, CLTATranslStatus & status  )
{
	// check that pn is a keyframe 
	if( kf->GetElement(0)->IsAtom() )
	{
		string name = kf->GetElement(0)->GetValue();
		if( name != "keyframe" )
		{
			status = status.FAIL;
			status.m_msg = "parse node is not a keyframe node " ;
			return ;
		}
		// get name if there's one ..
		else
		{
			if( kf->GetElement(1)->IsAtom()  )
			{
				KF.SetName( kf->GetElement(1)->GetValue() );
			}
		}

		CLTANode *times = CLTAUtil::FindList( kf , "times" );
		CLTANode *value = CLTAUtil::FindList( kf , "values");

		if( times  ) 
		{		
			// go through the times list
			// the second element the times node is the value list
			times = times->GetElement(1) ; 
			

			for( int i = 0 ; i < (int)times->GetNumElements() ; i++ )
			{
				int ival = atoi(times->GetElement(i)->GetValue()) ;
			 
				KF.Add( ival, i  );
			}
		}

		// fix the time range so it starts at zero.
		KeyFrameTimeSlideToZero( KF );

		// parse (value ( ... ) )
		if( value )
		{
			value = value->GetElement(1) ;
	
			// cut out of func here if value is null ... 
			if( value != NULL ) 
			{
				for( int i = 0 ; i < (int)value->GetNumElements() ; i++ )
				{
					
					string str_val ;
					
					// if there's an associated value...
					if( value->GetElement(i)->IsAtom() )
					{
						str_val = value->GetElement(i)->GetValue() ;
					}
				 
					KF.AddValue( i , str_val.c_str() );

				}// for the items in the value node 
			}
		}// value node is there
	}// if parse nod eis a kf
}

// ------------------------------------------------------------------------
// AddAnimNodesToAnimSet
// returns 1 if function really changed/added data anim
// little thing to remember: data will not get filtered out here, if a file
// that has more animation channels than connections : (anim "foo" (parent "bif" )
// and there's no bif, well it gets read in anyway, let the consumer of the metaModel 
// deal with extra, unused data.
// ------------------------------------------------------------------------
static
int AddAnimNodesToAnimSet(  CLTANode *anim, 
							CAnimSet  *pCurAnimSet,
						    MetaModel & metaModel, 			   
						    CLTATranslStatus & status )
{
	CLTANode *keyF, *frames , *parent;
	CAnim *pAnim ;
	CAnimSet *pAnimSet = pCurAnimSet;
	string animName ;
	int    bHasFrameData=0 ; // t/f if there has been data read in

	// get the animation name 
	if( anim->GetElement(1)->IsAtom () )
	{
		string name ;
		animName = anim->GetElement(1)->GetValue();
	}

	// get the attribs
	keyF =  CLTAUtil::ShallowFindList( anim, "keyframe");
	frames= CLTAUtil::ShallowFindList( anim, "frames" );
	parent= CLTAUtil::ShallowFindList( anim, "parent" );

	if( frames == NULL )
	{
		status = status.FAIL ;
		status.m_msg = "no frames in this anim node " ;
		return bHasFrameData;
	}
	
	// get the frame attribs' data which is a list with its first element is the 
	// type 
	frames = frames->GetElement(1) ;// (frames (type ... )) => (type ... )
	if( frames != NULL )
	{
#line 738
		ASSERT( frames->GetElement(0) != 0 );
#line 801
		string type = frames->GetElement(0)->GetValue();
	
		if( type == "posquat" ) 
		{
			CPosQuatAnim *pPQAnim = new CPosQuatAnim ;
			Node *node = NULL ;

			if( parent != NULL )
			{
				Node *node = metaModel.FindNode( parent->GetElement(1)->GetValue() );
				if ( node == NULL )
				{
					// no shape error 
					//status = status.FAIL ;
					status.m_msg = parent->GetElement(1)->GetValue() ;
					status.m_msg += " " ;
					status.m_msg += " this POS/QUAT animation has no target .. " ;
			//		delete pPQAnim ;
			//		return bHasFrameData;
				}
				pPQAnim->SetTarget( node );
			}
		
			// read in pos-quats
			float pos[3];
			float quat[4];
			CLTANode *tmp;
			// tmp = a list of list of vertex
			tmp = frames->GetElement(1);// tmp = ( (v2) (v2) .. )
			int tmpval = tmp->GetNumElements();
			for( int nLists = 0 ; nLists < (int)tmp->GetNumElements() ; nLists++ )
			{
				CLTANode *posQuatLst = tmp->GetElement(nLists) ;
			
				int tmpval2 = posQuatLst->GetNumElements();
				
				LTA::ParseVector( posQuatLst->GetElement(0), pos, 3 );
				LTA::ParseVector( posQuatLst->GetElement(1), quat, 4);
	
				pPQAnim->Append( pos, quat );
			}

			bHasFrameData = tmp->GetNumElements() > 0 ;
			pAnim = pPQAnim ;			
			
		} // pos quat anim
	} // has frame s

	// get keyframe from anim node
	// if there is no KF node in lta, get it from the anim set
	if( keyF != NULL )
	{
		CKeyFrame KeyFrame ;
		CLTATranslStatus kfstatus ;
		KeyFrameFromPN( keyF, KeyFrame , kfstatus );
		if( kfstatus != kfstatus.OK ){
			kfstatus.OnError("AddAnimNodeToAnimSet",true );
			status = kfstatus ;
			return 0;
		}

		pAnim->SetKeyFrameCopy( KeyFrame );
	}
	else 
	{
		pAnim->ShareKeyFrame( pAnimSet->GetKeyFrame()) ;
		// that's ok use anim sets' kf
	}

	// finalize this animatin & append it to set.
	pAnim->SetName( animName.c_str() );

	// if there is no data, don't add the animation to the set.
	if( bHasFrameData )
		pAnimSet->AddAnim( pAnim );
	else 
		delete pAnim ;

	return bHasFrameData ;
}


void LTA::AnimSetFromPN( MetaModel & metaModel,
							CLTANode *animsetPN,
							CLTATranslStatus & status )
{
		CAnimSet *pAnimSet = new CAnimSet ;
		CLTANode *KFNode, *AnimList ;
		if( pAnimSet == NULL )
		{
			status = status.OUT_OF_MEM ;
			status.m_msg = " OUT OF MEMORY!!! ALLOC CAnimSet ";
			return ;
		}
		// get the anim set name 
		// if no name then anim + i 
		string name ;
		if( animsetPN->GetElement(1)->IsAtom() )
		{
			name = animsetPN->GetElement(1)->GetValue() ;
			CLTATranslStatus::AddToLog( name.c_str() );
			
		}else 
		{
			char buf[34];
			itoa( 0 , buf, 10 );
			name = "base" ;
			name += buf ;
		}

		pAnimSet->SetName( name.c_str() );

		KFNode = CLTAUtil::ShallowFindList( animsetPN, "keyframe" );

		if( KFNode != NULL )
		{
			CKeyFrame KeyFrame ;
			CLTATranslStatus kfstatus ;
			// KFNode = (keyframe (keyframe ... )  we want elem 2
			KFNode = KFNode->GetElement(1) ;
			if( KFNode )
				KeyFrameFromPN( KFNode, KeyFrame , kfstatus );
			if( kfstatus != kfstatus.OK ){
				//MessageBox(NULL, kfstatus.m_msg.c_str(), "AnimSetFromPN", MB_OK);
				kfstatus.OnError("AnimSetFromPN");
				status = kfstatus ;
				return ;
			}
			pAnimSet->SetKeyFrame( KeyFrame );
		}

		// AnimList => (anims ( ... ) )
		AnimList = CLTAUtil::ShallowFindList( animsetPN, "anims" );
		int bAddAnim = 0 ; // return value from AddAnimNodesToAnimSet
		if( AnimList ){
			//AnimList => ( (anim ... ) (anim ... ) )
			AnimList = AnimList->GetElement(1) ;

 			for( int i = 0 ; i < (int)AnimList->GetNumElements() ; i++ )
			{
				bAddAnim = 1;
				AddAnimNodesToAnimSet( AnimList->GetElement(i), pAnimSet, metaModel, status );
			}
		}

		//if ( status != status.OK )
		//{
			//status.OnError("comming back from AddAnimNodeToAnimSet");
			//	return ;//
		//}

		if( bAddAnim ) 
			metaModel.AppendAnimSet( pAnimSet );
		else delete pAnimSet ;
	
}

// ------------------------------------------------------------------------
// ProcessAnimSetFromPN( meta-model, parse-tree, status )
// find all the anim sets from the parse tree, process their contents
// (animset name
//		(keyframe (keyframe ( ... ) ))
//		(anims ( ... ) ))
// ------------------------------------------------------------------------

void LTA::ProcessAnimSetFromLTA( MetaModel & metaModel,
									CLTANode *pnroot,
								CLTATranslStatus & status )
{
	vector< CLTANode *> animsets ;
	CLTAUtil::FindAll( animsets, pnroot, "animset" );

	for( int i = 0 ; i < (int)animsets.size() ; i++ )
	{
		CAnimSet *pAnimSet = new CAnimSet ;
		CLTANode *KFNode, *AnimList ;
		if( pAnimSet == NULL )
		{
			status = status.OUT_OF_MEM ;
			status.m_msg = " OUT OF MEMORY!!! ALLOC CAnimSet ";
			return ;
		}
		// get the anim set name 
		// if no name then anim + i 
		string name ;
		if( animsets[i]->GetElement(1)->IsAtom() )
		{
			name = animsets[i]->GetElement(1)->GetValue() ;
			
		}else 
		{
			char buf[34];
			itoa( i , buf, 10 );
			name = "base" ;
			name += buf ;
		}

		pAnimSet->SetName( name.c_str() );

		KFNode = CLTAUtil::ShallowFindList( animsets[i], "keyframe" );

		if( KFNode != NULL )
		{
			CKeyFrame KeyFrame ;
			CLTATranslStatus kfstatus ;
			// KFNode = (keyframe (keyframe ... )  we want elem 2
			KFNode = KFNode->GetElement(1) ;
			if( KFNode )
				KeyFrameFromPN( KFNode, KeyFrame , kfstatus );
			if( kfstatus != kfstatus.OK ){
				//MessageBox(NULL, kfstatus.m_msg.c_str(), "AnimSetFromPN", MB_OK);
				kfstatus.OnError("AnimSetFromPN");
				status = kfstatus ;
				return ;
			}
			pAnimSet->SetKeyFrame( KeyFrame );
		}

		// AnimList => (anims ( ... ) )
		AnimList = CLTAUtil::ShallowFindList( animsets[i], "anims" );
		int bAddAnim = 0 ; // return value from AddAnimNodesToAnimSet
		if( AnimList ){
			//AnimList => ( (anim ... ) (anim ... ) )
			AnimList = AnimList->GetElement(1) ;

 			for( int i = 0 ; i < (int)AnimList->GetNumElements() ; i++ )
			{
				bAddAnim = 1;
				AddAnimNodesToAnimSet( AnimList->GetElement(i), pAnimSet, metaModel, status );
			}
		}

		//if ( status != status.OK )
		//{
			//status.OnError("comming back from AddAnimNodeToAnimSet");
			//	return ;//
		//}

		if( bAddAnim ) 
			metaModel.AppendAnimSet( pAnimSet );
		else delete pAnimSet ;
	}
}

// ------------------------------------------------------------------------
// HierarchyFromPN( 
// get the hierarchy from the pn.
// one caveat :
// if the hierarchy has more than one child, we create a child an call it
// the root node. If the hier has more than one child, that means that 
// the modeler has not collected all the nodes under one root. This should
// be ok.
/*
1. (h name (childs (  (a) (b) ))) 
2. (h name (childs ( (a (childs ( (c) (d) ))))))
*/
// ------------------------------------------------------------------------
 
void LTA::HierarchyFromPN(	MetaModel & metaModel,
							CLTANode *pnroot,
							CLTATranslStatus & status )

{
	// build hier
	// get heir.
	// get children list from there for every child call GetTransformFromPN
	CLTANode *lst ;
	lst = CLTAUtil::FindList( pnroot, "hierarchy");
	if( lst == NULL )
	{
		status.m_status = status.FAIL ; 
		status.m_msg = "this model has no hierarchy!! " ;
		status.OnError(" processing Hierarchy ", LT_FALSE );
		return ;
	}

	string hierName ;
	// lst = (hier name (children (...)))
	if( lst->GetElement(1)->IsAtom() )
	{
		hierName = lst->GetElement(1)->GetValue();
	}else {
		hierName = "node_root";
	}
	
	CLTATranslStatus::AddToLog( " - " + hierName + "\r\n");

	lst = CLTAUtil::FindList( lst, "children");
	if( lst == NULL )
	{
		status.m_status = status.FAIL ;
		status.m_msg    = "Hier has no children " ;
		status.OnError(" processing Hierarchy ", LT_FALSE );
		// error no children
		return ;
	}
	
	lst = lst->GetElement(1) ; // ( children ( ... ) )

	// The hierarchy node is not a node in itself, its the 
	// model.
	// if there is more than one child, make a rootnode put children as node's childs
	// else if one child then one child is root
	if( lst->GetNumElements() > 0 )
	{
		int index =0;
		Node * rootN = new Node() ;
		rootN->index = index;
		rootN->SetName("root");
		metaModel.rootNode = rootN ;
		//status.errLog() << " root has : " << lst->GetNumElements() << " num children " << endl;
		if( lst->GetNumElements() == 1 ){
			GetTransformFromPN( rootN, lst->GetElement(0) );
			
		}else
		{
			for( int i = 0 ;i < (int)lst->GetNumElements() ; i++ )
			{
				Node *newNode = new Node ;
				newNode->index = index ;
				rootN->children.push_back(newNode);
				GetTransformFromPN( newNode ,  lst->GetElement(i) );
				index++;
			}
		}
	}
}

// ------------------------------------------------------------------------
// 
// ------------------------------------------------------------------------

// (FEAR) vertex animations and ShouldMerge/CollectAndClassifyAnims were removed.

// ------------------------------------------------------------------------
// read in the tools-info node.
// ------------------------------------------------------------------------
void LTA::ToolsInfoNodeFromPN( MetaModel & metaModel,
								CLTANode *pnroot)
{
	CLTANode *lst = CLTAUtil::FindList( pnroot, "tools-info");
	if( lst == NULL )
	{
		// ok no tools-info node. 
		return ;
	}

	// get the list/arg to tools-info node.
	lst = lst->GetElement(1) ;

	CLTANode *compile_opts = CLTAUtil::ShallowFindList( lst, "compile-options");

	// defaults.
	metaModel.m_ToolsInfo.m_CompressionType = 2;
	metaModel.m_ToolsInfo.m_bExcludeGeom = false ;
	metaModel.m_ToolsInfo.m_fMinBoneWeight = 0.05f ;
	metaModel.m_ToolsInfo.m_fAdditiveVisibleRadius = 0.0f ;
	
	// get compile options.
	if( compile_opts )
	{
		CLTANode *tmp ;
		compile_opts = compile_opts->GetElement(1);

		if( (tmp = CLTAUtil::ShallowFindList( compile_opts, "compression-type")) != NULL )
		{
			CLTANode *val = tmp->GetElement(1);
			if( val )
			{
				metaModel.m_ToolsInfo.m_CompressionType = LTMAX(atoi(val->GetValue()), 0);
			}
		}

		if( (tmp = CLTAUtil::ShallowFindList( compile_opts, "exclude-geom")) != NULL )
		{
			CLTANode *val = tmp->GetElement(1);
			if( val )
			{
				metaModel.m_ToolsInfo.m_bExcludeGeom = (atoi(val->GetValue()) != 0);
			}
		}

		if( (tmp = CLTAUtil::ShallowFindList( compile_opts, "min-bone-weight")) != NULL )
		{
			CLTANode *val = tmp->GetElement(1);
			if( val )
			{
				metaModel.m_ToolsInfo.m_fMinBoneWeight = (float)atof(val->GetValue());
			}
		}

		if( (tmp = CLTAUtil::ShallowFindList( compile_opts, "additive-visible-radius")) != NULL )
		{
			CLTANode *val = tmp->GetElement(1);
			if( val )
			{
				metaModel.m_ToolsInfo.m_fAdditiveVisibleRadius = (float)atof(val->GetValue());
			}
		}
	}
}


// ------------------------------------------------------------------------
// Starting point for creating an in-memory representation of a model 
// lta file.
// ------------------------------------------------------------------------
	
void LTA::InitMetaModelFromPN( MetaModel & metaModel, 
								CLTANode *pnroot,
								CLTATranslStatus &status 
								)
{

	status.AddToLog("hierarchy\r\n ");
		// build meta model from lta parse nodes.
	LTA::HierarchyFromPN( metaModel, pnroot, status );
	if( status.m_status != CLTATranslStatus::OK )
		return;

	status.AddToLog("shapes\r\n");
	LTA::GetShapesFromPN( metaModel, pnroot );
	LTA::GetLODGroupsFromPN( metaModel, pnroot, status );
	if( status.m_status != CLTATranslStatus::OK )
		return;

	status.AddToLog( "animations\r\n " );

	// get animation data from the parse tree
	LTA::ProcessAnimSetFromLTA( metaModel, pnroot, status );
	if( status.m_status != CLTATranslStatus::OK )
		return;

	status.AddToLog("tools-info\r\n");
	LTA::ToolsInfoNodeFromPN( metaModel, pnroot );
}
