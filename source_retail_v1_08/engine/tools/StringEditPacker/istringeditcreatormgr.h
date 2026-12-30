// ----------------------------------------------------------------------- //
//
// MODULE  : istringeditcreatormgr.h
//
// PURPOSE : Declares the IStringEditCreatorMgr interface.  This interface is
//           used to create string keeper packed files.  To read them use the
//           IStringEditMgr interface.
//
// (restored from StringEditPacker.dll 1.08: the method order is the order of
// the virtual table; ReleaseDatabase, SaveDatabase and AddString are named by
// the asserts of the DLL, CreateDatabase is our name)
//
// ----------------------------------------------------------------------- //

#ifndef __ISTRINGEDITCREATORMGR_H__
#define __ISTRINGEDITCREATORMGR_H__

#ifndef __ISTRINGEDITMGR_H__
#include "istringeditmgr.h"
#endif

class ILTOutStream;

class IStringEditCreatorMgr
{
public:

	virtual ~IStringEditCreatorMgr() {}

	// creates a new, empty string keeper database
	virtual HSTRINGEDIT		CreateDatabase() = 0;

	// releases the string keeper database handle
	virtual void			ReleaseDatabase( HSTRINGEDIT hStringEdit ) = 0;

	// writes the database to the stream as a packed string keeper file
	virtual bool			SaveDatabase( HSTRINGEDIT hStringEdit, ILTOutStream* pOutFile ) = 0;

	// adds a string to the database, the voice path is optional
	virtual bool			AddString( HSTRINGEDIT hStringEdit, const char* szStringID, const wchar_t* wszValue, const char* szVoicePath ) = 0;
};

#endif  // __ISTRINGEDITCREATORMGR_H__
