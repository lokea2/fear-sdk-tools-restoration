// Lists that are strings with semicolons, such as "PC;Xenon". (File and function names reconstructed.)
#ifndef __STRINGLISTUTILS_H__
#define __STRINGLISTUTILS_H__

// Gets the next element of the list and moves the position on. The position starts at 0.
bool GetNextListElement(const char* pszList, uint32& nPos, char* pszElement, uint32 nElementLen);

// Tells if the list contains the element, whatever the case
bool IsInList(const char* pszElement, const char* pszList);

#endif
