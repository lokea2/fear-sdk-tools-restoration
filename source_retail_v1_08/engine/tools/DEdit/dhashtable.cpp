
#include "bdefs.h"
#include "dhashtable.h"
#include "object_bank.h"

extern void* dalloc(uint32 size);
extern void* dalloc_z(uint32 size);
extern void dfree(void *ptr);



// ------------------------------------------------------------ //
// Structures.
// ------------------------------------------------------------ //

typedef uint32 (*GetCodeFn)(const void *pData, uint32 dataLen);
typedef int (*CompareKeyFn)(void *pData1, void *pData2, uint32 dataLen);

struct HashTable;
struct HashElement;

struct MapEntry
{
	HashTable		*m_pHashTable;
	uint32	m_Index;
	uint32	m_nElements;
	LTList<HashElement*>	m_Elements;
};

struct HashElement
{
	LTLink<HashElement*>	m_Link;
	MapEntry		*m_pMapEntry;
	void			*m_pUser;
	unsigned short	m_KeySize;
	char			m_Key[2];
};

struct HashTable
{
	int				m_HashType;
	uint32	m_nCollisions;
	uint32	m_MapSize;
	MapEntry		m_Map[1];
};


// ------------------------------------------------------------ //
// Globals.
// ------------------------------------------------------------ //

static GetCodeFn g_GetHashCodeFns[NUM_HASH_TYPES];
static CompareKeyFn g_CompareKeyFns[NUM_HASH_TYPES];
// The elements with two byte keys all have the same size, so they come from a bank.

static ObjectBank< HashElement, LT_MEM_TYPE_MISC > g_HashElementBank( 32, 64 );


// ------------------------------------------------------------ //
// Internal functions.
// ------------------------------------------------------------ //

inline char hs_Toupper(const char theChar)
{
	if(theChar >= 'a' && theChar <= 'z')
		return 'A' + (theChar - 'a');
	else
		return theChar;
}


static uint32 hs_GetCode_2ByteNumber(const void *pData, uint32 dataLen)
{
	return *((unsigned short*)pData);
}


static uint32 hs_GetCode_StringNoCase(const void *pData, uint32 dataLen)
{
	char *pCurByte;
	uint32 sum, i;

	sum = 0;

	pCurByte = (char*)pData;
	for(i=0; i < dataLen; i++)
	{
		sum += ((uint32)hs_Toupper(*pCurByte)) * i;
		++pCurByte;
	}

	return sum;
}

static uint32 hs_GetCode_Raw(const void *pData, uint32 dataLen)
{
	char *pCurByte;
	uint32 sum, i;

	sum = 0;

	pCurByte = (char*)pData;
	for(i=0; i < dataLen; i++)
	{
		sum += ((uint32)*pCurByte) * i;
		++pCurByte;
	}

	return sum;
}

inline char hs_FilenameChar(char theChar)
{
	theChar = hs_Toupper(theChar);
	if(theChar == '/')
		theChar = '\\';

	return theChar;
}

static uint32 hs_GetCode_Filename(const void *pData, uint32 dataLen)
{
	char *pCurByte;
	uint32 sum, i;

	sum = 0;

	pCurByte = (char*)pData;
	for(i=0; i < dataLen; i++)
	{
		sum += ((uint32)hs_FilenameChar(*pCurByte)) * i;
		++pCurByte;
	}

	return sum;
}

static int hs_CompareKey_2ByteNumber(void *pData1, void *pData2, uint32 dataLen)
{
	unsigned short num1, num2;

	num1 = *((unsigned short*)pData1);
	num2 = *((unsigned short*)pData2);

	return num1 == num2;
}

static int hs_CompareKey_StringNoCase(void *pData1, void *pData2, uint32 dataLen)
{
	char *pEndKey1, *pKey1, *pKey2;

	pKey1 = (char*)pData1;
	pKey2 = (char*)pData2;
	pEndKey1 = pKey1 + dataLen;
	
	while(pKey1 < pEndKey1)
	{
		if(hs_Toupper(*pKey1) != hs_Toupper(*pKey2))
			return 0;

		++pKey1;
		++pKey2;
	}

	return 1;
}

static int hs_CompareKey_Raw(void *pData1, void *pData2, uint32 dataLen)
{
	char *pEndKey1, *pKey1, *pKey2;

	pKey1 = (char*)pData1;
	pKey2 = (char*)pData2;
	pEndKey1 = pKey1 + dataLen;
	
	while(pKey1 < pEndKey1)
	{
		if(*pKey1 != *pKey2)
			return 0;

		++pKey1;
		++pKey2;
	}

	return 1;
}

static int hs_CompareKey_Filename(void *pData1, void *pData2, uint32 dataLen)
{
	char *pEndKey1, *pKey1, *pKey2;

	pKey1 = (char*)pData1;
	pKey2 = (char*)pData2;
	pEndKey1 = pKey1 + dataLen;
	
	while(pKey1 < pEndKey1)
	{
		if(hs_FilenameChar(*pKey1) != hs_FilenameChar(*pKey2))
			return 0;

		++pKey1;
		++pKey2;
	}

	return 1;
}



