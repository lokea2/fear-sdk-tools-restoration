#include "stdafx.h"
#include "AssetPackerList.h"
#include "DLLAssetPacker.h"

class CModelAssetPacker : public CDLLAssetPacker
{
public:
	CModelAssetPacker() : CDLLAssetPacker("packers\\ModelPacker.dll")	{}

	virtual const char*	GetName() const			{ return "Models"; }
	virtual const char*	GetExtensions() const	{ return "Model00a;Model00c"; }

protected:
	virtual bool	SetupProperties(const char* pszFilename, const char* pszPlatform, CPackerPropList* pPropList)	{ return true; }
};

REGISTER_ASSET_PACKER(CModelAssetPacker);
