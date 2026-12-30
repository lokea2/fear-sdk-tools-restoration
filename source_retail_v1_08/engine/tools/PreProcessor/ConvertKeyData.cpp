// This is used to add all key information used by KeyFramer objects to
// blind data chunks within the world.  Key data can come from either
// Key objects, or from a seperate key data file.

#include "bdefs.h"
#include "editregion.h"
#include "preworld.h"
#include "proputils.h"
#include "processing.h"
#include "node_ops.h"
#include "ltamgr.h"
#include "ltaloadonlyalloc.h"
#include "geomroutines.h"
#include "lteulerangles.h"
#include "iltoutconverter.h"
#include "ltstrutils.h"
#include <vector>
#include <string>
#include <algorithm>


#define KEYFRAMER_BLINDOBJECTID		0x6aaf0884		// just a random, but constant 32-bit ID

// creates a little endian converter that appends to the given buffer (PreWorld.cpp)
ILTOutConverter* CreateBlindDataConverter(std::vector<uint8>& Buffer);

static const char* g_pszInterpolationTypes[] = { "Linear", "Bezier" };

enum EKeyInterpolation
{
	eKeyInterpolation_Linear,
	eKeyInterpolation_Bezier,
	eKeyInterpolation_Count
};


class KeyData
{
public:
	KeyData( CWorldNode* key );
	KeyData( CLTANode* keyNode, const LTRigidTransform& tKeyFramer );
	~KeyData()
	{
		delete [] m_pszCommand;
		delete [] m_pszSound;
	}

	void Write( uint32 nInterpolation, float& fTime, ILTOutConverter& Out, ILTOutConverter& Strings )
	{
		uint32 nCommandLen = m_pszCommand ? strlen(m_pszCommand) : 0;
		uint32 nSoundLen = m_pszSound ? strlen(m_pszSound) : 0;

		uint32 nStringOffset = (uint32)-1;
		if( nCommandLen || nSoundLen )
		{
			nStringOffset = (uint32)Strings.GetPos();
			for( uint32 i = 0; i < nCommandLen; i++ )
				Strings << (int8)m_pszCommand[i];
			Strings << (int8)0;
			for( uint32 j = 0; j < nSoundLen; j++ )
				Strings << (int8)m_pszSound[j];
			Strings << (int8)0;
		}

		fTime += m_fTimeStamp;
		Out << fTime;
		Out << nStringOffset;
		Out << m_tTransform;
		if( nInterpolation == eKeyInterpolation_Bezier )
		{
			Out << m_vBezierPrev;
			Out << m_vBezierNext;
		}
	}

	uint32 GetKeySize( uint32 nInterpolation ) const
	{
		uint32 nSize = 36;
		if( nInterpolation == eKeyInterpolation_Bezier )
			nSize += 24;
		return nSize;
	}

	uint32 GetStringSize() const
	{
		uint32 nCommandLen = LTStrLen( m_pszCommand );
		uint32 nSoundLen = LTStrLen( m_pszSound );
		if( nCommandLen || nSoundLen )
			return nSoundLen + nCommandLen + 2;
		return 0;
	}

	LTRigidTransform	m_tTransform;
	LTVector			m_vBezierPrev;
	LTVector			m_vBezierNext;
	float				m_fTimeStamp;
	char*				m_pszSound;
	char*				m_pszCommand;
};


static uint32 GetInterpolationType( CWorldNode* keyFramer )
{
	CStringProp* prop = (CStringProp*)keyFramer->GetPropertyList()->GetMatchingProp( "Interpolation", LT_PT_STRING );
	if( prop )
	{
		for( uint32 i = 0; i < eKeyInterpolation_Count; i++ )
		{
			if( LTStrIEquals( g_pszInterpolationTypes[i], prop->GetString() ) )
				return i;
		}
	}
	return eKeyInterpolation_Linear;
}


