#include "stdafx.h"
#include "AssetPackerList.h"
#include "DLLAssetPacker.h"

class CFxAssetPacker : public CDLLAssetPacker
{
public:
	CFxAssetPacker() : CDLLAssetPacker("packers\\FxPacker.dll")	{}

	virtual const char*	GetName() const			{ return "Effects"; }
	virtual const char*	GetExtensions() const	{ return "Fx00a;Fx00c"; }

protected:
	virtual bool	SetupProperties(const char* pszFilename, const char* pszPlatform, CPackerPropList* pPropList)	{ return true; }
};

REGISTER_ASSET_PACKER(CFxAssetPacker);
