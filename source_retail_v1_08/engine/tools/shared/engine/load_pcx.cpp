
// This module implements the image loading routines.

#include "bdefs.h"
#include "load_pcx.h"
#include "iltinstream.h"


LoadedBitmap::LoadedBitmap()
{
	Term();
}

void LoadedBitmap::Term()
{
	m_Width = 0;
	m_Height = 0;
	m_Pitch = 0;
}


bool tga_Create2(ILTInStream *pStream, LoadedBitmap *pBitmap)
{
	char idField[256];
	uint32 y, lineSize, dataSize;
	uint8 *pLineData;
	uint8 alphaFill = 255; // alpha value for 24-bit TGAs
	TGAHeader hdr;

	pStream->Read(&hdr, sizeof(hdr));

	// We only support:
	// 32-bit data (or 24-bit, which has an alpha tacked on by this function)
	// Uncompressed image data
	// No palette
	// Not horizontally flipped
	if(hdr.m_ImageType != 2 || hdr.m_ColorMapType != 0 || (hdr.m_ImageDescriptor & (1<<4)) != 0)
		return false;

	// Read whatever ID stuff there is.
	pStream->Read(idField, hdr.m_IDLength);

	lineSize = (uint32)hdr.m_Width * sizeof(uint32);
	dataSize = lineSize * hdr.m_Height;
	if(!pBitmap->m_Data.SetSize(dataSize))
	return false;

	// choose which way we want to scan the image: top to bottom, or bottom to top
	bool flipImage = (hdr.m_ImageDescriptor & (1<<5)) != 0;

	if (hdr.m_PixelDepth == 32) {

		for(y=0; y < hdr.m_Height; y++)
		{
			if( flipImage )
				pLineData = &pBitmap->m_Data[y * lineSize];
			else
				pLineData = &pBitmap->m_Data[(hdr.m_Height-y-1) * lineSize];
			pStream->Read(pLineData, lineSize);
		}
	}
	else if (hdr.m_PixelDepth == 24) {

		for(y=0; y < hdr.m_Height; y++)
		{
			for (uint32 z=0; z <lineSize; z += sizeof(uint32)) 
			{
				if( flipImage )
					pLineData = &pBitmap->m_Data[(y * lineSize) + z];
				else
					pLineData = &pBitmap->m_Data[((hdr.m_Height-y-1) * lineSize) + z];

				// add the three color bytes
				pStream->Read(pLineData, 3 * sizeof(uint8));

				// and tack on alpha byte
				*(pLineData + 3 * sizeof(uint8)) = alphaFill;
			}
		}
	}
	else return false;

	pBitmap->m_Format.Init(BPP_32, 0xFF000000, 0x00FF0000, 0x0000FF00, 0x000000FF);
	pBitmap->m_Width = hdr.m_Width;
	pBitmap->m_Height = hdr.m_Height;
	pBitmap->m_Pitch = hdr.m_Width * sizeof(uint32);
	return true;
}
