// @flags /O2 /GL-
// Havok (third-party physics library): hkDefaultError, its default error
// handler: reports at three levels unless their id is switched off or their
// source location is silenced, written with the caller's stack (PC build)
// to the console's error stream; and its lists of silenced locations and
// switched-off ids.
#include "hkString.h"
#include "hkOstream.h"
#include "hkDefaultError.h"

class hkConsoleStreams;
extern hkConsoleStreams *hkConsoleStreamsInstance;


#include "hkStreambufFactory.h"

static void __cdecl print_stack_line(char const *text, void *context);

// @retail 0x2d7f70
char const *hkDefaultError::getFileName(char const *path) const
{
	for (int i = 0; i < 2; i++)
	{
		char const *separator = hkString::strRchr(path, "/\\"[i]);
		if (separator)
		{
			path = separator + 1;
		}
	}
	return path;
}

// writes the report text to the reporter, then the stack below the caller
void hkDefaultError::showMessage(char const *title, long id, char const *message, char const *file, long line,
	hkReportFlag stackTrace)
{
	char id_text[12];
	hkString::sprintf(id_text, "0x%x", id);
	char buffer[0x200];
	hkOstream stream(buffer, sizeof(buffer), true);
	stream << file << '(' << (int)line << "): [" << id_text << "] " << title << " : '" << message
		<< "'\n";
	outputText(buffer);
	if (stackTrace.value)
	{
		hkStackTracer tracer;
		unsigned long trace[20];
		int ntrace = tracer.getStackTrace(trace, 20);
		if (ntrace > 2)
		{
			outputText("Stack trace is:\n");
			tracer.dumpStackTrace(trace + 2, ntrace - 2, print_stack_line, this);
		}
	}
}

// one line of the stack trace, written through the handler that asked for it
static void __cdecl print_stack_line(char const *text, void *context)
{
	((hkDefaultError *)context)->outputText(text);
}

// @retail 0x2d7fb0
void hkDefaultError::outputText(char const *text) const
{
	hkConsoleStreams *streams = hkConsoleStreamsInstance;
	hkOstreamManip::flush(*streams->getStdErr() << text);
}

// @retail 0x2d7fe0
hkReportFlag hkDefaultError::isEnabled(long id)
{
	return hkReportFlag(m_disabledIds.find(id) == 0);
}

// @retail 0x2d8030
void hkDefaultError::error(char const *title, long id, char const *message, char const *file, long line)
{
	if (!isSilenced(file, line, id).value)
	{
		showMessage(title, id, message, file, line, hkReportFlag(true));
		// a fatal report stops here (the PC build writes to address zero)
		*(int *)0 = 0;
	}
}

// @retail 0x2d82e0
void hkDefaultError::assertion(char const *title, long id, char const *message, char const *file, long line)
{
	if (!isSilenced(file, line, id).value)
	{
		showMessage(title, id, message, file, line, hkReportFlag(true));
		// a fatal report stops here (the PC build writes to address zero)
		*(int *)0 = 0;
	}
}

// @retail 0x2d81f0
hkReportFlag hkDefaultError::isSilenced(char const *file, long line, long id)
{
	hkErrorLocation location;
	location.file = getFileName(file);
	location.line = line;
	if (m_silencedLocations.find(location) != 0 || m_disabledIds.find(id) != 0)
	{
		return hkReportFlag(true);
	}
	return hkReportFlag(false);
}

// @retail 0x2d8280
long *hkErrorLocationCounts::find(hkErrorLocation const &location)
{
	for (long i = 0; i < size; i++)
	{
		if (data[i].line == location.line && hkString::strCasecmp(data[i].file, location.file) == 0)
		{
			return &data[i].count;
		}
	}
	return 0;
}

// @retail 0x2d8330
void hkDefaultError::warning(char const *title, long id, char const *message, char const *file, long line)
{
	if (!isSilenced(file, line, id).value)
	{
		showMessage(title, id, message, file, line, hkReportFlag(false));
	}
}

