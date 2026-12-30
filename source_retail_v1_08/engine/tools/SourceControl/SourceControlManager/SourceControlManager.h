// SourceControlManager.h
// The source control manager: knows the source control modules that are registered on the machine and makes them
#ifndef __SOURCECONTROLMANAGER_H__
#define __SOURCECONTROLMANAGER_H__

#include "COMServer.h"

class CSourceControlManager : public CCOMServer<ISourceControlManager, &IID_ISourceControlManager, &LIBID_MPFSourceControl, MPSourceControlManager_Version>
{
public:

	CSourceControlManager();
	virtual ~CSourceControlManager();

	STDMETHODIMP EnumerateProviders(SAFEARRAY** pszDescription, SAFEARRAY** ppGUID);
	STDMETHODIMP CreateProvider(GUID guidProvider, ISourceControlProvider** ppProvider);
	STDMETHODIMP GetDefaultProvider(GUID* pguidProvider);
};

#endif  // __SOURCECONTROLMANAGER_H__
