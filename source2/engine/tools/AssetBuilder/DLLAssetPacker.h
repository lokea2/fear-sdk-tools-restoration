// A packer that is in one of the packer DLLs. (File, class and member names reconstructed.)
#ifndef __DLLASSETPACKER_H__
#define __DLLASSETPACKER_H__

#include "AssetPacker.h"

class IPackerImpl;
class CPackerPropList;

class CDLLAssetPacker : public IAssetPacker
{
public:
	CDLLAssetPacker(const char* pszDLL);
	virtual ~CDLLAssetPacker();

	virtual bool	IsAvailable() const;
	virtual bool	SupportsFile(const char* pszFilename, const char* pszPlatform);
	virtual bool	PackFile(const char* pszFilename, const char* pszPlatform, CPackingInterface* pInterface);

protected:
	// Sets the options of the packer
	virtual bool	SetupProperties(const char* pszFilename, const char* pszPlatform, CPackerPropList* pPropList) = 0;

private:
	typedef IPackerImpl* (*TAssociatePackerFn)(const char* pszFilename);

	HMODULE				m_hModule;
	TAssociatePackerFn	m_pfnAssociatePacker;
};

#endif
