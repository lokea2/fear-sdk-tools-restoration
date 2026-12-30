// AssetSize.h : a size in bytes, for the scripts
//

#ifndef __ASSETSIZE_H__
#define __ASSETSIZE_H__

class CAssetSize : public CCmdTarget
{
	DECLARE_DYNAMIC(CAssetSize)

public:
	CAssetSize(uint32 nSizeLow, uint32 nSizeHigh);
	virtual ~CAssetSize();

	virtual void OnFinalRelease();

protected:
	DECLARE_MESSAGE_MAP()
	DECLARE_DISPATCH_MAP()
	DECLARE_INTERFACE_MAP()

	//the methods of IAssetSize
	afx_msg ULONG GetSizeLow();
	afx_msg ULONG GetSizeHigh();
	enum
	{
		dispidGetSizeLow = 1L,
		dispidGetSizeHigh = 2L
	};

private:

	uint32	m_nSizeLow;
	uint32	m_nSizeHigh;
};

#endif  // __ASSETSIZE_H__
