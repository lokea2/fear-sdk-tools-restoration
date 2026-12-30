//------------------------------------------------------------------------------
// TexPixelFormats.cpp
//
// The commonly used pixel formats
// (File name reconstructed.)
//------------------------------------------------------------------------------
#include "texpixelformat.h"

const CTexPixelFormat& CTexPixelFormat::ARGB8888()
{
	static const CTexPixelFormat s_Format(4, 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
	return s_Format;
}

const CTexPixelFormat& CTexPixelFormat::XRGB8888()
{
	static const CTexPixelFormat s_Format(4, 0x00FF0000, 0x0000FF00, 0x000000FF, 0);
	return s_Format;
}

const CTexPixelFormat& CTexPixelFormat::RGB888()
{
	static const CTexPixelFormat s_Format(3, 0x00FF0000, 0x0000FF00, 0x000000FF, 0);
	return s_Format;
}

const CTexPixelFormat& CTexPixelFormat::RGB565()
{
	static const CTexPixelFormat s_Format(2, 0xF800, 0x07E0, 0x001F, 0);
	return s_Format;
}

const CTexPixelFormat& CTexPixelFormat::RGB555()
{
	static const CTexPixelFormat s_Format(2, 0x7C00, 0x03E0, 0x001F, 0);
	return s_Format;
}

const CTexPixelFormat& CTexPixelFormat::ARGB1555()
{
	static const CTexPixelFormat s_Format(2, 0x7C00, 0x03E0, 0x001F, 0x8000);
	return s_Format;
}

const CTexPixelFormat& CTexPixelFormat::ARGB4444()
{
	static const CTexPixelFormat s_Format(2, 0x0F00, 0x00F0, 0x000F, 0xF000);
	return s_Format;
}

const CTexPixelFormat& CTexPixelFormat::DXT1()
{
	static const CTexPixelFormat s_Format(eTexPixel_DXT1);
	return s_Format;
}

const CTexPixelFormat& CTexPixelFormat::DXT3()
{
	static const CTexPixelFormat s_Format(eTexPixel_DXT3);
	return s_Format;
}

const CTexPixelFormat& CTexPixelFormat::DXT5()
{
	static const CTexPixelFormat s_Format(eTexPixel_DXT5);
	return s_Format;
}
