// Checks out the files that are packed. (File, class and member names reconstructed.)
#ifndef __ASSETSOURCECONTROL_H__
#define __ASSETSOURCECONTROL_H__

class CProjectDirInfo;
class CSourceControlMgr;

class IAssetSourceControl
{
public:
	virtual ~IAssetSourceControl()	{}
	virtual bool	CheckOutFile(const char* pszFilename) = 0;
};

class CAssetSourceControl : public IAssetSourceControl
{
public:
	CAssetSourceControl(CWnd* pWnd);
	virtual ~CAssetSourceControl();

	bool			Init(const CProjectDirInfo& ProjectDir, bool bSelectProvider);
	void			Term();

	virtual bool	CheckOutFile(const char* pszFilename);

private:
	CWnd*				m_pWnd;
	CSourceControlMgr*	m_pSourceControlMgr;
};

#endif
