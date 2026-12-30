// ----------------------------------------------------------------------- //
//
// MODULE  : stringeditcreatormgr.cpp
//
// PURPOSE : Implements the IStringEditCreatorMgr interface, which creates
//           string keeper packed files.
//
// ----------------------------------------------------------------------- //

#include "stringeditcreatormgr.h"

// A packed file is written in three blocks, each padded to a dword:
//
//   StringEditFileHeader
//   the string table: the string IDs sorted without case (char), then the
//                     values (wchar_t), then the voice paths (char), every
//                     string padded to a dword
//   one StringEditIndex for each string ID, in the order of the IDs
//
// (restored from StringEditPacker.dll 1.08: the asserts are on the lines of
// the original file, the comments are ours)

//----------------------------------------------------------------------------
// WriteMemoryPaddedBlock
//
// copies a block into the buffer, pads it to the next dword and moves the
// buffer pointer past it
//----------------------------------------------------------------------------
void WriteMemoryPaddedBlock( uint8** ppOut, const void* pData, uint32 nSize )
{
	const uint32 knAlignPad = 0;

	memcpy( *ppOut, pData, nSize );

	uint32 nPaddedSize = (nSize + 3) & ~3;
	uint32 nSizeToPad = nPaddedSize - nSize;

	// the pad is taken from knAlignPad
	LTASSERT( nSizeToPad <= sizeof(knAlignPad), "WriteMemoryPaddedBlock - Not enough buffer to pad file without overflow." );

	if( nSizeToPad )
		memcpy( *ppOut + nSize, &knAlignPad, nSizeToPad );

	*ppOut += nPaddedSize;
}

//----------------------------------------------------------------------------
// WritePaddedBlock
//
// writes a block to the file and pads it to the next dword
//----------------------------------------------------------------------------
LTRESULT WritePaddedBlock( ILTOutStream* pOutFile, const void* pData, uint32 nSize )
{
	const uint32 knAlignPad = 0;
	LTRESULT hResult = pOutFile->Write( pData, nSize );
	if( hResult != LT_OK )
		return hResult;

	uint32 nSizeToPad = ((nSize + 3) & ~3) - nSize;
	LTASSERT( nSizeToPad <= sizeof(knAlignPad), "WritePaddedBlock - Not enough buffer to pad file without overflow." );

	if( nSizeToPad )
	{
		hResult = pOutFile->Write( &knAlignPad, nSizeToPad );
		if( hResult != LT_OK )
			return hResult;
	}

	return LT_OK;
}

extern "C" __declspec(dllexport) IStringEditCreatorMgr* GetIStringEditCreatorMgr()
{
	static CStringEditCreatorMgr s_StringEditCreatorMgr;
	return &s_StringEditCreatorMgr;
}

HSTRINGEDIT CStringEditCreatorMgr::CreateDatabase()
{
	return new CStringEdit;
}

void CStringEditCreatorMgr::ReleaseDatabase( HSTRINGEDIT hStringEdit )
{
	LTASSERT( hStringEdit, __FUNCTION__ );
	if( !hStringEdit )
		return;

	delete hStringEdit;
}