// Moves on to the next element of the table, which can be in one of the next map entries.
// Returns NULL when there are no more elements.
static LTLink<HashElement*>* hs_SeekToNext(MapEntry *pMapEntry, LTLink<HashElement*> *pCur)
{
	pCur = pCur->GetNext();

	// If we're at the end, seek to the next map entry.
	while(pCur == pMapEntry->m_Elements.End())
	{
		if(pMapEntry->m_Index == (pMapEntry->m_pHashTable->m_MapSize-1))
		{
			// All thru..
			return 0;
		}

		++pMapEntry;
		pCur = pMapEntry->m_Elements.Begin();
	}

	return pCur;
}


// Compares two keys with the function that belongs to the type of the table.
inline int hs_CompareKeys(HashTable *pTable, char *pKey1, char *pKey2, uint32 len)
{
	return g_CompareKeyFns[pTable->m_HashType](pKey1, pKey2, len);
}


// Gets the map entry that holds the elements with this key.
static uint32 hs_GetMapEntryIndex(HashTable *pTable, const void *pKey, uint32 keyLen)
{
	uint32 sum;

	sum = g_GetHashCodeFns[pTable->m_HashType](pKey, keyLen);
	sum %= pTable->m_MapSize - 1;
	return sum;
}


// ------------------------------------------------------------ //
// Interface functions.
// ------------------------------------------------------------ //

HHASHTABLE hs_CreateHashTable(uint32 mapSize, int hashType)
{
	HashTable *pTable;
	uint32 size, i;

	if(mapSize == 0)
		return 0;

	if(hashType < 0 || hashType >= NUM_HASH_TYPES)
		return 0;

	// The table already holds the first map entry.
	size = sizeof(HashTable) + (sizeof(MapEntry) * (mapSize-1));

	uint8* pMem;
	LT_MEM_TRACK_ALLOC(pMem = (uint8*)dalloc_z(size), LT_MEM_TYPE_HASHTABLE);
	pTable = new(pMem) HashTable;
	pTable->m_HashType = hashType;

	pTable->m_MapSize = mapSize;
	for(i=0; i < mapSize; i++)
	{
		if(i != 0)
			new(&pTable->m_Map[i]) MapEntry;
		pTable->m_Map[i].m_pHashTable = pTable;
		pTable->m_Map[i].m_Index = i;
		pTable->m_Map[i].m_Elements.Clear();
	}

	// Initialize the global hashing tables..
	g_GetHashCodeFns[HASH_2BYTENUMBER] = hs_GetCode_2ByteNumber;
	g_GetHashCodeFns[HASH_STRING_NOCASE] = hs_GetCode_StringNoCase;
	g_GetHashCodeFns[HASH_RAW] = hs_GetCode_Raw;
	g_GetHashCodeFns[HASH_FILENAME] = hs_GetCode_Filename;

	g_CompareKeyFns[HASH_2BYTENUMBER] = hs_CompareKey_2ByteNumber;
	g_CompareKeyFns[HASH_STRING_NOCASE] = hs_CompareKey_StringNoCase;
	g_CompareKeyFns[HASH_RAW] = hs_CompareKey_Raw;
	g_CompareKeyFns[HASH_FILENAME] = hs_CompareKey_Filename;

	return (HHASHTABLE)pTable;
}


void hs_DestroyHashTable(HHASHTABLE hTable)
{
	HashTable *pTable;
	HashElement *pElement;
	LTListIter<HashElement*> pCur, pNext;
	uint32 i;

	if(!hTable)
		return;
	
	pTable = (HashTable*)hTable;

	// Free all the elements.
	for(i=0; i < pTable->m_MapSize; i++)
	{
		pCur = pTable->m_Map[i].m_Elements.Begin();
		while(pCur != pTable->m_Map[i].m_Elements.End())
		{
			pNext = pCur.GetNext();
			pElement = *pCur;
			pTable->m_Map[i].m_Elements.Remove(pCur.GetLink());

			if( pTable->m_HashType == HASH_2BYTENUMBER )
			{
				g_HashElementBank.Free( pElement );
			}
			else
			{
				dfree(pElement);
			}

			pCur = pNext;
		}

		if(i != 0)
			pTable->m_Map[i].~MapEntry();
	}

	// Free the table.
	pTable->~HashTable();
	dfree(pTable);
}


uint32 hs_GetNumCollisions(HHASHTABLE hTable)
{
	if(!hTable)
		return 0;

	return ((HashTable*)hTable)->m_nCollisions;
}