// a cached external key file
class CKeyFile
{
public:
	CKeyFile() :
		m_Allocator( 0x40000 ),
		m_pRoot( NULL )
	{
	}
	~CKeyFile()
	{
		Term();
	}

	void Term()
	{
		m_sName.clear();
		m_Allocator.FreeNode( m_pRoot );
		m_pRoot = NULL;
		m_Keys.clear();
		m_Allocator.FreeAllMemory();
	}

	bool Load( const char* pszFile );

	const char* GetName() const
	{
		return m_sName.c_str();
	}

	static const char* GetKeyName( const CLTANode* pKey )
	{
		return pKey->GetElement(0)->GetValue();
	}

	CLTANode* FindKey( const char* pszKeyName )
	{
		int32 nLow = 0;
		int32 nHigh = (int32)m_Keys.size() - 1;
		while( nLow <= nHigh )
		{
			int32 nMid = (nLow + nHigh + 1) / 2;
			const char* pszMidName = GetKeyName( m_Keys[nMid] );
			int32 nCmp = LTStrICmp( pszKeyName, pszMidName );
			if( nCmp < 0 )
				nHigh = nMid - 1;
			else if( nCmp > 0 )
				nLow = nMid + 1;
			else
				return m_Keys[nMid];
		}
		return NULL;
	}

	std::string				m_sName;
	CLTALoadOnlyAlloc		m_Allocator;
	CLTANode*				m_pRoot;
	std::vector<CLTANode*>	m_Keys;
};

// all external key files loaded while converting a level
class CKeyFileCache
{
public:
	~CKeyFileCache()
	{
		Term();
	}

	void Term()
	{
		for( std::vector<CKeyFile*>::iterator it = m_Files.begin(); it != m_Files.end(); it++ )
			delete *it;
		m_Files.clear();
	}

	CKeyFile* GetKeyFile( const char* pszFile );

	std::vector<CKeyFile*>	m_Files;
};


static CWorldNode* FindKey( std::vector<CWorldNode*>& keys, const char* baseKeyName, uint32 keyNum )
{
	char keyName[256];

	if( (keyNum > 0) && (keyNum < 10) )
		LTSNPrintF( keyName, LTARRAYSIZE(keyName), "%s0%d", baseKeyName, keyNum );
	else
		LTSNPrintF( keyName, LTARRAYSIZE(keyName), "%s%d", baseKeyName, keyNum );

	for( std::vector<CWorldNode*>::iterator it = keys.begin(); it != keys.end(); it++ )
	{
		CWorldNode* curKey = *it;
		const char* curName = curKey->GetName();
		if( !LTStrICmp( curName, keyName ) )
			return curKey;
	}

	return NULL;
}


static CLTANode* FindKeyFromFile( CKeyFile* pKeyFile, const char* baseKeyName, uint32 keyNum )
{

























































































































































































































































































































































































































































































	ASSERT( pKeyFile && baseKeyName );
	char keyName[256];

	if( (keyNum > 0) && (keyNum < 10) )
		LTSNPrintF( keyName, LTARRAYSIZE(keyName), "%s0%d", baseKeyName, keyNum );
	else
		LTSNPrintF( keyName, LTARRAYSIZE(keyName), "%s%d", baseKeyName, keyNum );

	return pKeyFile->FindKey( keyName );
}


static void GetKeyDataSize( uint32 nInterpolation, std::vector<KeyData*>& keyData, uint32& nKeySize, uint32& nStringSize )
{
	nKeySize = 0;
	nStringSize = 0;

	nKeySize += 12;

	for( std::vector<KeyData*>::iterator it = keyData.begin(); it != keyData.end(); it++ )
	{
		nKeySize += (*it)->GetKeySize( nInterpolation );
		nStringSize += (*it)->GetStringSize();
	}
}


