#ifndef HKMONITORSTREAMTIMERS_H
#define HKMONITORSTREAMTIMERS_H
#include "hkbasedefs.h"
// Havok (third-party physics library): marks added to a timing stream that
// shares the scratch buffer's cursor and limit (hkMonitorStream.h).

extern char *hkMonitorStreamEnd; // cursor
extern char *hkMonitorStreamCapacityMinus16; // limit

// one mark: a label and the low half of the time stamp counter
struct hkMonitorStreamTimerCommand
{
	char const *m_commandAndMonitor;
	unsigned long m_time0;
	long m_time1;
};

HK_FORCE_INLINE void hkMonitorStreamWriteTimer(char const *command)
{
 hkMonitorStreamTimerCommand *mark = (hkMonitorStreamTimerCommand *)hkMonitorStreamEnd;
 mark->m_commandAndMonitor = command;
 unsigned long time;
 __asm
 {
  rdtsc
  mov time, eax
 }
 mark->m_time0 = time;
 hkMonitorStreamEnd = (char *)(mark + 1);
}
HK_FORCE_INLINE void hkMonitorStreamAddTimer(char const *command)
{
 if (hkMonitorStreamEnd < hkMonitorStreamCapacityMinus16)
  hkMonitorStreamWriteTimer(command);
}
/* a timer's begin ("Tt" and its name) and end ("Et") commands */
#define HK_TIMER_BEGIN(NAME) hkMonitorStreamAddTimer("Tt" NAME)
#define HK_TIMER_END() hkMonitorStreamAddTimer("Et")
#endif
