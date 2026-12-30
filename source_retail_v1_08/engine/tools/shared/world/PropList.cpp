//
//   (c) 1998-1999 Monolith Productions, Inc.  All Rights Reserved
//
// ---------------------------------------------------------------
//
//------------------------------------------------------------------
//
//	FILE	  : PropList.cpp
//
//	PURPOSE	  : Implements CPropList and related classes.
//
//	CREATED	  : December 1 1996
//
//
//------------------------------------------------------------------

// Includes....
#include "bdefs.h"
#include "proplist.h"
#include "genericprop_setup.h"
#include "geomroutines.h"
#include "ltanode.h"
#include "ltanodebuilder.h"
#include "ltamgr.h"
#include "ltasaveutils.h"
#include "iltoutconverter.h"


static const char* g_pszEmptyString = "";
static const char* g_pszEmptyStringID = "";

extern bool ConvertSourceToRuntimeFilename(const char* pszSrc, char* pszDst, uint32 nDstLen);

uint32 WriteAlignedString(ILTOutConverter &OutFile, uint64 nBaseOffset, const char* pszStr)
{
	uint32 nOffset = (uint32)(OutFile.GetPos() - nBaseOffset);
	uint32 nLen = pszStr ? strlen(pszStr) : 0;
	uint32 nSize = nLen + 1;

	for (uint32 i = 0; i < nSize; ++i)
	{
		OutFile << (int8)pszStr[i];
	}

	uint32 nRem = nSize & 3;
	if (nRem)
	{
		for (uint32 i = 4 - nRem; i > 0; --i)
		{
			OutFile << (int8)0;
		}
	}

	return nOffset;
}


// ----------------------------------------------------------------------- //
// CBaseProp.
// ----------------------------------------------------------------------- //

CBaseProp::CBaseProp( const char *pName )
{
	m_PropFlags = 0;

	m_pPropDef = NULL;

	LTStrCpy( m_Name, pName ? pName : "", MAX_PROPNAME_LEN );
}

void CBaseProp::SetName( const char *pName )
{
	LTStrCpy( m_Name, pName, MAX_PROPNAME_LEN );
}

void CBaseProp::Copy( CBaseProp *pOther )
{
	m_Type = pOther->m_Type;
	m_PropFlags = pOther->m_PropFlags;
	m_pPropDef = pOther->m_pPropDef;
	LTStrCpy( m_Name, pOther->m_Name, MAX_PROPNAME_LEN );
}

// ----------------------------------------------------------------------- //
// CStringProp.
// ----------------------------------------------------------------------- //

CStringProp::CStringProp( const char *pName ) : CBaseProp(pName)
{
	m_String = (char*)g_pszEmptyString;
	m_Type = LT_PT_STRING;
}

CStringProp::~CStringProp()
{
	FreeString();
}

uint32 CStringProp::SaveData( ILTOutConverter &OutFile, uint64 nBaseOffset )
{
	if (m_PropFlags & PF_FILENAME)
	{
		char szFilename[MAX_PATH];
		ConvertSourceToRuntimeFilename(GetString(), szFilename, LTARRAYSIZE(szFilename));
		return WriteAlignedString(OutFile, nBaseOffset, szFilename);
	}
	return WriteAlignedString(OutFile, nBaseOffset, GetString());
}

void CStringProp::LoadDataLTA( CLTANode* pNode )
{
	SetString( PairCdr( CLTAUtil::ShallowFindList(pNode, "data" ) ) );
}

void CStringProp::SaveDataLTA( CLTAFile* pFile, uint32 level )
{
	pFile->WriteStrF("( data \"%s\") ", m_String );
}




void CStringProp::SaveDataLTA( CLTANodeBuilder &lb )
{
	SaveStringLTANamed("data", lb, m_String);
}

void CStringProp::FreeString()
{
	if (m_String != g_pszEmptyString)
	{
		delete [] m_String;
		m_String = (char*)g_pszEmptyString;
	}
}