KeyData::KeyData( CWorldNode* key )
{
	m_tTransform.Init();

	CVectorProp* posProp = (CVectorProp*)key->GetPropertyList()->GetMatchingProp( "Pos", LT_PT_VECTOR );
	if( posProp )
		m_tTransform.m_vPos = posProp->m_Vector;

	CRotationProp* rotProp = (CRotationProp*)key->GetPropertyList()->GetMatchingProp( "Rotation", LT_PT_ROTATION );
	LTVector vRot;
	if( rotProp )
		vRot = rotProp->GetEulerAngles();
	else
		vRot.Init();
	m_tTransform.m_rRot = LTRotation( vRot.x, vRot.y, vRot.z );

	CRealProp* timeProp = (CRealProp*)key->GetPropertyList()->GetMatchingProp( "TimeStamp", LT_PT_REAL );
	if( timeProp )
		m_fTimeStamp = timeProp->m_Value;
	else
		m_fTimeStamp = 0.0f;

	m_pszSound = NULL;
	CStringProp* soundProp = (CStringProp*)key->GetPropertyList()->GetMatchingProp( "SoundName", LT_PT_STRING );
	if( soundProp && soundProp->GetString() )
		m_pszSound = LTStrDup( soundProp->GetString() );

	m_pszCommand = NULL;
	CCommandProp* commandProp = (CCommandProp*)key->GetPropertyList()->GetMatchingProp( "Command", LT_PT_COMMAND );
	if( commandProp )
	{
		const char* pszCommand = commandProp->GetParsedString();
		if( pszCommand )
			m_pszCommand = LTStrDup( pszCommand );
	}

	CVectorProp* bezPrevProp = (CVectorProp*)key->GetPropertyList()->GetMatchingProp( "BezierPrev", LT_PT_VECTOR );
	if( bezPrevProp )
		m_vBezierPrev = m_tTransform * bezPrevProp->m_Vector;
	else
		m_vBezierPrev = m_tTransform.m_vPos;

	CVectorProp* bezNextProp = (CVectorProp*)key->GetPropertyList()->GetMatchingProp( "BezierNext", LT_PT_VECTOR );
	if( bezNextProp )
		m_vBezierNext = m_tTransform * bezNextProp->m_Vector;
	else
		m_vBezierNext = m_tTransform.m_vPos;
}


KeyData::KeyData( CLTANode* keyNode, const LTRigidTransform& tKeyFramer )
{
	m_tTransform.Init();

	CLTANode* posNode = CLTAUtil::ShallowFindList( keyNode, "pos" );
	if( posNode && posNode->GetNumElements() == 4 )
	{
		m_tTransform.m_vPos.x = GetFloat( posNode->GetElement(1) );
		m_tTransform.m_vPos.y = GetFloat( posNode->GetElement(2) );
		m_tTransform.m_vPos.z = GetFloat( posNode->GetElement(3) );
	}

	LTVector vRot( 0.0f, 0.0f, 0.0f );
	CLTANode* rotNode = CLTAUtil::ShallowFindList( keyNode, "rot" );
	if( rotNode && rotNode->GetNumElements() == 4 )
	{
		vRot.x = GetFloat( rotNode->GetElement(1) );
		vRot.y = GetFloat( rotNode->GetElement(2) );
		vRot.z = GetFloat( rotNode->GetElement(3) );
	}
	m_tTransform.m_rRot = LTRotation( vRot.x, vRot.y, vRot.z );

	m_tTransform = tKeyFramer * m_tTransform;

	CLTANode* timeNode = CLTAUtil::ShallowFindList( keyNode, "time" );
	if( timeNode && timeNode->GetNumElements() == 2 )
		m_fTimeStamp = GetFloat( timeNode->GetElement(1) );
	else
		m_fTimeStamp = 0.0f;

	m_pszSound = NULL;
	CLTANode* soundNode = CLTAUtil::ShallowFindList( keyNode, "sound" );
	if( soundNode && soundNode->GetNumElements() == 2 )
	{
		const char* pszSound = GetString( soundNode->GetElement(1) );
		if( pszSound )
			m_pszSound = LTStrDup( pszSound );
	}

	m_pszCommand = NULL;
	CLTANode* commandNode = CLTAUtil::ShallowFindList( keyNode, "command" );
	if( commandNode && commandNode->GetNumElements() == 2 )
	{
		const char* pszCommand = GetString( commandNode->GetElement(1) );
		if( pszCommand )
			m_pszCommand = LTStrDup( pszCommand );
	}

	CLTANode* bezPrevNode = CLTAUtil::ShallowFindList( keyNode, "bezierprev" );
	if( bezPrevNode && bezPrevNode->GetNumElements() == 4 )
	{
		m_vBezierPrev.x = GetFloat( bezPrevNode->GetElement(1) );
		m_vBezierPrev.y = GetFloat( bezPrevNode->GetElement(2) );
		m_vBezierPrev.z = GetFloat( bezPrevNode->GetElement(3) );
		m_vBezierPrev = m_tTransform * m_vBezierPrev;
	}
	else
		m_vBezierPrev = m_tTransform.m_vPos;

	CLTANode* bezNextNode = CLTAUtil::ShallowFindList( keyNode, "beziernext" );
	if( bezNextNode && bezNextNode->GetNumElements() == 4 )
	{
		m_vBezierNext.x = GetFloat( bezNextNode->GetElement(1) );
		m_vBezierNext.y = GetFloat( bezNextNode->GetElement(2) );
		m_vBezierNext.z = GetFloat( bezNextNode->GetElement(3) );
		m_vBezierNext = m_tTransform * m_vBezierNext;
	}
	else
		m_vBezierNext = m_tTransform.m_vPos;
}


