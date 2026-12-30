#include "stdafx.h"
#include "AssetPackerList.h"
#include "DLLAssetPacker.h"

class CMaterialLibraryAssetPacker : public CDLLAssetPacker
{
public:
	CMaterialLibraryAssetPacker() : CDLLAssetPacker("packers\\MaterialLibraryPacker.dll")	{}

	virtual const char*	GetName() const			{ return "Material Library"; }
	virtual const char*	GetExtensions() const	{ return "MatLib00s"; }

protected:
	virtual bool	SetupProperties(const char* pszFilename, const char* pszPlatform, CPackerPropList* pPropList)	{ return true; }
};

REGISTER_ASSET_PACKER(CMaterialLibraryAssetPacker);
