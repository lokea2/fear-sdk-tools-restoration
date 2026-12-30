#ifndef __GDISURFACE_H__
#define __GDISURFACE_H__

// A memory surface used to draw one thumbnail at a time.
class CGDISurface
{
public:
	CGDISurface() : m_hBitmap(NULL), m_hOldBitmap(NULL), m_pBits(NULL), m_hDC(NULL) {}
	~CGDISurface() { Destroy(); }
	bool Create(int nWidth, int nHeight, uint8 nDepth);

	// Takes a copy of the picture
	bool SetBitmap(HBITMAP hBitmap);

	// Replaces a color of the picture, with 24 or 32 bits per pixel
	bool ReplaceColor(uint32 nFrom, uint32 nTo);

	HBITMAP DetachBitmap();
	void AttachBitmap();
	HBITMAP GetHandle() const { return m_hBitmap; }
	HDC GetDC() const { return m_hDC; }
	CDC* GetCDC() const { return CDC::FromHandle(m_hDC); }
	BOOL IsValid() const { return m_hDC != NULL; }
	BITMAP GetBitmap() const { return m_Bitmap; }
	void* GetBits() const { return m_pBits; }
	int GetPitch() const { return m_nPitch; }
	void Destroy();

private:
	HBITMAP m_hBitmap;
	HGDIOBJ m_hOldBitmap;
	void* m_pBits;
	BITMAP m_Bitmap;
	BITMAPINFO m_Info;
	HDC m_hDC;
	int m_nPitch;
};

#endif // __GDISURFACE_H__
