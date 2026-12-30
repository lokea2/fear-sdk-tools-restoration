// The list of all the packers. (Class and file names are the authors' own.)
#ifndef __ASSETPACKERLIST_H__
#define __ASSETPACKERLIST_H__

class IAssetPacker;

class CAssetPackerList
{
public:
	static uint32			GetNumPackers();
	static IAssetPacker*	GetPacker(uint32 nPacker);

	// Adds a packer, the list owns it from then on
	static bool				AddPacker(IAssetPacker* pPacker);
	static void				FreePackers();

private:
	enum { MAX_PACKERS = 32 };

	static uint32			s_nNumPackers;
	static IAssetPacker*	s_pPackers[MAX_PACKERS];
};

// Creates a packer when the program starts and adds it to the list
template <class T>
class CAutoConstructPacker
{
public:
	CAutoConstructPacker()
	{
		T* pNewPacker = new T;
#line 54
		LTASSERT(pNewPacker, "Failed to allocate appropriate packer instance");

		if(!CAssetPackerList::AddPacker(pNewPacker))
		{
			LTERROR("Failed to add packer instance into global listing");
		}
	}
};

#define REGISTER_ASSET_PACKER(Class)	static CAutoConstructPacker<Class> s_AutoConstruct##Class

#endif
