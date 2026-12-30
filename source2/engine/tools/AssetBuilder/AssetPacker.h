// The interface of the objects that can pack a type of asset. (File, class and member names reconstructed.)
#ifndef __ASSETPACKER_H__
#define __ASSETPACKER_H__

class CPackingInterface;

class IAssetPacker
{
public:
	IAssetPacker()				{}
	virtual ~IAssetPacker()		{}

	// Tells if the packer can be used
	virtual bool		IsAvailable() const = 0;

	// The name of the asset type for the user
	virtual const char*	GetName() const = 0;

	// The extensions of the asset type, separated by semicolons
	virtual const char*	GetExtensions() const = 0;

	// Tells if the packer handles the file for the platform
	virtual bool		SupportsFile(const char* pszFilename, const char* pszPlatform) = 0;

	virtual bool		PackFile(const char* pszFilename, const char* pszPlatform, CPackingInterface* pInterface) = 0;
};

#endif
