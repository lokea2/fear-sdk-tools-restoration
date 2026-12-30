#ifndef __PACKMATERIAL_H__
#define __PACKMATERIAL_H__

#include "ltbasedefs.h"
#include <map>
#include <string>

class ILTInStream;
class CMaterialInstanceParam;
class CMaterialInfoMgr;
class CMaterialInfo;
struct SVertexDeclElement;

class CMaterialFile
{
public:
	CMaterialFile();
	virtual ~CMaterialFile();

	bool Load(ILTInStream& InFile, CMaterialInfoMgr& MaterialInfoMgr);
	bool Save(ILTOutStream& OutFile) const;
	const CMaterialInfo* GetMaterialInfo() const;
	uint32 GetNumInstanceParams() const;
	const CMaterialInstanceParam* GetInstanceParam(uint32 nIndex) const;
	const char* GetMaterialName() const;
	bool SetMaterial(const char* pszMaterial, CMaterialInfoMgr& MaterialInfoMgr, bool bPreserveValues);
	bool HasMaterialName() const;
	bool SetMaterialName(const char* pszName);
	bool SetMaterialInfo(const CMaterialInfo* pMaterialInfo, bool bPreserveValues);

private:
	void Free();

	const CMaterialInfo* m_pMaterialInfo;
	CMaterialInstanceParam** m_ppInstanceParams;
	uint32 m_nInstanceParams;
	char* m_pszMaterialName;
};

class CPackMaterialMgr
{
public:
	static CPackMaterialMgr& GetSingleton();
	CMaterialFile* GetMaterial(const char* pszMaterial);

private:
	CPackMaterialMgr() {}
	~CPackMaterialMgr();

	typedef std::map<std::string, CMaterialFile*> TMaterialMap;
	TMaterialMap m_Materials;
};

#endif
