//////////////////////////////////////////////////////////////////////////////
// Render tree representation of the PC world

#ifndef __PCRenderTree_H__
#define __PCRenderTree_H__

class CPreMainWorld;
class CPreWorld;
class CPCRenderTreeNode;
class CPreSectorList;
class ILTOutConverter;

#include <string>
#include <vector>

class CPCRenderTree
{
public:
	CPCRenderTree();
	~CPCRenderTree();

	bool ReadWorld(const CPreMainWorld *pMainWorld, const CPreWorld *pWorld);
	bool Write(ILTOutConverter &OutFile);

	void AddShadowCounts(uint32 nVerts, uint32 nTris) { m_nShadowVerts += nVerts; m_nShadowTris += nTris; }

	typedef std::vector<CPCRenderTreeNode*> TNodeList;

	TNodeList m_Nodes;
	std::string m_sName;
	LTVector m_vWorldOffset;
	uint32 m_nShadowVerts;
	uint32 m_nShadowTris;
private:
	CPCRenderTreeNode* CreateInitialNode(const CPreWorld* pWorld, const CPreSectorList* pSectors);
	void ClearNodes();
	bool CreateSectorNodes(const CPCRenderTreeNode* pInitialNode, const CPreSectorList* pSectors);
};

#endif //__PCRenderTree_H__
