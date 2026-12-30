#include "bdefs.h"
#include "editregion.h"
#include "node_ops.h"
BOOL g_bCheckNodes = TRUE;
#ifdef DIRECTEDITOR_BUILD
	#include "regiondoc.h"
	#include "edithelpers.h"
	#include "nodeview.h"
	#include "brushcontextmgr.h"
#endif
#ifdef NODEOPS_NO_ASSERT
	#define NODEOPS_CHECK(x)
#else
	#define NODEOPS_CHECK(x) ASSERT(x)
#endif





















void no_DetachNode(CWorldNode *pNode)
{
	if(pNode->GetParent())
	{
		pNode->GetParent()->m_Children.RemoveAt(pNode);
	}
	pNode->SetParent(NULL);
}
void no_AttachNode(CEditRegion *pRegion, CWorldNode *pChild, CWorldNode *pParent)
{
	if(!pParent)
		pParent = &pRegion->m_RootNode;
	no_DetachNode(pChild);
	pChild->SetParent(pParent);
	NODEOPS_CHECK(pParent->m_Children.FindElement(pChild) == BAD_INDEX);
	
	// Really slows down LandExport in debug so LandExport turns this option off.
	if(g_bCheckNodes)
	{
		NODEOPS_CHECK(pRegion->CheckNodes(pParent) == NULL);
	}

	pParent->m_Children.AddTail(pChild);

	if(g_bCheckNodes)
	{
		NODEOPS_CHECK(pRegion->CheckNodes(pParent) == NULL);
	}

#ifdef DIRECTEDITOR_BUILD
	// Set the node in the node view if we are working on the active region
	if (pRegion == GetActiveRegionDoc()->GetRegion())
	{
		GetNodeView( )->SetNode(pChild);
	}
#endif
}


void no_InitializeNewNode(CEditRegion *pRegion, CWorldNode *pNode, CWorldNode *pParent)
{
	if(pNode->GetType() == Node_Brush)
	{
		pRegion->AddBrush(pNode->AsBrush());
	}
	else if(pNode->GetType() == Node_Object)
	{
		pRegion->AddObject(pNode->AsObject());
	}

	// Set it up in the node view.
	no_AttachNode(pRegion, pNode, pParent);

	// Select it if it was selected.
	if(pNode->IsFlagSet(NODEFLAG_SELECTED))
		pRegion->SelectNode(pNode);
}


CEditBrush* no_CreateNewBrush(CEditRegion *pRegion, CWorldNode *pParent)
{
	CEditBrush *pBrush;
	pBrush = new CEditBrush;
	SetupWorldNode("Brush", pBrush, pRegion);
	no_InitializeNewNode(pRegion, pBrush, pParent);
#ifdef DIRECTEDITOR_BUILD
	CBrushContextMgr::GetSingleton().SetupNewBrush(pBrush);
#endif
	return pBrush;
}

void no_DestroyNode(CEditRegion *pRegion, CWorldNode *pNode, BOOL bDeleteChildren)
{
	GPOS pos;

	#ifdef DIRECTEDITOR_BUILD
		GetNodeView()->RemoveFromTree(pNode);
		pNode->RemoveFromTree();
		GetNodeView()->DeleteNode(pNode);

		// Don't leave the deleted node as the parent of the new ones.
		if(pRegion->GetActiveParentNode() == pNode)
		{
			if(pRegion->GetRootNode() == pNode)
				GetNodeView()->SetActiveParent(NULL);
			else
				GetNodeView()->SetActiveParent(pRegion->GetRootNode());
		}
	#endif

	// Either delete or reattach the children.
	if(!bDeleteChildren && pNode->GetParent())
	{
		// Just attach the children to the parent node.
		for(pos=pNode->m_Children; pos; )
		{
			no_AttachNode(pRegion, pNode->m_Children.GetNext(pos), pNode->GetParent());
		}
	}
	else
	{
		for(pos=pNode->m_Children; pos; )
		{
			no_DestroyNode(pRegion, pNode->m_Children.GetNext(pos), TRUE);
		}
	}








	LTASSERT(pNode->m_Children.GetSize() == 0, "Memory Leak: Dangling children left on node being deleted");

	// Detach from its parent.
	no_DetachNode(pNode);

	if(pNode->IsFlagSet(NODEFLAG_SELECTED))
		pRegion->UnselectNode(pNode);

	pRegion->RemoveNodeFromPath(pNode);

	// Remove it from a CEditRegion list if it's in one.	
	if(pNode->GetType() == Node_Brush)
	{
		pRegion->RemoveBrush(pNode->AsBrush());
	}
	else if(pNode->GetType() == Node_Object)
	{
		pRegion->RemoveObject(pNode->AsObject());
	}

	delete pNode;
	NODEOPS_CHECK(pRegion->CheckNodes() == NULL);
}



