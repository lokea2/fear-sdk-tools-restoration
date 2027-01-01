// The attribute data (schema side) of the value type StringID
#include "stdafx.h"
#include "GDBEditTypeStringID.h"
#include "StringEditRuntime.h"
#include "GDBEditTypeMgr.h"
#include "GDBEditSchemaAttribDataMgr.h"
#include "GDBEdit.h"
#include "BaseFrame.h"
#include "ValidationCore.h"
#include "AssetLibrarySource.h"
#include "streamsim_fear.h"
#include "ltstrutils.h"
#include "sys/win/mpstrconv.h"

// The packed string database. Its static object is released at the end of the program. (Our names.)
struct SStringDatabase
{
	~SStringDatabase() { Term(); }

	void Term()
	{
		if (m_pStringEditMgr && m_hDatabase)
			m_pStringEditMgr->ReleaseStringEdit(m_hDatabase);
		m_hDatabase = NULL;
		m_pStringEditMgr = NULL;
	}

	IStringEditMgr*	m_pStringEditMgr;
	HSTRINGEDIT		m_hDatabase;
};

static SStringDatabase s_StringDatabase;
static SGDBEditAttribDataRegister s_RegisterData(L"StringID", CGDBEditSchemaAttribDataStringID::Create);
bool CGDBEditSchemaAttribDataStringID::s_bDatabaseNotify = false;
static bool s_bRuntimeError = false;
static bool s_bDatabaseError = false;

int TermStringIDs()
{
	return 0;
}

static int OnStringDatabaseNotify(uint32 nMessage, void* pData, void* pUser)
{
	switch (nMessage)
	{
	case GDBEDIT_NOTIFY_OPENED:
		s_bRuntimeError = false;
		s_bDatabaseError = false;
		s_StringDatabase.Term();
		break;
	}
	return 0;
}

IStringEditMgr* CGDBEditTypeStringID::GetStringEditMgr()
{
	if (!s_StringDatabase.m_pStringEditMgr)
	{
		s_StringDatabase.m_pStringEditMgr = ::GetStringEditMgr(theApp.m_sRuntimeDir);
		if (!s_StringDatabase.m_pStringEditMgr)
		{
			if (!s_bRuntimeError)
			{
				((CBaseFrame*)AfxGetMainWnd())->MessageBox(L"Failed to locate 'StringEditRuntime.dll'.", L"StringEditRuntime.dll", MB_ICONERROR);
				s_bRuntimeError = true;
			}
			return NULL;
		}
	}
	return s_StringDatabase.m_pStringEditMgr;
}

HSTRINGEDIT CGDBEditTypeStringID::GetStringDatabase()
{
	if (!s_StringDatabase.m_pStringEditMgr)
	{
		s_StringDatabase.m_pStringEditMgr = GetStringEditMgr();
		if (!s_StringDatabase.m_pStringEditMgr)
			return NULL;
	}
	if (!s_StringDatabase.m_hDatabase)
	{
		if (::GetFileAttributes(theApp.m_GDBEditMgr.m_sStringDatabase.c_str()) == INVALID_FILE_ATTRIBUTES)
		{
			CString sError;
			sError.Format(L"The following packed string keeper database file was not found:\n\n%s", theApp.m_GDBEditMgr.m_sStringDatabase.c_str());
			((CBaseFrame*)AfxGetMainWnd())->MessageBox(sError, L"File Not Found", MB_ICONERROR);
			return NULL;
		}
		ILTInStream* pIn = OpenInFile(MPW2A(theApp.m_GDBEditMgr.m_sStringDatabase.c_str()));
		if (!pIn)
		{
			if (!s_bDatabaseError)
			{
				CString sError;
				sError.Format(L"Failed to open the following packed string database.\n\n%s", theApp.m_GDBEditMgr.m_sStringDatabase.c_str());
				((CBaseFrame*)AfxGetMainWnd())->MessageBox(sError, L"Failed to open packed string keeper database", MB_ICONERROR);
				s_bDatabaseError = true;
			}
			return NULL;
		}
		s_StringDatabase.m_hDatabase = s_StringDatabase.m_pStringEditMgr->CreateFromFile(pIn);
		if (!s_StringDatabase.m_hDatabase)
		{
			// The stream stays open if the message was shown before (the authors' mistake)
			if (!s_bDatabaseError)
			{
				CString sError;
				sError.Format(L"Failed to create string keeper object from the folowing file.\n\n%s", theApp.m_GDBEditMgr.m_sStringDatabase.c_str());
				((CBaseFrame*)AfxGetMainWnd())->MessageBox(sError, L"Invalid String Keeper Object", MB_ICONERROR);
				pIn->Release();
				s_bDatabaseError = true;
			}
			return NULL;
		}
		pIn->Release();
	}
	return s_StringDatabase.m_hDatabase;
}

CGDBEditSchemaAttribDataStringID::CGDBEditSchemaAttribDataStringID(const SGDBEditSchemaAttribParams& Params)
	: CGDBEditSchemaAttribData(Params)
{
	if (!s_bDatabaseNotify)
		s_bDatabaseNotify = theApp.m_GDBEditMgr.AddNotify(OnStringDatabaseNotify, this);
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataStringID::Create(const SGDBEditSchemaAttribParams& Params)
{
	CGDBEditSchemaAttribDataStringID* pData = new CGDBEditSchemaAttribDataStringID(Params);
	if (!pData)
		return NULL;
	pData->AddRef();
	return pData;
}

CGDBEditSchemaAttribData* CGDBEditSchemaAttribDataStringID::Clone() const
{
	CGDBEditSchemaAttribDataStringID* pData = new CGDBEditSchemaAttribDataStringID;
	if (!pData)
		return NULL;
	*pData = *this;
	pData->AddRef();
	return pData;
}
