
#include "bdefs.h"
#include "pixelformat.h"


uint32 g_PixelBytes[NUM_BIT_TYPES] = {1, 1, 2, 4, 0, 0, 0, 1};		//! added 1 at the end for BPP_32P -- jyl


static void GetMaskBounds(uint32 mask, uint32 *pLeft, uint32 *pRight)
{
	uint32 testMask, i;

	// Starting with 1, find out where the mask starts.
	*pRight = 0;
	testMask = 1;
	for(i=0; i < 32; i++)
	{
		if(testMask & mask)
			break;
		
		testMask <<= 1;
		(*pRight)++;
	}

	// Now find where it ends.
	*pLeft = *pRight;
	for(i=0; i < 32; i++)
	{
		if(!(testMask & mask))
			break;
		
		testMask <<= 1;
		(*pLeft)++;
	}
}


static void SetBitCountAndRightShift(PFormat *pFormat, uint32 iPlane)
{
	uint32 left, right;

	GetMaskBounds(pFormat->m_Masks[iPlane], &left, &right);
	pFormat->m_nBits[iPlane] = left - right;
	pFormat->m_FirstBits[iPlane] = right;
}


void PFormat::Init(BPPIdent bpp, uint32 aMask, uint32 rMask, uint32 gMask, uint32 bMask)
{
	uint32 i;

	m_BPP = bpp;
	m_Masks[CP_ALPHA] = aMask;
	m_Masks[CP_RED] = rMask;
	m_Masks[CP_GREEN] = gMask;
	m_Masks[CP_BLUE] = bMask;

	for(i=0; i < NUM_COLORPLANES; i++)
	{
		SetBitCountAndRightShift(this, i);
	}
}


void PFormat::InitPValueFormat()
{
	Init(BPP_32, PVALUE_ALPHAMASK, PVALUE_REDMASK, PVALUE_GREENMASK, PVALUE_BLUEMASK);
}


uint32 PFormat::GetNumPixelBytes()
{
	return g_PixelBytes[m_BPP];
}


uint32 CalcImageSize(BPPIdent bpp, uint32 width, uint32 height)
{
	if(IsBPPCompressed(bpp))
	{
		if(bpp == BPP_S3TC_DXT1)
			return (width * height) >> 1;
		else
			return width * height;
	}
	else
	{
		return width * height * g_PixelBytes[bpp];
	}
}