void CStringProp::Copy( CBaseProp *pOther )
{
	CBaseProp::Copy(pOther);
	SetString(((CStringProp*)pOther)->m_String);
}

void CStringProp::SetString(const char *lpszString)
{
	if (lpszString == m_String)
	{
		return;
	}

	FreeString();

	if (!lpszString)
	{
		m_String = (char*)g_pszEmptyString;
		return;
	}

	const size_t nLength = strlen(lpszString);
	if (!nLength)
	{
		m_String = (char*)g_pszEmptyString;
		return;
	}

	m_String = LTStrDup(lpszString);
	if (!m_String)
		m_String = (char*)g_pszEmptyString;
}

void CStringProp::SetupGenericProp(GenericProp *pProp)
{
	pProp->SetString(m_String);
}



// ----------------------------------------------------------------------- //
// CVectorProp.
// ----------------------------------------------------------------------- //

CVectorProp::CVectorProp( const char *pName ) : CBaseProp(pName)
{
	m_Vector.Init( 0.0f, 0.0f, 0.0f );
	m_Type = LT_PT_VECTOR;
}

uint32 CVectorProp::SaveData( ILTOutConverter &OutFile, uint64 nBaseOffset )
{
	uint32 nOffset = (uint32)(OutFile.GetPos() - nBaseOffset);
	OutFile << m_Vector;
	return nOffset;
}

void CVectorProp::LoadDataLTA( CLTANode* pNode )
{
	CLTANode* pVectorNode = PairCdrNode(CLTAUtil::ShallowFindList( CLTAUtil::ShallowFindList(pNode, "data" ), "vector"));
	if( pVectorNode && pVectorNode->GetNumElements() == 3 )
	{
		m_Vector.x = GetFloat(pVectorNode->GetElement(0));
		m_Vector.y = GetFloat(pVectorNode->GetElement(1));
		m_Vector.z = GetFloat(pVectorNode->GetElement(2));
	}
}
inline void SavePropertyVectorLTA(const char* pszName, CLTANodeBuilder& Builder, LTVector& vValue);
void CVectorProp::SaveDataLTA( CLTAFile* pFile, uint32 level )
{
	pFile->WriteStrF("( data ( vector (%f %f %f) ) ) ", m_Vector.x, m_Vector.y, m_Vector.z );
}

void CVectorProp::SaveDataLTA( CLTANodeBuilder &lb )
{
	lb.Push("data");
		SavePropertyVectorLTA("vector", lb, m_Vector);
	lb.Pop();
}

void CVectorProp::Copy( CBaseProp *pOther )
{
	CBaseProp::Copy(pOther);
	m_Vector = ((CVectorProp*)pOther)->m_Vector;
}

void CVectorProp::SetupGenericProp(GenericProp *pProp)
{
	if (m_Type == LT_PT_COLOR)
		pProp->SetColor(m_Vector);
	else
		pProp->SetVector(m_Vector);
}



// ----------------------------------------------------------------------- //
// CRotationProp.
// ----------------------------------------------------------------------- //

CRotationProp::CRotationProp(const char *pName) : CBaseProp(pName)
{
	m_Type = LT_PT_ROTATION;
}

uint32 CRotationProp::SaveData( ILTOutConverter &OutFile, uint64 nBaseOffset )
{
	LTRotation rRot(m_EulerAngles.x, m_EulerAngles.y, m_EulerAngles.z);
	uint32 nOffset = (uint32)(OutFile.GetPos() - nBaseOffset);
	OutFile << rRot;
	return nOffset;
}

void CRotationProp::LoadDataLTA( CLTANode* pNode )
{
	CLTANode* pRotationNode = PairCdrNode(CLTAUtil::ShallowFindList( CLTAUtil::ShallowFindList(pNode, "data" ), "eulerangles"));
	if( pRotationNode && pRotationNode->GetNumElements() == 3 )
	{
		m_EulerAngles.x = GetFloat(pRotationNode->GetElement(0));
		m_EulerAngles.y = GetFloat(pRotationNode->GetElement(1));
		m_EulerAngles.z = GetFloat(pRotationNode->GetElement(2));
	}
}