static uint32 FindObjectsWithBaseName( CEditRegion* region, const char* baseName, std::vector<CWorldNode*>& objects )
{
	objects.clear();

	uint32 baseNameLen = LTStrLen( baseName );

	for( uint32 curObj = 0; curObj < region->m_Objects.GetSize(); curObj++ )
	{
		CBaseEditObj* pObj = region->m_Objects[curObj];
		if( pObj->GetType() != Node_Object )
			continue;

		const char* objName = pObj->GetName();
		if( objName && LTSubStrIEquals( objName, baseName, baseNameLen ) )
		{
			char keyName[256];
			uint32 keyNum = atoi( &objName[baseNameLen] );
			if( (keyNum > 0) && (keyNum < 10) )
				LTSNPrintF( keyName, LTARRAYSIZE(keyName), "%s0%d", baseName, keyNum );
			else
				LTSNPrintF( keyName, LTARRAYSIZE(keyName), "%s%d", baseName, keyNum );

			if( LTStrIEquals( keyName, objName ) )
				objects.push_back( pObj );
		}
	}

	return objects.size();
}


static uint32 FindObjectsOfType( CEditRegion* region, const char* objectType, std::vector<CWorldNode*>& objects )
{
	objects.clear();

	for( uint32 i = 0; i < region->m_Objects.GetSize(); i++ )
	{
		CBaseEditObj* curObj = region->m_Objects[i];
		if( (curObj->GetType() == Node_Object) && curObj->GetClassName() && !LTStrCmp( curObj->GetClassName(), objectType ) )
			objects.push_back( curObj );
	}

	return objects.size();
}


static bool KeyNameLess( CLTANode* pLeft, CLTANode* pRight )
{
	const char* pszLeft = CKeyFile::GetKeyName(pLeft);
	const char* pszRight = CKeyFile::GetKeyName(pRight);
	return LTStrICmp( pszLeft, pszRight ) < 0;
}


