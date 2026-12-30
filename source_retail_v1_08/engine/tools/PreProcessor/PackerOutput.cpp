// Routes the preprocessor status output (tasks, progress, log messages)
// to the IPackerOutput interface supplied by the application.
// (FEAR-only file; name inferred from link order between Packer_PC and PackerProperty.cpp.
// Retail built it without the precompiled header: bdefs.h is not the first include.)

#include "ipackeroutput.h"
#include "bdefs.h"
#include "processing.h"
#include "ltstrutils.h"
#include <time.h>
#include <string>


class CPackerTask
{
public:
	CPackerTask(const char* pszName, bool bSetTask = true);
	~CPackerTask();

private:
	std::string m_sName;
	clock_t m_nStartTime;
};


static IPackerOutput*	g_pPackerOutput = NULL;
static int32			g_nStatusIndent = 0;


void SetPackerOutput(IPackerOutput* pOutput)
{
	g_pPackerOutput = pOutput;
}

bool CheckFileWriteable(const char* pszFilename)
{
	if (!g_pPackerOutput)
		return false;
	return g_pPackerOutput->CheckFileWriteable(pszFilename);
}

void ActivateTask(const char* pszTaskName)
{
	if (g_pPackerOutput)
	{
		g_pPackerOutput->CreateTask(pszTaskName);
		g_pPackerOutput->ActivateTask(pszTaskName);
	}
}

void ActivateSubTask(const char* pszSubTaskName)
{
	if (g_pPackerOutput)
		g_pPackerOutput->ActivateSubTask(pszSubTaskName);
}

void SetProgressBar(float fPercent)
{
	if (g_pPackerOutput)
		g_pPackerOutput->UpdateProgress(fPercent * 100.0f);
}

static void LogStatusText(EMsgType eType, const char* pszPrefix, const char* pszMsg, va_list marker)
{
	if (!g_pPackerOutput)
		return;

	char pszBuffer[512];
	LTVSNPrintF(pszBuffer, sizeof(pszBuffer), pszMsg, marker);

	char pszFinal[512];
	uint32 nIndent = LTMIN((uint32)g_nStatusIndent, (uint32)255) * 2;
	for (uint32 nChar = 0; nChar < nIndent; nChar++)
		pszFinal[nChar] = ' ';
	pszFinal[nIndent] = '\0';
	LTStrCat(pszFinal, pszPrefix, sizeof(pszFinal));
	LTStrCat(pszFinal, pszBuffer, sizeof(pszFinal));

	g_pPackerOutput->LogMessage(eType, pszFinal);
}

void ReportError(const char* pMsg, ...)
{
	va_list marker;
	va_start(marker, pMsg);
	LogStatusText(MSG_ERROR, "Error: ", pMsg, marker);
	va_end(marker);
}

void ReportWarning(const char* pMsg, ...)
{
	va_list marker;
	va_start(marker, pMsg);
	LogStatusText(MSG_WARNING, "Warning: ", pMsg, marker);
	va_end(marker);
}

void ReportMessage(const char* pMsg, ...)
{
	va_list marker;
	va_start(marker, pMsg);
	LogStatusText(MSG_NORMAL, "", pMsg, marker);
	va_end(marker);
}

void ReportVerbose(const char* pMsg, ...)
{
	va_list marker;
	va_start(marker, pMsg);
	LogStatusText(MSG_DEBUG, "Debug: ", pMsg, marker);
	va_end(marker);
}

void IndentStatus(int32 nDelta)
{
	int32 nIndent = g_nStatusIndent + nDelta;
	g_nStatusIndent = (nIndent < 0) ? 0 : nIndent;
}

CPackerTask::CPackerTask(const char* pszName, bool bSetTask) :
	m_sName(pszName),
	m_nStartTime(clock())
{
	ReportMessage(pszName);
	if (bSetTask)
		ActivateSubTask(pszName);
	IndentStatus(1);
}

CPackerTask::~CPackerTask()
{
	double fSeconds = (double)(clock() - m_nStartTime) / 1000.0;
	if (fSeconds >= 60.0)
	{
		double fMinutes = fSeconds / 60.0;
		uint32 nMinutes = (uint32)LTMAX(fMinutes, 0.0);
		fSeconds -= nMinutes * 60.0;
		ReportMessage("Finished %s: %dm %.2fs", m_sName.c_str(), nMinutes, fSeconds);
	}
	else
	{
		ReportMessage("Finished %s: %.2fs", m_sName.c_str(), fSeconds);
	}
	IndentStatus(-1);
}
