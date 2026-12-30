// A string that is compared without regard to case. The values of enums, the effects and the kept record links are lists of it: the
// exe has one std::find for all three. (All names are ours.)
#ifndef __GDBEDITNOCASESTRING_H__
#define __GDBEDITNOCASESTRING_H__

#include <string>
#include "ltstrutils.h"

class CGDBEditNoCaseString : public std::wstring
{
public:
	CGDBEditNoCaseString() {}
	CGDBEditNoCaseString(const wchar_t* sz) { std::wstring::operator=(sz); }

	bool operator==(const wchar_t* sz) const { return LTStrIEquals(c_str(), sz); }
};

#endif
