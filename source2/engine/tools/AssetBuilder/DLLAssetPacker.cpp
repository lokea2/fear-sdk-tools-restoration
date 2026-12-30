#include "stdafx.h"
#include "DLLAssetPacker.h"
#include "PackingInterface.h"
#include "IPackerImpl.h"
#include "IPackerOutput.h"
#include "PackerPropList.h"

// Passes the messages of a packer on to the packing interface
class CDLLPackerOutput : public IPackerOutput
{
public:
	CDLLPackerOutput(CPackingInterface* pInterface) : m_pInterface(pInterface)	{}
	virtual ~CDLLPackerOutput()		{}

	virtual bool	CreateTask(const char* pszTaskName)				{ return true; }
	virtual bool	ActivateTask(const char* pszTaskName)			{ return true; }
	virtual bool	ActivateSubTask(const char* pszSubTaskName)		{ return true; }
	virtual bool	UpdateProgress(float fProgress)					{ return true; }

	virtual bool	CheckFileWriteable(const char* pszFilename)		{ return m_pInterface->CheckOutFile(pszFilename); }

	virtual bool	LogMessage(EMsgType nStatus, const char* pszMsg)
	{
		switch(nStatus)
		{
		case MSG_ERROR:
			m_pInterface->LogError(pszMsg);
			break;
		case MSG_WARNING:
			m_pInterface->LogWarning(pszMsg);
			break;
		case MSG_NORMAL:
			m_pInterface->LogMessage(pszMsg);
			break;
		}
		return true;
	}

	virtual bool	LogMessageH(EMsgType nStatus, const char* pszHelpMsg, const char* pszMsg)
	{
		return LogMessage(nStatus, pszHelpMsg);
	}

private:
	CPackingInterface*	m_pInterface;
};

CDLLAssetPacker::CDLLAssetPacker(const char* pszDLL) :
	m_hModule(NULL),
	m_pfnAssociatePacker(NULL)
{
	m_hModule = LoadLibrary(pszDLL);
	if(m_hModule)
		m_pfnAssociatePacker = (TAssociatePackerFn)GetProcAddress(m_hModule, "AssociatePacker");
}

CDLLAssetPacker::~CDLLAssetPacker()
{
	FreeLibrary(m_hModule);
}

bool CDLLAssetPacker::IsAvailable() const
{
	return m_pfnAssociatePacker != NULL;
}

bool CDLLAssetPacker::SupportsFile(const char* pszFilename, const char* pszPlatform)
{
	if(!m_pfnAssociatePacker)
		return false;
	return m_pfnAssociatePacker(pszFilename) != NULL;
}

bool CDLLAssetPacker::PackFile(const char* pszFilename, const char* pszPlatform, CPackingInterface* pInterface)
{
	if(!m_pfnAssociatePacker)
		return false;

	IPackerImpl* pPacker = m_pfnAssociatePacker(pszFilename);
	if(!pPacker)
		return false;

	CPackerPropList PropList;
	if(!SetupProperties(pszFilename, pszPlatform, &PropList))
		return false;

	CDLLPackerOutput Output(pInterface);
	return pPacker->Process(pszFilename, &PropList, &Output);
}
