//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//

// Defines the texture management routines for the d3d renderer.

#ifndef __D3D_TEXTUREMGR_H__
#define __D3D_TEXTUREMGR_H__

	//forward declarations
	class  D3DRender;

	//---functions for hanlding texture usage in D3D---//

	void d3d_TermTextureStuff(D3DRender *pRender);
	
	BOOL d3d_SetupPolyTexture(D3DRender *pRender, DFileIdent_t *pTextureFile);


#endif  // __D3D_TEXTUREMGR_H__