// @retail 0x2d8380
void hkDefaultError::setEnabled(long id, bool enabled)
{
	if (enabled)
	{
		if (m_disabledIds.find(id) != 0)
		{
			m_disabledIds.remove(id);
		}
	}
	else
	{
		if (m_disabledIds.find(id) == 0)
		{
			*m_disabledIds.get(id) = 1;
		}
	}
}

// @retail 0x2d8410
int hkErrorIdValues::remove(long const &id)
{
	for (long i = size - 1; i >= 0; i--)
	{
		if (data[i].id == id)
		{
			remove_at(i);
			return 0;
		}
	}
	return 1;
}

// @retail 0x2d8460
long *hkErrorIdValues::get(long const &id)
{
	for (long i = 0; i < size; i++)
	{
		if (data[i].id == id)
		{
			return &data[i].value;
		}
	}
	long index = size;
	resize(index + 1);
	hkErrorIdValue &entry = data[index];
	entry.id = id;
	return &entry.value;
}

// @retail 0x2d85a0
long *hkErrorLocationCounts::get(hkErrorLocation const &location)
{
	for (long i = 0; i < size; i++)
	{
		if (data[i].line == location.line && hkString::strCasecmp(data[i].file, location.file) == 0)
		{
			return &data[i].count;
		}
	}
	long index = size;
	resize(index + 1);
	hkErrorLocationCount &entry = data[index];
	entry.file = location.file;
	entry.line = location.line;
	return &entry.count;
}

// @retail 0x2d8640
void hkDefaultError::silenceLocation(char const *file, long line)
{
	hkErrorLocation location;
	location.file = getFileName(file);
	location.line = line;
	if (m_silencedLocations.find(location) == 0)
	{
		*m_silencedLocations.get(location) = 1;
	}
	else
	{
		++*m_silencedLocations.get(location);
	}
}

// @retail 0x2d8700
int hkErrorLocationCounts::remove(hkErrorLocation const &location)
{
	for (long i = size - 1; i >= 0; i--)
	{
		if (data[i].line == location.line && hkString::strCasecmp(data[i].file, location.file) == 0)
		{
			remove_at(i);
			return 0;
		}
	}
	return 1;
}

// @retail 0x2d86a0
void hkDefaultError::unsilenceLocation(char const *file, long line)
{
	hkErrorLocation location;
	location.file = getFileName(file);
	location.line = line;
	if (m_silencedLocations.find(location) != 0)
	{
		long *count = m_silencedLocations.get(location);
		if ((*count)-- == 0)
		{
			m_silencedLocations.remove(location);
		}
	}
}

// slots 7 and 8 of retail's table are 0x2d8640 again, and slots 10 and 11 are
// 0x2d86a0 again: members with the same bodies, folded by the linker.
void hkDefaultError::silenceLocation2(char const *file, long line)
{
	hkErrorLocation location;
	location.file = getFileName(file);
	location.line = line;
	if (m_silencedLocations.find(location) == 0)
	{
		*m_silencedLocations.get(location) = 1;
	}
	else
	{
		++*m_silencedLocations.get(location);
	}
}

void hkDefaultError::silenceLocation3(char const *file, long line)
{
	hkErrorLocation location;
	location.file = getFileName(file);
	location.line = line;
	if (m_silencedLocations.find(location) == 0)
	{
		*m_silencedLocations.get(location) = 1;
	}
	else
	{
		++*m_silencedLocations.get(location);
	}
}

void hkDefaultError::unsilenceLocation2(char const *file, long line)
{
	hkErrorLocation location;
	location.file = getFileName(file);
	location.line = line;
	if (m_silencedLocations.find(location) != 0)
	{
		long *count = m_silencedLocations.get(location);
		if ((*count)-- == 0)
		{
			m_silencedLocations.remove(location);
		}
	}
}

void hkDefaultError::unsilenceLocation3(char const *file, long line)
{
	hkErrorLocation location;
	location.file = getFileName(file);
	location.line = line;
	if (m_silencedLocations.find(location) != 0)
	{
		long *count = m_silencedLocations.get(location);
		if ((*count)-- == 0)
		{
			m_silencedLocations.remove(location);
		}
	}
}
