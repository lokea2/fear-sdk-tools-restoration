#ifndef __MATERIALINFOMGR_H__
#define __MATERIALINFOMGR_H__

#include <vector>

class CMaterialInfo;

class CMaterialInfoMgr
{
public:
	static CMaterialInfoMgr& GetSingleton();
	const char* GetBasePath() const;
	void SetBasePath(const char* pszBasePath);
	const CMaterialInfo* GetMaterialInfo(const char* pszFilename);
	void Free();

private:
	CMaterialInfoMgr();
	~CMaterialInfoMgr();

	char* m_pszBasePath;
	std::vector<CMaterialInfo*> m_Materials;
};

#endif
