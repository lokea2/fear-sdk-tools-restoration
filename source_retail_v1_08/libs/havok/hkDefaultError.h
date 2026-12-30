#ifndef HKDEFAULTERROR_H
#define HKDEFAULTERROR_H
// Havok (third-party physics library): the bookkeeping of its default error
// handler (vtable 0x411da4): counts of reports per source location, and the
// report ids switched off.
#include "hkArrayUtil.h"
#include "hkbasedefs.h"
#include "hkReferencedObject.h"
#include "hkSerializable.h"
#include "hkOstream.h"

// a source location: a file name and a line in it
struct hkErrorLocation
{
	char const *file;
	long line;
};

struct hkErrorLocationCount
{
	char const *file;
	long line;
	long count;
};

// the count kept for each location
struct hkErrorLocationCounts
{
	ELEMENTS_2D91D0_MEMBERS(hkErrorLocationCount)

	~hkErrorLocationCounts()
	{
		if ((capacity_and_flags & 0x80000000) == 0)
		{
			hkMemoryInstance->deallocateChunk(data, (capacity_and_flags & 0x7fffffff) * sizeof(hkErrorLocationCount), 0x12);
		}
	}

	// the count of `location`, or none
	long *find(hkErrorLocation const &location);
	// the count of `location`, added (uncounted) when missing
	long *get(hkErrorLocation const &location);
	// removes `location`: 0 when it was there, 1 when it was not
	int remove(hkErrorLocation const &location);
};

struct hkErrorIdValue
{
	long id;
	long value;
};

// a value kept for each report id
struct hkErrorIdValues
{
	ELEMENTS_2D91D0_MEMBERS(hkErrorIdValue)

	~hkErrorIdValues()
	{
		if ((capacity_and_flags & 0x80000000) == 0)
			hkMemory::getInstance()->deallocateChunk(data, (capacity_and_flags & 0x7fffffff) * sizeof(hkErrorIdValue), 0x12);
	}

	HK_FORCE_INLINE long *find(long id)
	{
		for (long i = 0; i < size; i++)
		{
			if (data[i].id == id)
			{
				return &data[i].value;
			}
		}
		return 0;
	}
	// removes `id`: 0 when it was there, 1 when it was not
	int remove(long const &id);
	// the value of `id`, added (unset) when missing
	long *get(long const &id);
};

// the default error handler (vtable 0x411da4), the class 0x2d8780 constructs.
// Retail's table repeats 0x2d8640 in slots 6-8 and 0x2d86a0 in slots 9-11:
// three members with one body each, which the linker folded.
// Havok's stack tracer (hkStackTracer), used by the PC build's report display
class hkStackTracer : public hkReferencedObject
{
public:
	typedef void (__cdecl *printFunc)(char const *text, void *context);
	hkStackTracer();
	virtual ~hkStackTracer();
	void dumpStackTrace(unsigned long const *trace, int numtrace, printFunc pfunc, void *context) const;
	int getStackTrace(unsigned long *trace, int maxtrace);
};

class hkDefaultError : public hkReferencedObject
{
public:
	HK_DECLARE_CLASS_ALLOCATOR(0x13)

	// both lists start empty, with no storage of their own (defined where the
	// handler is constructed)
	hkDefaultError();

	hkErrorLocationCounts m_silencedLocations;
	hkErrorIdValues m_disabledIds;

	// reports at three levels, unless silenced
	virtual void error(char const *title, long id, char const *message, char const *file, long line);
	virtual void assertion(char const *title, long id, char const *message, char const *file, long line);
	virtual void warning(char const *title, long id, char const *message, char const *file, long line);
	// switches report `id` on or off
	virtual void setEnabled(long id, bool enabled);
	virtual hkReportFlag isEnabled(long id);
	// counts a silenced location up, or down (forgotten at zero)
	virtual void silenceLocation(char const *file, long line);
	virtual void silenceLocation2(char const *file, long line);
	virtual void silenceLocation3(char const *file, long line);
	virtual void unsilenceLocation(char const *file, long line);
	virtual void unsilenceLocation2(char const *file, long line);
	virtual void unsilenceLocation3(char const *file, long line);
	// writes one report, with the caller's stack when `stack_trace` is set (PC build of Havok;
	// the Xbox build had a non-virtual show with a level instead)
	virtual void showMessage(char const *title, long id, char const *message, char const *file, long line, hkReportFlag stackTrace);
	// writes `text` to the reporter's stream
	virtual void outputText(char const *text) const;
	// the name kept for a source file
	virtual char const *getFileName(char const *path) const;

	// whether a report from `file` at `line` with `id` is silenced
	hkReportFlag isSilenced(char const *file, long line, long id);
};

#endif
