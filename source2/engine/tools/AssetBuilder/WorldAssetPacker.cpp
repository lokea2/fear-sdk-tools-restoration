#include "stdafx.h"
#include "AssetPackerList.h"
#include "DLLAssetPacker.h"

class CWorldAssetPacker : public CDLLAssetPacker
{
public:
	CWorldAssetPacker() : CDLLAssetPacker("packers\\WorldPacker.dll")	{}

	virtual const char*	GetName() const			{ return "Worlds"; }
	virtual const char*	GetExtensions() const	{ return "World00a;World00c"; }

protected:
	virtual bool	SetupProperties(const char* pszFilename, const char* pszPlatform, CPackerPropList* pPropList)	{ return true; }
};

REGISTER_ASSET_PACKER(CWorldAssetPacker);
