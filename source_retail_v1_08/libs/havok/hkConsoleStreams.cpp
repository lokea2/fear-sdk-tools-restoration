// @flags /O2 /GL-
#include "hkReferencedObject.h"
#include "hkOstream.h"

extern hkReferencedObject *hkStreambufFactoryInstance;

#include "hkStreambufFactory.h"

static void release_stream_reference(hkStreamWriter *stream)
{
	--stream->m_referenceCount;
	if (stream->m_referenceCount == 0)
	{
		delete stream;
	}
}

// The holders acquire references, then the factory's original references
// are released. Stream ids one and two select the two standard outputs.
// @retail 0x2d7570
hkConsoleStreams::hkConsoleStreams()
	: m_stdOut(((hkStreambufFactoryView *)hkStreambufFactoryInstance)->openConsole(1)),
	  m_stdErr(((hkStreambufFactoryView *)hkStreambufFactoryInstance)->openConsole(2))
{
	release_stream_reference(m_stdOut.m_writer);
	release_stream_reference(m_stdErr.m_writer);
}
// @retail 0x2d7650
hkOstream *hkConsoleStreams::getStdOut()
{
	return &m_stdOut;
}
// @retail 0x2d7660
hkOstream *hkConsoleStreams::getStdErr()
{
	return &m_stdErr;
}
// @retail 0x2d7670 deleting hkConsoleStreams
// @retail 0x2d76a0 destructor hkConsoleStreams
