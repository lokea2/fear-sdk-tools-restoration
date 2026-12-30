#ifndef __INCLUDERESOLVER_H__
#define __INCLUDERESOLVER_H__

#include "ltbasedefs.h"
#include <string>
#include <vector>

void ExtractPath(const char* pszFilename, char* pszOutPath, uint32 nOutLen);
void ResolvePath(const char* pszBasePath, const char* pszRelPath, char* pszOutPath, uint32 nOutLen);

enum D3DXINCLUDE_TYPE
{
	D3DXINC_LOCAL = 0,
	D3DXINC_SYSTEM = 1,
	D3DXINC_FORCE_DWORD = 0x7fffffff
};

struct ID3DXInclude
{
	virtual long __stdcall Open(D3DXINCLUDE_TYPE IncludeType, const char* pFileName,
		const void* pParentData, const void** ppData, unsigned int* pBytes) = 0;
	virtual long __stdcall Close(const void* pData) = 0;
};

class CIncludeResolver : public ID3DXInclude
{
public:
	explicit CIncludeResolver(const char* pszFilename);
	~CIncludeResolver();

	virtual long __stdcall Open(D3DXINCLUDE_TYPE IncludeType, const char* pszFilename,
		const void* pParentData, const void** ppData, unsigned int* pBytes);
	virtual long __stdcall Close(const void* pData);

private:
	void PushPath(const char* pszFilename);
	void PopPath();
	const char* GetCurrentPath() const;

	std::vector<std::string> m_PathStack;
};

#endif