void CRotationProp::SaveDataLTA( CLTAFile* pFile, uint32 level )
{
	pFile->WriteStrF("( data (eulerangles (%f %f %f) ) ) ", 
		m_EulerAngles.x, 
		m_EulerAngles.y, 
		m_EulerAngles.z );
}

void CRotationProp::SaveDataLTA( CLTANodeBuilder &lb )
{
	lb.Push("data");
		SavePropertyVectorLTA("eulerangles", lb, m_EulerAngles );
	lb.Pop();
}

void CRotationProp::Copy(CBaseProp *pOther)
{
	CBaseProp::Copy(pOther);
	m_EulerAngles = ((CRotationProp*)pOther)->GetEulerAngles();
}

void CRotationProp::SetupGenericProp(GenericProp *pProp)
{
	LTRotation rRot(m_EulerAngles.x, m_EulerAngles.y, m_EulerAngles.z);
	pProp->SetRotation(rRot);
}



// ----------------------------------------------------------------------- //
// CColorProp.
// ----------------------------------------------------------------------- //

CColorProp::CColorProp( const char *pName ) : CVectorProp(pName)
{
	m_Type = LT_PT_COLOR;
}



// ----------------------------------------------------------------------- //
// CRealProp.
// ----------------------------------------------------------------------- //

CRealProp::CRealProp( const char *pName ) : CBaseProp(pName)
{
	m_Value = 0.0f;
	m_Type = LT_PT_REAL;
}

uint32 CRealProp::SaveData( ILTOutConverter &OutFile, uint64 nBaseOffset )
{
	if (m_Type == LT_PT_LONGINT)
		return (uint32)m_Value;
	else
		return *(uint32*)&m_Value;
}

void CRealProp::LoadDataLTA( CLTANode* pNode )
{
	m_Value = GetFloat( PairCdrNode(CLTAUtil::ShallowFindList(pNode, "data" )) );
}

void CRealProp::SaveDataLTA( CLTAFile* pFile, uint32 level )
{
	pFile->WriteStrF("( data %f )", m_Value );
}

void CRealProp::SaveDataLTA( CLTANodeBuilder &lb )
{
	SaveFloatLTANamed("data", lb, m_Value );
}

void CRealProp::Copy( CBaseProp *pOther )
{
	CBaseProp::Copy(pOther);
	m_Value = ((CRealProp*)pOther)->m_Value;
}

void CRealProp::SetupGenericProp(GenericProp *pProp)
{
	if (m_Type == LT_PT_LONGINT)
		pProp->SetLongInt((uint32)m_Value);
	else
		pProp->SetReal(m_Value);
}



// ----------------------------------------------------------------------- //
// CBoolProp.
// ----------------------------------------------------------------------- //

CBoolProp::CBoolProp( const char *pName ) : CBaseProp(pName)
{
	m_Value = 0;
	m_Type = LT_PT_BOOL;
}

uint32 CBoolProp::SaveData( ILTOutConverter &OutFile, uint64 nBaseOffset )
{
	return m_Value;
}

void CBoolProp::LoadDataLTA( CLTANode* pNode )
{
	m_Value = GetBool( PairCdrNode(CLTAUtil::ShallowFindList(pNode, "data" )) );
}

void CBoolProp::SaveDataLTA( CLTAFile* pFile, uint32 level )
{
	pFile->WriteStrF("( data %d )", m_Value ? 1 : 0 );
}

void CBoolProp::SaveDataLTA( CLTANodeBuilder &lb )
{
	SaveBoolLTANamed("data", lb, m_Value);
}

void CBoolProp::Copy( CBaseProp *pOther )
{
	CBaseProp::Copy(pOther);
	m_Value = ((CBoolProp*)pOther)->m_Value;
}

void CBoolProp::SetupGenericProp(GenericProp *pProp)
{
	pProp->SetBool(m_Value != 0);
}



// ----------------------------------------------------------------------- //
// CCommandProp.
// ----------------------------------------------------------------------- //