static bool AddKeyData( CEditRegion* region, CPreMainWorld* world, CWorldNode* keyFramer, std::vector<KeyData*>& keyData )
{
	uint32 nInterpolation = GetInterpolationType( keyFramer );

	std::vector<uint8> blindData;
	ILTOutConverter* pOut = CreateBlindDataConverter( blindData );
	if( !pOut )
		return false;

	std::vector<uint8> stringData;
	ILTOutConverter* pStrings = CreateBlindDataConverter( stringData );
	if( !pStrings )
	{
		pOut->Release();
		return false;
	}

	uint32 nKeySize, nStringSize;
	GetKeyDataSize( nInterpolation, keyData, nKeySize, nStringSize );

	float fTime = 0.0f;
	*pOut << (uint32)1;
	*pOut << (uint32)keyData.size();
	*pOut << nKeySize;

	for( std::vector<KeyData*>::iterator it = keyData.begin(); it != keyData.end(); it++ )
	{
		(*it)->Write( nInterpolation, fTime, *pOut, *pStrings );
		delete *it;
	}

	pOut->Release();
	pStrings->Release();

	blindData.insert( blindData.end(), stringData.begin(), stringData.end() );

	uint32 nIndex;
	if( !world->AddBlindObjectData( blindData, KEYFRAMER_BLINDOBJECTID, nIndex ) )
		return false;

	// tag the keyframer with the index of the blind data containing its key data
	CRealProp* prop = (CRealProp*)keyFramer->GetPropertyList()->GetMatchingProp( "KeyDataIndex", LT_PT_REAL );
	if( !prop )
	{
		ReportError( "Found out of date object.  Please resave this level before reprocessing." );
		return false;
	}

	prop->SetValue( (float)nIndex + 0.1f );

	return true;
}


// convert key objects to blind keyframer data
static bool ConvertKeyFramerObjects( CEditRegion* region, CPreMainWorld* world, CWorldNode* keyFramer, const char* baseKeyName, std::vector<CWorldNode*>& keys )
{
	std::vector<KeyData*> keyData;
	keyData.reserve( keys.size() );

	uint32 curKeyNum = 0;
	CWorldNode* curKey;

	while( (curKey = FindKey( keys, baseKeyName, curKeyNum )) != NULL )
	{
		keyData.push_back( new KeyData( curKey ) );
		curKeyNum++;
	}

	// warn the user if not all the keys were used
	if( curKeyNum != keys.size() )
		ReportWarning( "There were unused keys (duplicates or out of sequence) on KeyFramer: %s", keyFramer->GetName() );

	if( !AddKeyData( region, world, keyFramer, keyData ) )
		return false;

	return true;
}


bool CKeyFile::Load( const char* pszFile )
{
	Term();

	char fullName[MAX_PATH];
	LTSNPrintF( fullName, LTARRAYSIZE(fullName), "%s\\%s", g_pGlobs->m_ProjectDir, pszFile );

	m_sName = pszFile;

	CLTAReader reader;
	if( !reader.Open( fullName, CLTAUtil::IsFileCompressed( fullName ) ) )
	{
		Term();
		return false;
	}

	m_pRoot = CLTANodeReader::LoadNode( &reader, "keys", &m_Allocator );
	if( m_pRoot && m_pRoot->IsList() )
	{
		CLTANode* keyList = m_pRoot->GetElement(1);
		if( keyList->IsList() )
		{
			m_Keys.reserve( keyList->GetNumElements() );
			for( uint32 i = 0; i < keyList->GetNumElements(); i++ )
			{
				CLTANode* pKey = keyList->GetElement(i);
				if( pKey->IsList() && (pKey->GetNumElements() >= 1) && pKey->GetElement(0)->IsAtom() )
					m_Keys.push_back( pKey );
			}

			std::sort( m_Keys.begin(), m_Keys.end(), KeyNameLess );

			return true;
		}
	}

	Term();
	return false;
}


