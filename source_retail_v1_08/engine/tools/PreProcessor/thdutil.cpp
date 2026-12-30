// thdutil.cpp - date and time strings for the packer log (retail 0x100340D0 / 0x100340E0). The file name is ours.
#include <time.h>

void thd_GetTimeString(char* pszTime)
{
	_tzset();
	_strtime(pszTime);
}

void thd_GetDateString(char* pszDate)
{
	_tzset();
	_strdate(pszDate);
}