CCommandProp::CCommandProp( const char *pName ) : CBaseProp(pName)
{
	m_String = (char*)g_pszEmptyString;
	m_ParsedString = (char*)g_pszEmptyString;
	m_Type = LT_PT_COMMAND;
}

CCommandProp::~CCommandProp()
{
	FreeString();
}

uint32 CCommandProp::SaveData( ILTOutConverter &OutFile, uint64 nBaseOffset )
{
	return WriteAlignedString(OutFile, nBaseOffset, GetParsedString(false));
}

void CCommandProp::LoadDataLTA( CLTANode* pNode )
{
	SetString( PairCdr( CLTAUtil::ShallowFindList(pNode, "data" ) ) );
}

void CCommandProp::SaveDataLTA( CLTAFile* pFile, uint32 level )
{
	pFile->WriteStrF("( data \"%s\")", m_String );
}

void CCommandProp::SaveDataLTA( CLTANodeBuilder &lb )
{
	SaveStringLTANamed("data", lb, m_String);
}

void CCommandProp::FreeString()
{
	if (m_String != g_pszEmptyString)
	{
		delete [] m_String;
		m_String = (char*)g_pszEmptyString;
	}
	if (m_ParsedString != g_pszEmptyString)
	{
		delete [] m_ParsedString;
		m_ParsedString = (char*)g_pszEmptyString;
	}
}

void CCommandProp::Copy( CBaseProp *pOther )
{
	CBaseProp::Copy(pOther);
	SetString(((CCommandProp*)pOther)->m_String);
}

void CCommandProp::SetString(const char *lpszString)
{
	if (lpszString == m_String)
	{
		return;
	}

	FreeString();

	if (!lpszString)
	{
		m_String = (char*)g_pszEmptyString;
		return;
	}

	const size_t nLength = strlen(lpszString);
	if (!nLength)
	{
		m_String = (char*)g_pszEmptyString;
		return;
	}

	m_String = LTStrDup(lpszString);
	if (!m_String)
		m_String = (char*)g_pszEmptyString;
}

const char* CCommandProp::GetParsedString(bool bPreserveComments)
{
	if (m_String == g_pszEmptyString)
		return m_String;

	CString sCmd(m_String);

	if (!bPreserveComments)
	{
		for (int i = sCmd.Find("//", 0); i != -1; i = sCmd.Find("//", 0))
		{
			int nEnd = sCmd.Find('\n', i);
			if (nEnd == -1)
				sCmd.Delete(i, sCmd.GetLength() + 1);
			else
				sCmd.Delete(i, nEnd - i);

		}
	}
	else
	{
		for (int i = sCmd.Find("//", 0); i != -1; i = sCmd.Find("//", 0))
		{
			sCmd.Delete(i, 2);
			sCmd.Insert(i, "/*");
			int nEnd = sCmd.Find('\n', i);
			if (nEnd == -1)
				sCmd.Insert(sCmd.GetLength(), "*/");
			else
				sCmd.Insert(nEnd + 1, "*/");

		}
	}









	sCmd.Remove('\r');
	sCmd.Remove('\n');
	sCmd.Remove('}');
	sCmd.Remove('{');
	sCmd.Replace('\t', ' ');

	if (m_ParsedString != g_pszEmptyString)
	{
		delete [] m_ParsedString;
		m_ParsedString = (char*)g_pszEmptyString;
	}

	if (!sCmd.IsEmpty())
	{
		m_ParsedString = LTStrDup((LPCTSTR)sCmd);
		if (!m_ParsedString)
			m_ParsedString = (char*)g_pszEmptyString;
	}

	return m_ParsedString;
}

void CCommandProp::SetupGenericProp(GenericProp *pProp)
{
	pProp->SetCommand(GetParsedString(false));
}



// ----------------------------------------------------------------------- //
// CStringIDProp.
// ----------------------------------------------------------------------- //

CStringIDProp::CStringIDProp( const char *pName ) : CBaseProp(pName)
{
	m_String = (char*)g_pszEmptyString;
	m_Type = LT_PT_STRINGID;
}