CKeyFile* CKeyFileCache::GetKeyFile( const char* pszFile )
{
	for( std::vector<CKeyFile*>::iterator it = m_Files.begin(); it != m_Files.end(); it++ )
	{
		if( LTStrIEquals( pszFile, (*it)->GetName() ) )
			return *it;
	}

	CKeyFile* pKeyFile = new CKeyFile;
	if( !pKeyFile )
		return NULL;

	if( !pKeyFile->Load( pszFile ) )
	{
		ReportError( "Error: unable to open the keyframe file %s", pszFile );
		delete pKeyFile;
		return NULL;
	}

	m_Files.push_back( pKeyFile );
	return pKeyFile;
}


// convert a key data file to blind keyframer data
static bool ConvertKeyFramerFile( CEditRegion* region, CPreMainWorld* world, CWorldNode* keyFramer, const char* keyFileName, const char* baseKeyName, CKeyFileCache& keyFiles )
{
	// keyframer just doesn't have any key data
	if( LTStrEmpty( keyFileName ) )
		return true;

	LTVector kfPos = keyFramer->GetPos();
	LTVector kfRot = keyFramer->GetOr();
	LTRigidTransform tKeyFramer( kfPos, LTRotation( kfRot.x, kfRot.y, kfRot.z ) );

	CKeyFile* pKeyFile = keyFiles.GetKeyFile( keyFileName );
	if( !pKeyFile )
		return false;

	std::vector<KeyData*> keyData;
	keyData.reserve( pKeyFile->m_Keys.size() );

	uint32 curKeyNum = 0;
	CLTANode* curKeyNode;
	while( (curKeyNode = FindKeyFromFile( pKeyFile, baseKeyName, curKeyNum )) != NULL )
	{
		keyData.push_back( new KeyData( curKeyNode, tKeyFramer ) );
		curKeyNum++;
	}

	if( !AddKeyData( region, world, keyFramer, keyData ) )
		return false;

	return true;
}


static bool ConvertKeyFramer( CEditRegion* region, CPreMainWorld* world, CWorldNode* keyFramer, CKeyFileCache& keyFiles )
{
	CStringProp* prop = (CStringProp*)keyFramer->GetPropertyList()->GetMatchingProp( "BaseKeyName", LT_PT_STRING );
	CRealProp* indexProp = (CRealProp*)keyFramer->GetPropertyList()->GetMatchingProp( "KeyDataIndex", LT_PT_REAL );

	if( !prop || !indexProp )
	{
		ReportError( "Found out of date object.  Please update objects before reprocessing." );
		return false;
	}

	indexProp->SetValue( -1.0f );

	CStringProp* fileProp = (CStringProp*)keyFramer->GetPropertyList()->GetMatchingProp( "ExternalKeyFile", LT_PT_STRING );
	const char* keyFileName = fileProp ? fileProp->GetString() : NULL;

	if( LTStrEmpty( keyFileName ) )
	{
		std::vector<CWorldNode*> keys;
		FindObjectsWithBaseName( region, prop->GetString(), keys );
		return ConvertKeyFramerObjects( region, world, keyFramer, prop->GetString(), keys );
	}
	else
	{
		return ConvertKeyFramerFile( region, world, keyFramer, keyFileName, prop->GetString(), keyFiles );
	}
}


// given an edit region, it will go through finding keyframers
// Key data for these keyframers will be packed into
// blind object data chunks, and all key objects will be
// removed from the edit region
bool ConvertKeyData( CEditRegion* region, CPreMainWorld* world )
{
	CKeyFileCache keyFiles;
	std::vector<CWorldNode*> keyFramers;

	FindObjectsOfType( region, "KeyFramer", keyFramers );

	for( std::vector<CWorldNode*>::iterator it = keyFramers.begin(); it != keyFramers.end(); it++ )
	{
		if( !ConvertKeyFramer( region, world, *it, keyFiles ) )
			return false;
	}

	std::vector<CWorldNode*> keys;
	FindObjectsOfType( region, "Key", keys );
	for( std::vector<CWorldNode*>::iterator kit = keys.begin(); kit != keys.end(); kit++ )
		no_DestroyNode( region, *kit, false );

	return true;
}
