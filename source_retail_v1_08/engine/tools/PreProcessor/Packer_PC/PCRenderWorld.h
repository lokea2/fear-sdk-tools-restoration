//////////////////////////////////////////////////////////////////////////////
// PC-specific world geometry representation packer

#ifndef __PCRENDERWORLD_H__
#define __PCRENDERWORLD_H__

class ILTOutConverter;
class CPreMainWorld;
class CPCRenderTree;
class CPCRenderTreeNode;
class CStreamingData;
class CStreamingRegion;

#include <string>
#include <vector>

class CProjectDirInfo
{
public:
	bool MakeRelativePath(const char *pszSrc, char *pszDest, uint32 nDestLen) const;
};

struct SRegionNodeList
{
	SRegionNodeList() : m_pRegion(0) {}
	void Compact();

	const CStreamingRegion *m_pRegion;
	std::vector<CPCRenderTreeNode*> m_Nodes;
};

class CPCRenderWorld
{
public:
	CPCRenderWorld();
	~CPCRenderWorld();

	bool Process(const CPreMainWorld *pWorld);

	bool Write(ILTOutConverter &OutFile, const CStreamingData *pStreamingTree, const char *pszWorldFilename, const CProjectDirInfo &ProjectDir);

private:
	void GenerateMaterialOrderingKeys();
	void GenerateMaterialOrderingKeys(CPCRenderTree *pTree, const char *pszMaterial);
	bool CollectStreamingRegionNodes(std::vector<SRegionNodeList*> &aRegions, const CStreamingData *pStreamingTree);

	typedef std::vector<CPCRenderTree*> TRenderTreeList;

	TRenderTreeList m_Trees;
	uint32 m_nMainWorldIndex;
};

#endif //__PCRENDERWORLD_H__