CStringIDProp::~CStringIDProp()
{
	FreeString();
}

uint32 CStringIDProp::SaveData( ILTOutConverter &OutFile, uint64 nBaseOffset )
{
	const char* pszString = m_String;
	return WriteAlignedString(OutFile, nBaseOffset, pszString);
}

void CStringIDProp::LoadDataLTA( CLTANode* pNode )
{
	SetString( PairCdr( CLTAUtil::ShallowFindList(pNode, "data" ) ) );
}

void CStringIDProp::SaveDataLTA( CLTAFile* pFile, uint32 level )
{
	pFile->WriteStrF("( data \"%s\") ", m_String );
}

void CStringIDProp::SaveDataLTA( CLTANodeBuilder &lb )
{
	SaveStringLTANamed("data", lb, m_String);
}

void CStringIDProp::FreeString()
{
	if (m_String != g_pszEmptyStringID)
	{
		delete [] m_String;
		m_String = (char*)g_pszEmptyStringID;
	}
}

void CStringIDProp::Copy( CBaseProp *pOther )
{
	CBaseProp::Copy(pOther);
	SetString(((CStringIDProp*)pOther)->m_String);
}

void CStringIDProp::SetString(const char *lpszString)
{
	if (lpszString == m_String)
	{
		return;
	}

	FreeString();

	if (!lpszString)
	{
		m_String = (char*)g_pszEmptyStringID;
		return;
	}

	const size_t nLength = strlen(lpszString);
	if (!nLength)
	{
		m_String = (char*)g_pszEmptyStringID;
		return;
	}

	m_String = LTStrDup(lpszString);
	if (!m_String)
		m_String = (char*)g_pszEmptyStringID;
}

void CStringIDProp::SetupGenericProp(GenericProp *pProp)
{
	pProp->SetStringID(m_String);
}



// ----------------------------------------------------------------------- //
//      ROUTINE:        CPropList functions.
// ----------------------------------------------------------------------- //

CPropList::CPropList()
{
}


CPropList::~CPropList()
{
	Term();
}


void CPropList::Term()
{
	DeleteAndClearArray(m_Props);
}


CBaseProp* CPropList::GetProp(const char *pName, BOOL bAssert, uint32 *pIndex)
{
	for(DWORD i=0; i < m_Props; i++)
	{
		if( LTStrCmp(m_Props[i]->m_Name, pName) == 0 )
		{
			if(pIndex)
				*pIndex = i;
			
			return m_Props[i];
		}
	}

	if( bAssert )
	{























































































		LTASSERT_PARAM1( 0, "Property not found: %s", pName );
	}

	return NULL;
}

// Find prop with only part of it's name
CBaseProp* CPropList::GetPropPartial(const char *pName, BOOL bAssert, uint32 *pIndex)
{
	char szPartial[MAX_PROPNAME_LEN+1];
	char szProp[MAX_PROPNAME_LEN+1];

	LTStrCpy( szPartial, pName, sizeof(szPartial) );
	_strupr( szPartial );

	for(DWORD i=0; i < m_Props; i++)
	{
		LTStrCpy( szProp, m_Props[i]->GetName(), sizeof(szProp) );
		_strupr( szProp );
		if( strstr( szProp, szPartial ))
		{
			if(pIndex)
				*pIndex = i;
			
			return m_Props[i];
		}
	}

	if( bAssert )
	{
		ASSERT( FALSE );
	}

	return NULL;
}


CBaseProp* CPropList::GetMatchingProp(const char *pName, int type)
{
	CBaseProp	*pRet;

	if(!(pRet = GetProp(pName)))
		return NULL;

	if(pRet->m_Type == type)
		return pRet;

	return NULL;
}


CBaseProp* CPropList::GetPropByFlagsAndType(uint32 flags, int type, uint32 *index)
{
	DWORD i;
	CBaseProp *pProp;

	for(i=0; i < m_Props; i++)
	{
		pProp = m_Props[i];
	
		if(pProp->m_Type == type && ((pProp->m_PropFlags & flags) == flags))
		{
			if(index)
				*index = i;

			return pProp;
		}
	}

	return NULL;
}


