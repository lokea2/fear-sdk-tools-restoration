// ----------------------------------------------------------------------- //
//
// MODULE  : stringeditcreatormgr.h
//
// PURPOSE : Declares CStringEditCreatorMgr, the implementation of the
//           IStringEditCreatorMgr interface.
//
// ----------------------------------------------------------------------- //

#ifndef __STRINGEDITCREATORMGR_H__
#define __STRINGEDITCREATORMGR_H__

#include "ltbasedefs.h"
#include "ltassert.h"
#include "ltstrutils.h"
#include "iltoutstream.h"
#include "istringeditcreatormgr.h"
#include "stringeditfile.h"
#include "StringTable.h"
#include <string>
#include <vector>
#include <algorithm>

// a string ID and the indices of its value and voice path
struct SStringEditID
{
	SStringEditID( uint32 nValue, uint32 nVoice )
	{
		m_idxValue = nValue;
		m_idxVoice = nVoice;
	}

	bool operator<( const SStringEditID& rhs ) const
	{
		return LTStrICmp( m_sStringID.c_str(), rhs.m_sStringID.c_str() ) < 0;
	}

	std::string		m_sStringID;
	uint32			m_idxValue;
	uint32			m_idxVoice;
};

// a member of the database that StringEditPacker never fills (our name)
struct SStringEditUnused
{
	std::wstring	m_sString;
};

// the database behind a handle (HSTRINGEDIT)
class CStringEdit
{
public:

	std::vector<SStringEditUnused>	m_Unused;
	std::vector<SStringEditID>		m_StringIDs;
	CStringTableTemplate<wchar_t, CStringTableHashCompare<wchar_t> >	m_Strings;
	CStringTableTemplate<char, CStringTableHashCompare<char> >			m_VoicePaths;
};

class CStringEditCreatorMgr : public IStringEditCreatorMgr
{
public:

	virtual HSTRINGEDIT		CreateDatabase();
	virtual void			ReleaseDatabase( HSTRINGEDIT hStringEdit );
	virtual bool			SaveDatabase( HSTRINGEDIT hStringEdit, ILTOutStream* pOutFile );
	virtual bool			AddString( HSTRINGEDIT hStringEdit, const char* szStringID, const wchar_t* wszValue, const char* szVoicePath );
};

#endif  // __STRINGEDITCREATORMGR_H__
