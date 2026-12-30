// Helpers of the value type Time.
// (The file is ours: the executable calls IsValidTime from GDBEditTypeTime.cpp instead of inlining it, and both functions stand before that file.)
#include "stdafx.h"
#include "GDBEditTypeTime.h"

void CGDBEditTypeTime::SplitTime(int32 nTime, int& nHours, int& nMinutes, int& nSeconds, int& nMilliseconds)
{
	nTime = abs(nTime);
	nHours = nTime / 3600000;
	nMinutes = nTime / 60000 - 60 * nHours;
	nSeconds = nTime / 1000 - 60 * (nMinutes + 60 * nHours);
	nMilliseconds = nTime - 1000 * (nSeconds + 60 * (nMinutes + 60 * nHours));
}

bool CGDBEditTypeTime::IsValidTime(int32 nTime)
{
	if (!GetTimeAttribData()->m_bAllowNegative && nTime < 0)
		return false;
	return true;
}