void CPropList::CopyValues( CPropList *pOtherList )
{
	CBaseProp	*pProp, *pOther;

	Term();
	m_Props.SetSize( pOtherList->m_Props );
	for( DWORD i=0; i < pOtherList->m_Props; i++ )
	{
		pOther = pOtherList->m_Props[i];
		pProp = pOther->CreateSameKind();
		m_Props[i] = pProp;

		ASSERT( pProp );
		
		pProp->m_Type = pOther->m_Type;
		LTStrCpy( pProp->m_Name, pOther->m_Name, MAX_PROPNAME_LEN );
		pProp->m_PropFlags = pOther->m_PropFlags;
		pProp->Copy( pOther );
	}
}

// Copies the matching values (same name and type) from one list to another.
void CPropList::CopyMatchingValues(CPropList *pSourceList)
{
	// Loop through the property list copying common values
	uint32 i;
	for (i=0; i < pSourceList->GetSize(); i++)
	{
		// The property for this index
		CBaseProp *pSrcProp=pSourceList->GetAt(i);

		// Find the matching property for this index
		CBaseProp *pMatchingProp=GetMatchingProp(pSrcProp->GetName(), pSrcProp->GetType());

		// Check to see if we found a property
		if (pMatchingProp)
		{
			// Copy the property from the old class to the new class
			pMatchingProp->Copy(pSrcProp);
		}
	}
}

//determines if the property lists are the same, but ignores properties listed in the filter
bool CPropList::SameAs(CPropList* pPropList)
{
	uint32 mysize = GetSize();
	uint32 othersize = pPropList->GetSize();
	if( mysize == othersize )
	{
		for( uint32 i = 0; i < mysize; i++ )
		{
			if( !m_Props[i]->SameAs(pPropList->m_Props[i]) )
			{
				return false;
			}
		}
	}
	else
	{
		return false;
	}

	return true;
}

CPropListContainer::CPropListContainer()
{
	Init();
}

void CPropListContainer::Init()
{
	m_propList.Term();
	m_propList.Init();
}

uint32 CPropListContainer::AddPropList(CPropList* propList, bool alwaysAdd)
{
	const uint32 size = m_propList.GetSize();

	// don't look for matching properties if alwaysAdd is true
	if( !alwaysAdd )
	{
		for( uint32 i = 0; i < size; i++ )
		{
			if( m_propList[i]->SameAs(propList) )
				return i;
		}
	}

	m_propList.Push(propList);
	return size;
}

void CPropListContainer::UnloadFromMemory()
{
	
	uint32 size = m_propList.GetSize();
	for( uint32 i = 0; i < size; i++ )
	{
		delete m_propList[i];
	}
	Init();
	
}

