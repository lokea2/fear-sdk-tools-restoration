// Owns the material instances that are created by the editor.
#ifndef __DEDITMATERIALINSTANCEMGR_H__
#define __DEDITMATERIALINSTANCEMGR_H__

#include <vector>
#include "d_filemgr.h"
#include "packmaterial.h"

class CMaterialInstanceParam_Texture;

class CDEditMaterialInstance : public CMaterialFile
{
public:
	CDEditMaterialInstance();
	virtual ~CDEditMaterialInstance();

	// Connects the material with its file
	void SetFileIdent(DFileIdent* pIdent);
	void ReleaseFileIdent();

	// Sorts the texture parameters into the mappings that use them. This is needed whenever the
	// parameters of the material changed
	bool BuildTexturePasses();

	// Finds the files of the textures and gets the size
	bool UpdateTextures();

	uint32 GetNumPasses() const;
	uint32 GetNumTextures(uint32 nPass) const;
	DFileIdent* GetTexture(uint32 nPass, uint32 nTexture) const;

	// The texture that stands for the material in the windows
	DFileIdent* GetPreviewTexture() const;

	// The size of the texture when it is put on a surface
	float		m_fDefaultWidth;
	float		m_fDefaultHeight;

private:
	struct STexturePass
	{
		STexturePass() : nNumTextures(0), ppTextures(NULL) {}
		~STexturePass() { delete [] ppTextures; }

		bool Init(uint32 nTextures);

		uint32 nNumTextures;
		DFileIdent** ppTextures;
		const CMaterialInstanceParam_Texture** ppParams;
	};

	void FreeTexturePasses();

	const CMaterialInstanceParam_Texture* m_pPreviewParam;
	DFileIdent* m_pPreviewTexture;
	STexturePass* m_pTexturePasses;
	uint32 m_nTexturePasses;
	DFileIdent* m_pFileIdent;
};

class CDEditMaterialInstanceMgr
{
public:
	static CDEditMaterialInstanceMgr& GetSingleton();
	~CDEditMaterialInstanceMgr();

	// Sets the directory that holds the materials
	bool Init(const char* pszBasePath);
	void Term();

	// The manager of the shaders
	CMaterialInfoMgr& GetMaterialInfoMgr();

	// Returns the instance of a material file, it is loaded when it is used for the first time.
	// NULL if it can not be loaded
	CDEditMaterialInstance* GetMaterialInstance(DFileIdent* pIdent);
	CDEditMaterialInstance* GetMaterialInstance(const char* pszFilename);

	void DestroyMaterialInstance(CDEditMaterialInstance* pInstance);

private:
	CDEditMaterialInstanceMgr() {}

	typedef std::vector<CDEditMaterialInstance*> TInstanceList;
	TInstanceList	m_Instances;

	static CDEditMaterialInstanceMgr s_Singleton;
};

#endif // __DEDITMATERIALINSTANCEMGR_H__
