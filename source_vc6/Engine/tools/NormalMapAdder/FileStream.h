//------------------------------------------------------------------------------
// FileStream.h
//
// A stream that reads or writes a file
// (File and names reconstructed.)
//------------------------------------------------------------------------------
#ifndef __FILESTREAM_H__
#define __FILESTREAM_H__

class ILTStream;

//opens a file with the given mode (see fopen), NULL if this is not possible
ILTStream* OpenFileStream(const char* pszFile, const char* pszMode);

#endif