// writes the database to the stream as a packed string keeper file
bool CStringEditCreatorMgr::SaveDatabase( HSTRINGEDIT hStringEdit, ILTOutStream* pOutFile )
{
	LTASSERT( hStringEdit, __FUNCTION__ );
	LTASSERT( pOutFile, __FUNCTION__ );
	if( !hStringEdit || !pOutFile )
	{
		return false;
	}

	// sort the string IDs without case
	std::sort( hStringEdit->m_StringIDs.begin(), hStringEdit->m_StringIDs.end() );

	uint32 nNumStringIDs = hStringEdit->m_StringIDs.size();

	// the string count of the header counts the string IDs and the values:
	// both are in the string table, the IDs first
	uint32 nNumStrings = hStringEdit->m_StringIDs.size() + hStringEdit->m_Strings.GetNumStrings();

	// fill in the header
	StringEditFileHeader Header;
	Header.m_dwFourCC = STRINGEDIT_FILE_FOURCC;
	Header.m_dwVersion = STRINGEDIT_FILE_VERSION;
	Header.m_nIDCount = nNumStringIDs;
	Header.m_nStringCount = nNumStrings;
	Header.m_nVoiceCount = hStringEdit->m_VoicePaths.GetNumStrings();

	// build the index table: one index for each string ID, in the order of
	// the sorted IDs
	uint32 nIndexBytes = nNumStringIDs * sizeof(StringEditIndex);
	StringEditIndex* pIndices = new StringEditIndex[nNumStringIDs];
	if( !pIndices )
	{
		return false;
	}

	for( uint32 nCurrID = 0; nCurrID < nNumStringIDs; nCurrID++ )
	{
		pIndices[nCurrID].m_idxValue = hStringEdit->m_StringIDs[nCurrID].m_idxValue;
		pIndices[nCurrID].m_idxVoice = hStringEdit->m_StringIDs[nCurrID].m_idxVoice;
	}

	// determine the size of the string table: every string ID with its
	// terminator is padded to a dword, the values and the voice paths are
	// padded as whole blocks (their strings are padded already)
	uint32 nStringTableBytes = 0;
	for( uint32 nCurrID = 0; nCurrID < hStringEdit->m_StringIDs.size(); nCurrID++ )
	{
		nStringTableBytes += (LTStrLen( hStringEdit->m_StringIDs[nCurrID].m_sStringID.c_str() ) + 1 + 3) & ~3;
	}
	nStringTableBytes += (hStringEdit->m_Strings.GetSize() * sizeof(wchar_t) + 3) & ~3;
	nStringTableBytes += (hStringEdit->m_VoicePaths.GetSize() + 3) & ~3;

	Header.m_nStringTableSize = nStringTableBytes;

	// build the string table
	uint8* pStringTableBuffer = new uint8[nStringTableBytes];
	if( !pStringTableBuffer )
	{
		delete [] pIndices;
		return false;
	}

	uint8* ptrStringTableBuffer = pStringTableBuffer;

	// the string IDs, in the order of the index table: the reader counts them
	// to find the string of an index
	for( uint32 nCurrID = 0; nCurrID < hStringEdit->m_StringIDs.size(); nCurrID++ )
	{
		// (the copy is not used, the retail code makes it)
		std::string sStringID = hStringEdit->m_StringIDs[nCurrID].m_sStringID;
		uint32 nLength = LTStrLen( hStringEdit->m_StringIDs[nCurrID].m_sStringID.c_str() ) + 1;
		WriteMemoryPaddedBlock( &ptrStringTableBuffer, hStringEdit->m_StringIDs[nCurrID].m_sStringID.c_str(), nLength );
	}

	// the values, written as one block: their strings are padded already
	const CStringTableTemplate<wchar_t, CStringTableHashCompare<wchar_t> >& Strings = hStringEdit->m_Strings;
	WriteMemoryPaddedBlock( &ptrStringTableBuffer, Strings.GetData(), Strings.GetSize() * sizeof(wchar_t) );

	// the voice paths (the block is written even when it is empty)
	const CStringTableTemplate<char, CStringTableHashCompare<char> >& VoicePaths = hStringEdit->m_VoicePaths;
	WriteMemoryPaddedBlock( &ptrStringTableBuffer, VoicePaths.GetData(), VoicePaths.GetSize() );

	// the size computed above must have been exact (the IDs, the values and
	// the voice paths fill the table)
	LTASSERT( (uint32)(ptrStringTableBuffer - pStringTableBuffer) <= nStringTableBytes, "CStringEditCreatorMgr::SaveDatabase - String Table Buffer Overflow!" );

	// write the header
	if( WritePaddedBlock( pOutFile, &Header, sizeof(Header) ) != LT_OK )
	{
		delete [] pStringTableBuffer;
		delete [] pIndices;
		return false;
	}

	// write the string table
	if( WritePaddedBlock( pOutFile, pStringTableBuffer, nStringTableBytes ) != LT_OK )
	{
		delete [] pStringTableBuffer;
		delete [] pIndices;
		return false;
	}

	// write the index table
	if( WritePaddedBlock( pOutFile, pIndices, nIndexBytes ) != LT_OK )
	{
		delete [] pStringTableBuffer;
		delete [] pIndices;
		return false;
	}

	// all three blocks are written
	delete [] pStringTableBuffer;
	delete [] pIndices;
	return true;
}

// adds a string ID with its value and, if there is one, its voice path
// (the string ID itself is not checked for duplicates)
//
// the value and the voice path go into their string tables only once (a value
// used by several IDs is stored once), the ID keeps their indices
bool CStringEditCreatorMgr::AddString( HSTRINGEDIT hStringEdit, const char* szStringID, const wchar_t* wszValue, const char* szVoicePath )
{
	LTASSERT( hStringEdit, __FUNCTION__ );
	LTASSERT( szStringID, __FUNCTION__ );
	LTASSERT( wszValue, __FUNCTION__ );
	if( !hStringEdit || !szStringID || !wszValue )
		return false;

	uint32 nValueIndex = hStringEdit->m_Strings.AddString( wszValue );

	uint32 nVoiceIndex;
	if( szVoicePath )
		nVoiceIndex = hStringEdit->m_VoicePaths.AddString( szVoicePath );
	else
		nVoiceIndex = INVALID_STRINGEDIT_INDEX;

	SStringEditID& StringID = *hStringEdit->m_StringIDs.insert( hStringEdit->m_StringIDs.end(), SStringEditID( nValueIndex, nVoiceIndex ));
	StringID.m_sStringID = szStringID;

	return true;
}
