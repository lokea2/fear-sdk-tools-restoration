
// This module implements the image loading routines.

#ifndef __LOAD_PCX_H__
#define __LOAD_PCX_H__

	
	class ILTInStream;

    #ifndef __PIXELFORMAT_H__
	#include "pixelformat.h"
    #endif


	// TGA header.
	#pragma pack(1)
		class TGAHeader
		{
		public:
			uint8	m_IDLength;
			uint8	m_ColorMapType;
			uint8	m_ImageType;
			uint16	m_CMapStart;
			uint16	m_CMapLength;
			uint8	m_CMapDepth;
			uint16	m_XOffset;
			uint16	m_YOffset;
			uint16	m_Width;
			uint16	m_Height;
			uint8	m_PixelDepth;
			uint8	m_ImageDescriptor;
		};
	#pragma pack()


	// This is an image file loaded into memory.. 
	// LoadedBitmaps are just malloc()'d into one big block of memory.
	class LoadedBitmap
	{
	public:

						LoadedBitmap();
		void			Term();

		uint8&			Pixel(uint32 x, uint32 y) {return m_Data[y*m_Pitch+x];}


		// Tells what format the loaded image was.
		PFormat			m_Format;

		unsigned long	m_Width, m_Height, m_Pitch;
		CMoArray<uint8>	m_Data;
	};


	bool tga_Create2(ILTInStream *pStream, LoadedBitmap *pBitmap);


#endif  // __LOAD_PCX_H__
	
