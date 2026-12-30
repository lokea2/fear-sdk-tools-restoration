// What the packers use to report to the dialog and to check out files. It is used by the packing thread, so everything is
// posted to the window. (File, class and member names reconstructed.)
#ifndef __PACKINGINTERFACE_H__
#define __PACKINGINTERFACE_H__

class CProjectDirInfo;
class IAssetSourceControl;

// Messages to the dialog. The strings are allocated with new [], the dialog frees them.
enum
{
	WM_PACKING_MESSAGE	= WM_USER + 550,	// severity, text
	WM_PACKING_FILE		= WM_USER + 551,	// platform, file name
	WM_PACKING_PROGRESS	= WM_USER + 552		// progress (0..PACKING_PROGRESS_RANGE)
};
#define PACKING_PROGRESS_RANGE	5000

enum EMessageSeverity
{
	eSeverity_Error,
	eSeverity_Warning,
	eSeverity_Message
};

// Posts a copy of a message to the window, if there is one
#define POST_PACKING_MESSAGE(pWnd, eSeverity, pszMessage) \
{ \
	if(pWnd) \
	{ \
		char* pszNewMessage = LTStrDup(pszMessage); \
		if(pszNewMessage) \
			(pWnd)->PostMessage(WM_PACKING_MESSAGE, (eSeverity), (LPARAM)pszNewMessage); \
	} \
}

class CPackingInterface
{
public:
	CPackingInterface(CWnd* pWnd, IAssetSourceControl* pSourceControl, const CProjectDirInfo* pProjectDir);
	~CPackingInterface();

	bool	CheckOutFile(const char* pszFilename);

	void	SetFile(const char* pszFilename, const char* pszPlatform);
	void	LogError(const char* pszMessage);
	void	LogWarning(const char* pszMessage);
	void	LogMessage(const char* pszMessage);
	void	SetProgress(float fProgress);

	const CProjectDirInfo&	GetProjectDir() const	{ return *m_pProjectDir; }

	static void	SendError(CWnd* pWnd, const char* pszMessage);

private:
	const CProjectDirInfo*	m_pProjectDir;
	CWnd*					m_pWnd;
	IAssetSourceControl*	m_pSourceControl;
};

#endif