void CPropListContainer::SaveLTA( CLTAFile* pFile, uint32 level )
{
	uint32 size = m_propList.GetSize();

	CBaseProp		*pProp;

	PrependTabs(pFile, level);
	pFile->WriteStr("( globalproplist (");
	for( uint32 i = 0; i < size; i++ )
	{
		PrependTabs(pFile, level+1);
		pFile->WriteStr("( proplist ( ");
			for( uint32 k=0; k	< m_propList[i]->m_Props; k++ )
			{
				pProp = m_propList[i]->m_Props[k];	
				PrependTabs(pFile, level+2 );
				pFile->WriteStr("( " );
					switch(pProp->m_Type)
					{
					case LT_PT_STRING:		pFile->WriteStr(" string ");	break;
					case LT_PT_VECTOR:		pFile->WriteStr(" vector ");	break;
					case LT_PT_COLOR:		pFile->WriteStr(" color ");		break;
					case LT_PT_REAL:		pFile->WriteStr(" real ");		break;
					case LT_PT_BOOL:		pFile->WriteStr(" bool ");		break;
					case LT_PT_LONGINT:		pFile->WriteStr(" longint ");   break;
					case LT_PT_ROTATION:	pFile->WriteStr(" rotation ");	break; 
					case LT_PT_COMMAND:		pFile->WriteStr(" command ");	break;
					case LT_PT_STRINGID:	pFile->WriteStr(" stringid ");	break;
					default:
						pFile->WriteStr(" invalid ");
					}

					pFile->WriteStrF("\"%s\"", pProp->m_Name );

					pFile->WriteStr(" ( " );
						if( pProp->m_PropFlags & PF_HIDDEN )
							pFile->WriteStr("hidden " );
						if( pProp->m_PropFlags & PF_RADIUS )
							pFile->WriteStr("radius " );
						if( pProp->m_PropFlags & PF_ORTHOFRUSTUM )
							pFile->WriteStr("orthofrustum " );
						if( pProp->m_PropFlags & PF_MODEL )
							pFile->WriteStr("model " );
						if( pProp->m_PropFlags & PF_DISTANCE )
							pFile->WriteStr("distance " );
						if( pProp->m_PropFlags & PF_DIMS )
							pFile->WriteStr("dims " );
						if( pProp->m_PropFlags & PF_LOCALDIMS )
							pFile->WriteStr("localdims " );
						if( pProp->m_PropFlags & PF_GROUPOWNER )
							pFile->WriteStr("groupowner " );
						if( pProp->m_PropFlags & PF_GROUPMASK )
							pFile->WriteStrF("group%d ", GET_PF_GROUP(pProp->m_PropFlags));
						if( pProp->m_PropFlags & PF_EVENT )
							pFile->WriteStr("event " );
						if( pProp->m_PropFlags & PF_OBJECTLINK )
							pFile->WriteStr("objectlink " );
						if( pProp->m_PropFlags & PF_FILENAME )
							pFile->WriteStr("filename " );
						if( pProp->m_PropFlags & PF_BEZIERPREVTANGENT )
							pFile->WriteStr("bezierprevtangent " );
						if( pProp->m_PropFlags & PF_BEZIERNEXTTANGENT )
							pFile->WriteStr("beziernexttangent " );
						if( pProp->m_PropFlags & PF_STATICLIST )
							pFile->WriteStr("staticlist " );
						if( pProp->m_PropFlags & PF_DYNAMICLIST )
							pFile->WriteStr("dynamiclist " );
						if( pProp->m_PropFlags & PF_NOTIFYCHANGE )
							pFile->WriteStr("notifychange " );
						if( pProp->m_PropFlags & PF_CONEFOV )
							pFile->WriteStr("conefov " );
						if( pProp->m_PropFlags & PF_RECTFOVX )
							pFile->WriteStr("rectfovx " );
						if( pProp->m_PropFlags & PF_RECTFOVY )
							pFile->WriteStr("rectfovy " );
						if( pProp->m_PropFlags & PF_FOVNEARZ )
							pFile->WriteStr("fovnearz " );
						if( pProp->m_PropFlags & PF_FOVFARZ )
							pFile->WriteStr("fovfarz " );
						if( pProp->m_PropFlags & PF_RELATIVEORIENTATION )
							pFile->WriteStr("relativeorientation" );
					pFile->WriteStr(" ) " );
					pProp->SaveDataLTA( pFile, level+3 );

				pFile->WriteStr(") " );
			}
		PrependTabs(pFile, level+1);
		pFile->WriteStr(") )");
	}
	PrependTabs(pFile, level);
	pFile->WriteStr(" ) )");	
}

void SaveVectorLTA(CLTANodeBuilder& Builder, LTVector& vValue)
{
	Builder.Push();
	// The hexadecimal form preserves all bits of each coordinate.
	Builder.AddValue(vValue.x, false);
	Builder.AddValue(vValue.y, false);
	Builder.AddValue(vValue.z, false);
	Builder.Pop();
}

inline void SavePropertyVectorLTA(const char* pszName, CLTANodeBuilder& Builder, LTVector& vValue)
{
	Builder.Push(pszName);
	SaveVectorLTA(Builder, vValue);
	Builder.Pop();
}