HHASHELEMENT hs_AddElement(HHASHTABLE hTable, const void *pKey, uint32 keyLen)
{
	HashTable *pTable;
	uint32 mapEl;
	HashElement *pElement;
	MapEntry *pMapEntry;

	if(!hTable)
		return 0;

	pTable = (HashTable*)hTable;
	mapEl = hs_GetMapEntryIndex(pTable, pKey, keyLen);
	pMapEntry = &pTable->m_Map[mapEl];

	if( pTable->m_HashType == HASH_2BYTENUMBER )
	{
		pElement = g_HashElementBank.Allocate( );
	}
	else
	{
		LT_MEM_TRACK_ALLOC(pElement = (HashElement*)dalloc(sizeof(HashElement) + (((int)keyLen)-2)), LT_MEM_TYPE_HASHTABLE);
	}
	pElement->m_KeySize = (unsigned short)keyLen;
	memcpy(pElement->m_Key, pKey, keyLen);
	pElement->m_pUser = 0;
	pElement->m_pMapEntry = pMapEntry;
	pElement->m_Link.SetData(pElement);

	pMapEntry->m_Elements.AddHead(&pElement->m_Link);
	++pMapEntry->m_nElements;
	
	if(pMapEntry->m_nElements > 1)
	{
		++pTable->m_nCollisions;
	}

	return (HHASHELEMENT)pElement;
}


void hs_RemoveElement(HHASHTABLE hTable, HHASHELEMENT hElement)
{
	HashElement *pElement;
	HashTable *pTable;

	if(!hTable)
		return;
	if(!hElement)
		return;

	pTable = (HashTable*)hTable;

	pElement = (HashElement*)hElement;
	pElement->m_pMapEntry->m_nElements--;
	pElement->m_Link.Remove();
	if( pTable->m_HashType == HASH_2BYTENUMBER )
	{
		g_HashElementBank.Free( pElement );
	}
	else
	{
		dfree(pElement);
	}
}


HHASHELEMENT hs_FindElement(HHASHTABLE hTable, void *pKey, uint32 keyLen)
{
	HashTable *pTable;
	uint32 mapEl;
	MapEntry *pMapEntry;
	HashElement *pElement;
	LTLink<HashElement*> *pCur;

	if(!hTable)
		return 0;

	pTable = (HashTable*)hTable;
	
	mapEl = hs_GetMapEntryIndex(pTable, pKey, keyLen);
	pMapEntry = &pTable->m_Map[mapEl];

	pCur = pMapEntry->m_Elements.Begin();
	while(pCur != pMapEntry->m_Elements.End())
	{
		pElement = pCur->GetData();
		pCur = pCur->GetNext();

		if(pElement->m_KeySize == keyLen)
		{
			if(hs_CompareKeys(pTable, (char*)pElement->m_Key, (char*)pKey, keyLen))
				return (HHASHELEMENT)pElement;
		}
	}

	return 0;
}


HHASHELEMENT hs_FindNextElement(HHASHTABLE hTable, HHASHELEMENT hInElement, void *pKey, uint32 keyLen)
{
	HashTable *pTable;
	MapEntry *pMapEntry;
	HashElement *pElement, *pInElement;
	LTLink<HashElement*> *pCur;

	if(!hTable || !hInElement)
		return 0;

	pInElement = (HashElement*)hInElement;
	pTable = (HashTable*)hTable;
	pMapEntry = pInElement->m_pMapEntry;

	pCur = pInElement->m_Link.GetNext();
	while(pCur != pMapEntry->m_Elements.End())
	{
		pElement = pCur->GetData();
		pCur = pCur->GetNext();

		if(pElement->m_KeySize == keyLen)
		{
			if(hs_CompareKeys(pTable, (char*)pElement->m_Key, (char*)pKey, keyLen))
				return (HHASHELEMENT)pElement;
		}
	}

	return 0;
}


void* hs_GetElementKey(HHASHELEMENT hElement, uint32 *pKeyLen)
{
	if(!hElement)
		return 0;

	if(pKeyLen)
		*pKeyLen = ((HashElement*)hElement)->m_KeySize;

	return ((HashElement*)hElement)->m_Key;
}


void* hs_GetElementUserData(HHASHELEMENT hElement)
{
	if(!hElement)
		return 0;

	return ((HashElement*)hElement)->m_pUser;
}


void hs_SetElementUserData(HHASHELEMENT hElement, void *pUser)
{
	if(!hElement)
		return;

	((HashElement*)hElement)->m_pUser = pUser;
}


HHASHITERATOR hs_GetFirstElement(HHASHTABLE hTable)
{
	LTLink<HashElement*> *pIterator;
	HashTable *pTable;

	if(!hTable)
		return 0;

	pTable = (HashTable*)hTable;
	pIterator = pTable->m_Map[0].m_Elements.Begin();
	return (HHASHITERATOR)hs_SeekToNext(&pTable->m_Map[0], pIterator);
}


HHASHELEMENT hs_GetNextElement(HHASHITERATOR *pIterator)
{
	LTLink<HashElement*> *pRet;

	if(!*pIterator)
		return 0;

	pRet = (LTLink<HashElement*>*)(*pIterator);
	
	*pIterator = (HHASHITERATOR)hs_SeekToNext(((HashElement*)pRet)->m_pMapEntry, pRet);
	return (HHASHELEMENT)pRet->GetData();
}



