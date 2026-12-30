// The files that will be packed. (File, class and member names reconstructed.)
#ifndef __ASSETFILELIST_H__
#define __ASSETFILELIST_H__

class CAssetFileList
{
public:
	CAssetFileList();
	~CAssetFileList();

	void		FreeFiles();
	bool		AddFile(const char* pszFilename, const char* pszPlatform);

	uint32		GetNumFiles() const		{ return (uint32)m_Files.size(); }
	const char*	GetFilename(uint32 nFile) const;
	const char*	GetPlatform(uint32 nFile) const;

private:
	struct SFile
	{
		std::string	m_sFilename;
		std::string	m_sPlatform;
	};
	typedef std::vector<SFile*> TFileList;

	TFileList	m_Files;
};

#endif
